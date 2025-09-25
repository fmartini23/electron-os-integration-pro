#include <napi.h>
#include <windows.h>
#include <powrprof.h> // Para futuras APIs mais detalhadas, se necessário

// Função para obter o estado da bateria
Napi::Value GetBatteryState(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();

    SYSTEM_POWER_STATUS powerStatus;

    // Chama a função da API do Windows para obter o status de energia
    if (!GetSystemPowerStatus(&powerStatus)) {
        Napi::Error::New(env, "Falha ao chamar GetSystemPowerStatus.").ThrowAsJavaScriptException();
        return env.Null();
    }

    // O campo ACLineStatus indica se o sistema está conectado à tomada
    bool isCharging = (powerStatus.ACLineStatus == 1);

    // O campo BatteryFlag indica se há uma bateria. 128 significa "sem bateria".
    // 255 significa "desconhecido", que também tratamos como sem bateria.
    if (powerStatus.BatteryFlag == 128 || powerStatus.BatteryFlag == 255) {
        Napi::Object result = Napi::Object::New(env);
        result.Set("isCharging", Napi::Boolean::New(env, isCharging)); // Pode ser true em um desktop
        result.Set("percentage", Napi::Number::New(env, 100));
        result.Set("error", "Nenhum dispositivo de bateria encontrado.");
        return result;
    }

    // O campo BatteryLifePercent contém a porcentagem da bateria (0-100)
    double percentage = static_cast<double>(powerStatus.BatteryLifePercent);

    // Cria o objeto de resultado para o JavaScript
    Napi::Object result = Napi::Object::New(env);
    result.Set("percentage", Napi::Number::New(env, percentage));
    result.Set("isCharging", Napi::Boolean::New(env, isCharging));

    return result;
}

// Função para prevenir que o sistema entre em modo de suspensão
Napi::Value PreventSystemSleep(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();

    // ES_CONTINUOUS: Mantém o estado até que seja explicitamente revertido.
    // ES_SYSTEM_REQUIRED: Força o sistema a ficar ativo, prevenindo a suspensão.
    // ES_DISPLAY_REQUIRED: (Opcional) Mantém a tela ligada. Podemos adicionar isso depois.
    EXECUTION_STATE previousState = SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED);

    if (previousState == 0) {
        Napi::Error::New(env, "Falha ao chamar SetThreadExecutionState para prevenir a suspensão.").ThrowAsJavaScriptException();
        return env.Null();
    }

    // No Windows, não há um "ID" de bloqueio para retornar. A chamada simplesmente
    // afeta o estado do processo. Retornamos um valor simbólico (1) para consistência.
    return Napi::Number::New(env, 1);
}

// Função para permitir que o sistema entre em modo de suspensão
Napi::Value AllowSystemSleep(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();

    // Para reverter o estado, chamamos SetThreadExecutionState apenas com ES_CONTINUOUS.
    // Isso informa ao sistema que a aplicação não precisa mais manter o sistema ativo.
    EXECUTION_STATE previousState = SetThreadExecutionState(ES_CONTINUOUS);

    if (previousState == 0) {
        // Isso não deveria acontecer em uma operação de liberação, mas é bom verificar.
        // Não lançamos um erro aqui para não quebrar a aplicação em uma operação de limpeza.
    }

    return env.Undefined();
}
