#include <napi.h>

// --- Declarações de Funções ---
// Declaramos as funções que foram implementadas nos arquivos específicos de cada SO.
// O linker encontrará a implementação correta durante a compilação.

// Função para obter os serviços de nuvem
Napi::Value GetCloudServices(const Napi::CallbackInfo& info);

// Função para monitorar um diretório
Napi::Value WatchDirectory(const Napi::CallbackInfo& info);


// --- Função de Inicialização do Módulo de Armazenamento ---
// Esta função adiciona as funções de armazenamento ao objeto 'exports' do módulo.
void InitializeStorageModule(Napi::Env env, Napi::Object exports) {
    exports.Set(
        Napi::String::New(env, "getCloudServices"),
        Napi::Function::New(env, GetCloudServices)
    );
    exports.Set(
        Napi::String::New(env, "watchDirectory"),
        Napi::Function::New(env, WatchDirectory)
    );
}
