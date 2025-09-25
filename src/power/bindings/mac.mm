#import <napi.h>
#import <Foundation/Foundation.h>
#import <IOKit/ps/IOPowerSources.h>
#import <IOKit/pwr_mgt/IOPMLib.h>

// Variável global para armazenar o ID da nossa asserção de energia (bloqueio de suspensão)
static IOPMAssertionID assertionID = kIOPMNullAssertionID;

// Função para obter o estado da bateria
Napi::Value GetBatteryState(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();

    // Obtém as informações da fonte de energia
    CFTypeRef powerSourcesInfo = IOPSCopyPowerSourcesInfo();
    if (powerSourcesInfo == NULL) {
        // Não é necessariamente um erro, pode ser um desktop (iMac, Mac Mini)
        Napi::Object result = Napi::Object::New(env);
        result.Set("isCharging", Napi::Boolean::New(env, false));
        result.Set("percentage", Napi::Number::New(env, 100));
        result.Set("error", "Nenhum dispositivo de bateria encontrado.");
        return result;
    }

    // Converte para uma lista de fontes de energia
    CFArrayRef powerSourcesList = IOPSCopyPowerSourcesList(powerSourcesInfo);
    if (CFArrayGetCount(powerSourcesList) == 0) {
        CFRelease(powerSourcesList);
        CFRelease(powerSourcesInfo);
        
        Napi::Object result = Napi::Object::New(env);
        result.Set("isCharging", Napi::Boolean::New(env, false));
        result.Set("percentage", Napi::Number::New(env, 100));
        result.Set("error", "Lista de fontes de energia vazia.");
        return result;
    }

    // Pega a primeira (e geralmente única) fonte de energia
    CFDictionaryRef batteryInfo = IOPSGetPowerSourceDescription(powerSourcesInfo, CFArrayGetValueAtIndex(powerSourcesList, 0));

    // Extrai os valores do dicionário
    NSNumber* percentage = (NSNumber*)CFDictionaryGetValue(batteryInfo, CFSTR(kIOPSCurrentCapacityKey));
    NSNumber* maxCapacity = (NSNumber*)CFDictionaryGetValue(batteryInfo, CFSTR(kIOPSMaxCapacityKey));
    CFStringRef powerSourceState = (CFStringRef)CFDictionaryGetValue(batteryInfo, CFSTR(kIOPSPowerSourceStateKey));

    bool isCharging = (CFStringCompare(powerSourceState, CFSTR(kIOPSACPowerValue), 0) == kCFCompareEqualTo);
    
    double finalPercentage = 100.0;
    if (percentage != nil && [percentage doubleValue] > 0) {
        finalPercentage = [percentage doubleValue];
    }

    // Cria o objeto de resultado para o JavaScript
    Napi::Object result = Napi::Object::New(env);
    result.Set("percentage", Napi::Number::New(env, finalPercentage));
    result.Set("isCharging", Napi::Boolean::New(env, isCharging));

    // Libera a memória dos objetos Core Foundation
    CFRelease(powerSourcesList);
    CFRelease(powerSourcesInfo);

    return result;
}

// Função para prevenir que o sistema entre em modo de suspensão
Napi::Value PreventSystemSleep(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();

    if (info.Length() < 1 || !info[0].IsString()) {
        Napi::TypeError::New(env, "Uma string de motivo é necessária.").ThrowAsJavaScriptException();
        return env.Null();
    }

    // Se já existe um bloqueio, libera antes de criar um novo
    if (assertionID != kIOPMNullAssertionID) {
        IOPMAssertionRelease(assertionID);
    }

    // A string de motivo é importante para o macOS exibir no Monitor de Atividade
    std::string reasonStr = info[0].As<Napi::String>().Utf8Value();
    CFStringRef reasonForActivity = CFStringCreateWithCString(kCFAllocatorDefault, reasonStr.c_str(), kCFStringEncodingUTF8);

    // Cria a "asserção" para prevenir a suspensão do sistema (não apenas da tela)
    IOReturn success = IOPMAssertionCreateWithName(
        kIOPMAssertionTypeNoIdleSleep, // Previne a suspensão por inatividade
        kIOPMAssertionLevelOn,         // Nível da asserção (ligado)
        reasonForActivity,
        &assertionID
    );

    CFRelease(reasonForActivity);

    if (success != kIOReturnSuccess) {
        Napi::Error::New(env, "Falha ao criar o bloqueio de suspensão (IOPMAssertionCreateWithName).").ThrowAsJavaScriptException();
        return env.Null();
    }

    // Retorna o ID da asserção para o JavaScript (embora o gerenciamento seja interno aqui)
    return Napi::Number::New(env, static_cast<double>(assertionID));
}

// Função para permitir que o sistema entre em modo de suspensão
Napi::Value AllowSystemSleep(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();

    if (assertionID != kIOPMNullAssertionID) {
        IOReturn success = IOPMAssertionRelease(assertionID);
        if (success == kIOReturnSuccess) {
            assertionID = kIOPMNullAssertionID;
        } else {
            // Opcional: logar um aviso se a liberação falhar
        }
    }

    return env.Undefined();
}
