#include <napi.h>

// --- Declarações de Funções ---
// As funções só serão declaradas se estivermos em uma plataforma suportada (Windows ou macOS).
#if defined(_WIN32) || defined(__APPLE__)
// Função para inicializar o sistema de notificações e registrar o callback de eventos.
Napi::Value InitializeNotifications(const Napi::CallbackInfo& info);

// Função para enviar uma notificação.
Napi::Value SendNotification(const Napi::CallbackInfo& info);
#endif


// --- Função de Inicialização do Módulo de Notificações ---
// Esta função adiciona as funções de notificações ao objeto 'exports' do módulo.
void InitializeNotificationsModule(Napi::Env env, Napi::Object exports) {
    // As funções só serão registradas no 'exports' se estivermos em uma plataforma suportada.
    #if defined(_WIN32) || defined(__APPLE__)
    exports.Set("initializeNotifications", Napi::Function::New(env, InitializeNotifications));
    exports.Set("sendNotification", Napi::Function::New(env, SendNotification));
    #endif
}
