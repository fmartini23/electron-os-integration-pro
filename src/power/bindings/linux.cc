#include <napi.h>
#include <upower.h> // Biblioteca UPower GLib

// Função para obter o estado da bateria
Napi::Value GetBatteryState(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();

    // Inicializa o cliente UPower
    UpClient* client = up_client_new();
    if (!client) {
        Napi::Error::New(env, "Falha ao inicializar o cliente UPower.").ThrowAsJavaScriptException();
        return env.Null();
    }

    // Obtém o dispositivo de exibição (geralmente a bateria principal ou a soma delas)
    UpDevice* device = up_client_get_display_device(client);
    if (!device) {
        g_object_unref(client);
        // Não é um erro, pode ser um desktop sem bateria. Retorna um estado padrão.
        Napi::Object result = Napi::Object::New(env);
        result.Set("isCharging", Napi::Boolean::New(env, false));
        result.Set("percentage", Napi::Number::New(env, 100));
        result.Set("error", "Nenhum dispositivo de bateria encontrado.");
        return result;
    }

    // Atualiza as propriedades do dispositivo (faz a chamada D-Bus)
    gboolean refreshed = up_device_refresh_sync(device, NULL, NULL);
    if (!refreshed) {
        g_object_unref(device);
        g_object_unref(client);
        Napi::Error::New(env, "Falha ao atualizar os dados do dispositivo de energia.").ThrowAsJavaScriptException();
        return env.Null();
    }

    // Extrai as informações
    double percentage = up_device_get_percentage(device);
    UpDeviceState state = up_device_get_state(device);
    
    bool isCharging = (state == UP_DEVICE_STATE_CHARGING || state == UP_DEVICE_STATE_PENDING_CHARGE);

    // Cria o objeto de resultado para o JavaScript
    Napi::Object result = Napi::Object::New(env);
    result.Set("percentage", Napi::Number::New(env, percentage));
    result.Set("isCharging", Napi::Boolean::New(env, isCharging));

    // Libera a memória dos objetos GLib
    g_object_unref(device);
    g_object_unref(client);

    return result;
}

// Função para prevenir que o sistema entre em modo de suspensão
// NOTA: A implementação para Linux é mais complexa e geralmente feita via D-Bus.
// Esta é uma implementação de placeholder.
Napi::Value PreventSystemSleep(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    // TODO: Implementar usando a interface "org.freedesktop.PowerManagement.Inhibit" do D-Bus
    // ou a interface "org.gnome.SessionManager.Inhibit".
    // Por enquanto, retorna um ID de bloqueio fictício.
    return Napi::Number::New(env, 12345);
}

// Função para permitir que o sistema entre em modo de suspensão
Napi::Value AllowSystemSleep(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    // TODO: Implementar a liberação do bloqueio D-Bus usando o ID fornecido.
    return env.Undefined();
}
