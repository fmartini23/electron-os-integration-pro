#import <napi.h>
#import <AppKit/AppKit.h>      // Para NSScreen e informações de HDR
#import <CoreGraphics/CoreGraphics.h> // Para controle de brilho

// --- Funções Auxiliares ---

// Função auxiliar para obter o serviço de display principal
static io_service_t GetMainDisplayService() {
    // Obtém o ID da tela principal
    CGDirectDisplayID mainDisplayID = CGMainDisplayID();
    // Obtém o serviço IOKit correspondente a essa tela
    return CGDisplayIOServicePort(mainDisplayID);
}

// --- Implementações das Funções da API ---

// Função para verificar se o modo HDR está ativo na tela principal
Napi::Value IsHDRActive(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    bool isHDR = false;

    // Bloco @autoreleasepool para gerenciar a memória dos objetos AppKit
    @autoreleasepool {
        NSScreen *mainScreen = [NSScreen mainScreen];
        if (mainScreen) {
            // A propriedade maximumPotentialExtendedDynamicRangeColorComponentValue é > 1.0 em telas HDR.
            // Se o valor atual (maximumExtendedDynamicRangeColorComponentValue) também for > 1.0,
            // significa que o modo EDR (Extended Dynamic Range), ou seja, HDR, está ativo.
            if ([mainScreen respondsToSelector:@selector(maximumExtendedDynamicRangeColorComponentValue)]) {
                if ([mainScreen maximumExtendedDynamicRangeColorComponentValue] > 1.0) {
                    isHDR = true;
                }
            }
        }
    }

    return Napi::Boolean::New(env, isHDR);
}

// Função para obter o brilho da tela (0.0 a 1.0)
Napi::Value GetBrightness(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    io_service_t service = GetMainDisplayService();
    if (service == 0) {
        Napi::Error::New(env, "Não foi possível obter o serviço de display principal.").ThrowAsJavaScriptException();
        return env.Null();
    }

    float brightness = 0.0f;
    // A chave kIODisplayBrightnessKey é a propriedade que controla o brilho
    kern_return_t result = IODisplayGetFloatParameter(service, kNilOptions, CFSTR(kIODisplayBrightnessKey), &brightness);

    if (result != kIOReturnSuccess) {
        Napi::Error::New(env, "Falha ao obter o brilho da tela.").ThrowAsJavaScriptException();
        return env.Null();
    }

    return Napi::Number::New(env, brightness);
}

// Função para definir o brilho da tela (0.0 a 1.0)
Napi::Value SetBrightness(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    if (info.Length() < 1 || !info[0].IsNumber()) {
        Napi::TypeError::New(env, "Um número (nível de brilho) é esperado.").ThrowAsJavaScriptException();
        return env.Null();
    }

    float brightness = info[0].As<Napi::Number>().FloatValue();
    if (brightness < 0.0f) brightness = 0.0f;
    if (brightness > 1.0f) brightness = 1.0f;

    io_service_t service = GetMainDisplayService();
    if (service == 0) {
        Napi::Error::New(env, "Não foi possível obter o serviço de display principal.").ThrowAsJavaScriptException();
        return env.Null();
    }

    kern_return_t result = IODisplaySetFloatParameter(service, kNilOptions, CFSTR(kIODisplayBrightnessKey), brightness);

    if (result != kIOReturnSuccess) {
        // A falha aqui geralmente significa que a aplicação não tem permissão.
        // O controle de brilho pode exigir permissões específicas.
        Napi::Error::New(env, "Falha ao definir o brilho da tela. Verifique as permissões da aplicação.").ThrowAsJavaScriptException();
        return env.Null();
    }

    return env.Undefined();
}
