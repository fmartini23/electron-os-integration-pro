#include <napi.h>

// --- Declarações das Funções de Inicialização de cada Módulo ---
// O compilador encontrará as definições dessas funções nos respectivos
// arquivos *_module.cc que serão vinculados durante a compilação.

void InitializePowerModule(Napi::Env env, Napi::Object exports);
void InitializeStorageModule(Napi::Env env, Napi::Object exports);
void InitializeSensorsModule(Napi::Env env, Napi::Object exports);
void InitializeNotificationsModule(Napi::Env env, Napi::Object exports);
void InitializeDisplayModule(Napi::Env env, Napi::Object exports);
void InitializeAudioModule(Napi::Env env, Napi::Object exports);


// --- Função de Inicialização Principal do Addon ---
// Esta função é chamada pelo Node.js quando o addon é carregado via require().
// Ela atua como um orquestrador, chamando os inicializadores de cada submódulo.
Napi::Object Initialize(Napi::Env env, Napi::Object exports) {
    // Passa o mesmo objeto 'exports' para cada função de inicialização.
    // Cada uma delas adicionará suas próprias funções a este objeto compartilhado.
    InitializePowerModule(env, exports);
    InitializeStorageModule(env, exports);
    InitializeSensorsModule(env, exports);
    InitializeNotificationsModule(env, exports);
    InitializeDisplayModule(env, exports);
    InitializeAudioModule(env, exports);

    // Retorna o objeto 'exports' agora preenchido com todas as funções de todos os módulos.
    return exports;
}

// --- Registro do Módulo ---
// Registra o addon no Node.js.
// O primeiro argumento ('electron_os_integration') deve corresponder exatamente
// ao 'target_name' definido no arquivo binding.gyp.
// O segundo argumento é a função de inicialização principal.
NODE_API_MODULE(electron_os_integration, Initialize)
