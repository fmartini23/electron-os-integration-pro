#import <napi.h>
#import <CoreAudio/CoreAudio.h>
#import <AudioToolbox/AudioToolbox.h> // Para kAudioObjectPropertyElementMaster

// --- Funções Auxiliares para CoreAudio ---

// Função para obter o ID do dispositivo de saída de áudio padrão
static AudioDeviceID GetDefaultOutputDeviceID() {
    AudioDeviceID deviceID = kAudioObjectUnknown;
    UInt32 propertySize = sizeof(AudioDeviceID);
    AudioObjectPropertyAddress propertyAddress = {
        kAudioHardwarePropertyDefaultOutputDevice,
        kAudioObjectPropertyScopeGlobal,
        kAudioObjectPropertyElementMaster
    };

    OSStatus status = AudioObjectGetPropertyData(kAudioObjectSystemObject, &propertyAddress, 0, NULL, &propertySize, &deviceID);
    if (status != noErr) {
        return kAudioObjectUnknown;
    }
    return deviceID;
}

// --- Implementações das Funções da API ---

// Função para obter o volume do sistema (0.0 a 1.0)
Napi::Value GetSystemVolume(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    AudioDeviceID deviceID = GetDefaultOutputDeviceID();
    if (deviceID == kAudioObjectUnknown) {
        Napi::Error::New(env, "Não foi possível encontrar o dispositivo de saída de áudio padrão.").ThrowAsJavaScriptException();
        return env.Null();
    }

    Float32 volume = 0.0;
    UInt32 propertySize = sizeof(Float32);
    AudioObjectPropertyAddress propertyAddress = {
        kAudioHardwareServiceDeviceProperty_VirtualMasterVolume,
        kAudioDevicePropertyScopeOutput,
        kAudioObjectPropertyElementMaster
    };

    if (!AudioObjectHasProperty(deviceID, &propertyAddress)) {
        Napi::Error::New(env, "O dispositivo não suporta controle de volume.").ThrowAsJavaScriptException();
        return env.Null();
    }

    OSStatus status = AudioObjectGetPropertyData(deviceID, &propertyAddress, 0, NULL, &propertySize, &volume);
    if (status != noErr) {
        Napi::Error::New(env, "Falha ao obter o volume do sistema.").ThrowAsJavaScriptException();
        return env.Null();
    }

    return Napi::Number::New(env, volume);
}

// Função para definir o volume do sistema (0.0 a 1.0)
Napi::Value SetSystemVolume(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    if (info.Length() < 1 || !info[0].IsNumber()) {
        Napi::TypeError::New(env, "Um número (nível de volume) é esperado.").ThrowAsJavaScriptException();
        return env.Null();
    }

    Float32 volume = info[0].As<Napi::Number>().FloatValue();
    if (volume < 0.0f) volume = 0.0f;
    if (volume > 1.0f) volume = 1.0f;

    AudioDeviceID deviceID = GetDefaultOutputDeviceID();
    if (deviceID == kAudioObjectUnknown) {
        Napi::Error::New(env, "Não foi possível encontrar o dispositivo de saída de áudio padrão.").ThrowAsJavaScriptException();
        return env.Null();
    }

    UInt32 propertySize = sizeof(Float32);
    AudioObjectPropertyAddress propertyAddress = {
        kAudioHardwareServiceDeviceProperty_VirtualMasterVolume,
        kAudioDevicePropertyScopeOutput,
        kAudioObjectPropertyElementMaster
    };

    OSStatus status = AudioObjectSetPropertyData(deviceID, &propertyAddress, 0, NULL, propertySize, &volume);
    if (status != noErr) {
        Napi::Error::New(env, "Falha ao definir o volume do sistema.").ThrowAsJavaScriptException();
        return env.Null();
    }

    return env.Undefined();
}

// Função para verificar se o sistema está mudo
Napi::Value IsSystemMuted(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    AudioDeviceID deviceID = GetDefaultOutputDeviceID();
    if (deviceID == kAudioObjectUnknown) {
        Napi::Error::New(env, "Não foi possível encontrar o dispositivo de saída de áudio padrão.").ThrowAsJavaScriptException();
        return env.Null();
    }

    UInt32 isMuted = 0;
    UInt32 propertySize = sizeof(UInt32);
    AudioObjectPropertyAddress propertyAddress = {
        kAudioDevicePropertyMute,
        kAudioDevicePropertyScopeOutput,
        kAudioObjectPropertyElementMaster
    };

    if (!AudioObjectHasProperty(deviceID, &propertyAddress)) {
        // Se o dispositivo não suporta mute, consideramos que não está mudo.
        return Napi::Boolean::New(env, false);
    }

    OSStatus status = AudioObjectGetPropertyData(deviceID, &propertyAddress, 0, NULL, &propertySize, &isMuted);
    if (status != noErr) {
        Napi::Error::New(env, "Falha ao verificar o estado de mudo do sistema.").ThrowAsJavaScriptException();
        return env.Null();
    }

    return Napi::Boolean::New(env, isMuted != 0);
}

// Função para obter o nome do dispositivo de saída de áudio padrão
Napi::Value GetDefaultOutputDevice(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    AudioDeviceID deviceID = GetDefaultOutputDeviceID();
    if (deviceID == kAudioObjectUnknown) {
        Napi::Error::New(env, "Não foi possível encontrar o dispositivo de saída de áudio padrão.").ThrowAsJavaScriptException();
        return env.Null();
    }

    CFStringRef deviceName = NULL;
    UInt32 propertySize = sizeof(CFStringRef);
    AudioObjectPropertyAddress propertyAddress = {
        kAudioObjectPropertyName,
        kAudioObjectPropertyScopeGlobal,
        kAudioObjectPropertyElementMaster
    };

    OSStatus status = AudioObjectGetPropertyData(deviceID, &propertyAddress, 0, NULL, &propertySize, &deviceName);
    if (status != noErr || deviceName == NULL) {
        Napi::Error::New(env, "Falha ao obter o nome do dispositivo de áudio.").ThrowAsJavaScriptException();
        return env.Null();
    }

    // Converte CFStringRef para std::string
    const char* deviceNameCStr = CFStringGetCStringPtr(deviceName, kCFStringEncodingUTF8);
    std::string result;
    if (deviceNameCStr == NULL) {
        // Se o ponteiro direto não funcionar, usa o buffer
        CFIndex length = CFStringGetLength(deviceName);
        CFIndex maxSize = CFStringGetMaximumSizeForEncoding(length, kCFStringEncodingUTF8) + 1;
        char buffer[maxSize];
        if (CFStringGetCString(deviceName, buffer, maxSize, kCFStringEncodingUTF8)) {
            result = buffer;
        }
    } else {
        result = deviceNameCStr;
    }

    CFRelease(deviceName);

    return Napi::String::New(env, result);
}
