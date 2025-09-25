#include <napi.h>

// --- Declarações de Funções ---
// As funções só serão declaradas se estivermos em uma plataforma suportada (Windows ou macOS).
#if defined(_WIN32) || defined(__APPLE__)
// Função para verificar se o modo HDR está ativo
Napi::Value IsHDRActive(const Napi::CallbackInfo& info);

// Função para obter o brilho da tela
Napi::Value GetBrightness(const Napi::CallbackInfo& info);

// Função para definir o brilho da tela
Napi::Value SetBrightness(const Napi::CallbackInfo& info);
#endif


// --- Função de Inicialização do Módulo de Display ---
// Esta função adiciona as funções de display ao objeto 'exports' do módulo.
void InitializeDisplayModule(Napi::Env env, Napi::Object exports) {
    // As funções só serão registradas no 'exports' se estivermos em uma plataforma suportada.
    #if defined(_WIN32) || defined(__APPLE__)
    exports.Set("isHDRActive", Napi::Function::New(env, IsHDRActive));
    exports.Set("getBrightness", Napi::Function::New(env, GetBrightness));
    exports.Set("setBrightness", Napi::Function::New(env, SetBrightness));
    #endif
}
