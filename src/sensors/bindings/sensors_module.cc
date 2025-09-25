#include <napi.h>

// --- Declarações de Funções ---
// A função só será declarada se estivermos em uma plataforma suportada (Windows ou macOS).
#if defined(_WIN32) || defined(__APPLE__)
Napi::Value GetAmbientLightSensorValue(const Napi::CallbackInfo& info);
#endif


// --- Função de Inicialização do Módulo de Sensores ---
// Esta função adiciona as funções de sensores ao objeto 'exports' do módulo.
void InitializeSensorsModule(Napi::Env env, Napi::Object exports) {
    // A função só será registrada no 'exports' se estivermos em uma plataforma suportada.
    // Em outras plataformas (como Linux), o objeto 'exports' não terá essa propriedade.
    #if defined(_WIN32) || defined(__APPLE__)
    exports.Set(
        Napi::String::New(env, "getAmbientLightSensorValue"),
        Napi::Function::New(env, GetAmbientLightSensorValue)
    );
    #endif
}
