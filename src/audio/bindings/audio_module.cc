#include <napi.h>

// --- Declarações de Funções ---
// As funções só serão declaradas se estivermos em uma plataforma suportada (Windows ou macOS).
#if defined(_WIN32) || defined(__APPLE__)
// Função para obter o volume do sistema
Napi::Value GetSystemVolume(const Napi::CallbackInfo& info);

// Função para definir o volume do sistema
Napi::Value SetSystemVolume(const Napi::CallbackInfo& info);

// Função para verificar se o sistema está mudo
Napi::Value IsSystemMuted(const Napi::CallbackInfo& info);

// Função para obter o dispositivo de saída de áudio padrão
Napi::Value GetDefaultOutputDevice(const Napi::CallbackInfo& info);
#endif


// --- Função de Inicialização do Módulo de Áudio ---
// Esta função adiciona as funções de áudio ao objeto 'exports' do módulo.
void InitializeAudioModule(Napi::Env env, Napi::Object exports) {
    // As funções só serão registradas no 'exports' se estivermos em uma plataforma suportada.
    #if defined(_WIN32) || defined(__APPLE__)
    exports.Set("getSystemVolume", Napi::Function::New(env, GetSystemVolume));
    exports.Set("setSystemVolume", Napi::Function::New(env, SetSystemVolume));
    exports.Set("isSystemMuted", Napi::Function::New(env, IsSystemMuted));
    exports.Set("getDefaultOutputDevice", Napi::Function::New(env, GetDefaultOutputDevice));
    #endif
}
