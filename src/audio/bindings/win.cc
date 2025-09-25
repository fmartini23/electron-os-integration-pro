#include <napi.h>
#include <windows.h>
#include <mmdeviceapi.h>    // API principal para enumeração de dispositivos
#include <endpointvolume.h> // API para controle de volume do endpoint
#include <Functiondiscoverykeys_devpkey.h> // Para PKEY_Device_FriendlyName

// É necessário fazer o link com Ole32.lib para as funções COM
#pragma comment(lib, "Ole32.lib")

// --- Funções Auxiliares para COM e WASAPI ---

// Função auxiliar para obter a interface IAudioEndpointVolume do dispositivo padrão
HRESULT GetDefaultAudioEndpoint(IAudioEndpointVolume** ppEndpointVolume) {
    if (ppEndpointVolume == NULL) {
        return E_POINTER;
    }
    *ppEndpointVolume = NULL;

    HRESULT hr = S_OK;
    IMMDeviceEnumerator* pEnumerator = NULL;
    IMMDevice* pDevice = NULL;

    // Cria o enumerador de dispositivos
    hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), NULL, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void**)&pEnumerator);
    if (FAILED(hr)) goto Exit;

    // Obtém o dispositivo de renderização (saída) padrão
    hr = pEnumerator->GetDefaultAudioEndpoint(eRender, eConsole, &pDevice);
    if (FAILED(hr)) goto Exit;

    // Ativa a interface de controle de volume para o dispositivo
    hr = pDevice->Activate(__uuidof(IAudioEndpointVolume), CLSCTX_ALL, NULL, (void**)ppEndpointVolume);

Exit:
    if (pDevice) pDevice->Release();
    if (pEnumerator) pEnumerator->Release();
    return hr;
}

// --- Implementações das Funções da API ---

// Função para obter o volume do sistema (0.0 a 1.0)
Napi::Value GetSystemVolume(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    CoInitialize(NULL); // Inicializa o COM para este thread

    IAudioEndpointVolume* pEndpointVolume = NULL;
    HRESULT hr = GetDefaultAudioEndpoint(&pEndpointVolume);

    if (FAILED(hr)) {
        CoUninitialize();
        Napi::Error::New(env, "Falha ao obter o dispositivo de áudio padrão.").ThrowAsJavaScriptException();
        return env.Null();
    }

    float currentVolume = 0;
    hr = pEndpointVolume->GetMasterVolumeLevelScalar(&currentVolume);
    pEndpointVolume->Release();
    CoUninitialize();

    if (FAILED(hr)) {
        Napi::Error::New(env, "Falha ao obter o nível de volume.").ThrowAsJavaScriptException();
        return env.Null();
    }

    return Napi::Number::New(env, currentVolume);
}

// Função para definir o volume do sistema (0.0 a 1.0)
Napi::Value SetSystemVolume(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    if (info.Length() < 1 || !info[0].IsNumber()) {
        Napi::TypeError::New(env, "Um número (nível de volume) é esperado.").ThrowAsJavaScriptException();
        return env.Null();
    }

    float newVolume = info[0].As<Napi::Number>().FloatValue();
    if (newVolume < 0.0f) newVolume = 0.0f;
    if (newVolume > 1.0f) newVolume = 1.0f;

    CoInitialize(NULL);
    IAudioEndpointVolume* pEndpointVolume = NULL;
    HRESULT hr = GetDefaultAudioEndpoint(&pEndpointVolume);

    if (FAILED(hr)) {
        CoUninitialize();
        Napi::Error::New(env, "Falha ao obter o dispositivo de áudio padrão.").ThrowAsJavaScriptException();
        return env.Null();
    }

    hr = pEndpointVolume->SetMasterVolumeLevelScalar(newVolume, NULL);
    pEndpointVolume->Release();
    CoUninitialize();

    if (FAILED(hr)) {
        Napi::Error::New(env, "Falha ao definir o nível de volume.").ThrowAsJavaScriptException();
        return env.Null();
    }

    return env.Undefined();
}

// Função para verificar se o sistema está mudo
Napi::Value IsSystemMuted(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    CoInitialize(NULL);
    IAudioEndpointVolume* pEndpointVolume = NULL;
    HRESULT hr = GetDefaultAudioEndpoint(&pEndpointVolume);

    if (FAILED(hr)) {
        CoUninitialize();
        Napi::Error::New(env, "Falha ao obter o dispositivo de áudio padrão.").ThrowAsJavaScriptException();
        return env.Null();
    }

    BOOL isMuted = FALSE;
    hr = pEndpointVolume->GetMute(&isMuted);
    pEndpointVolume->Release();
    CoUninitialize();

    if (FAILED(hr)) {
        Napi::Error::New(env, "Falha ao obter o estado de mudo.").ThrowAsJavaScriptException();
        return env.Null();
    }

    return Napi::Boolean::New(env, isMuted);
}

// Função para obter o nome do dispositivo de saída de áudio padrão
Napi::Value GetDefaultOutputDevice(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    CoInitialize(NULL);

    IMMDeviceEnumerator* pEnumerator = NULL;
    IMMDevice* pDevice = NULL;
    IPropertyStore* pProps = NULL;
    std::string result = "";

    HRESULT hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), NULL, CLSCTX_ALL, __uuidof(IMMDeviceEnumerator), (void**)&pEnumerator);
    if (FAILED(hr)) goto Cleanup;

    hr = pEnumerator->GetDefaultAudioEndpoint(eRender, eConsole, &pDevice);
    if (FAILED(hr)) goto Cleanup;

    hr = pDevice->OpenPropertyStore(STGM_READ, &pProps);
    if (FAILED(hr)) goto Cleanup;

    PROPVARIANT varName;
    PropVariantInit(&varName);

    hr = pProps->GetValue(PKEY_Device_FriendlyName, &varName);
    if (SUCCEEDED(hr)) {
        // Converte o nome de WCHAR* para std::string (UTF-8)
        int len = WideCharToMultiByte(CP_UTF8, 0, varName.pwszVal, -1, NULL, 0, NULL, NULL);
        result.resize(len - 1);
        WideCharToMultiByte(CP_UTF8, 0, varName.pwszVal, -1, &result[0], len, NULL, NULL);
    }
    PropVariantClear(&varName);

Cleanup:
    if (pProps) pProps->Release();
    if (pDevice) pDevice->Release();
    if (pEnumerator) pEnumerator->Release();
    CoUninitialize();

    if (FAILED(hr) || result.empty()) {
        Napi::Error::New(env, "Falha ao obter o nome do dispositivo de áudio.").ThrowAsJavaScriptException();
        return env.Null();
    }

    return Napi::String::New(env, result);
}
