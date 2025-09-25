#include <napi.h>

// --- Declarações de Funções ---
// Declaramos as funções que foram implementadas nos arquivos específicos de cada SO.
// Isso informa ao compilador que essas funções existem em algum lugar.

// Funções para obter o estado da bateria
Napi::Value GetBatteryState(const Napi::CallbackInfo& info);

// Funções para gerenciar o bloqueio de suspensão
Napi::Value PreventSystemSleep(const Napi::CallbackInfo& info);
Napi::Value AllowSystemSleep(const Napi::CallbackInfo& info);


// --- Função de Inicialização do Módulo de Energia ---
// Esta função é chamada quando o addon é carregado pelo Node.js.
// Ela adiciona as funções C++ ao objeto 'exports' do módulo.
void InitializePowerModule(Napi::Env env, Napi::Object exports) {
    exports.Set(
        Napi::String::New(env, "getBatteryState"),
        Napi::Function::New(env, GetBatteryState)
    );
    exports.Set(
        Napi::String::New(env, "preventSystemSleep"),
        Napi::Function::New(env, PreventSystemSleep)
    );
    exports.Set(
        Napi::String::New(env, "allowSystemSleep"),
        Napi::Function::New(env, AllowSystemSleep)
    );
}
