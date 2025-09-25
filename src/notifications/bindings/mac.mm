#import <napi.h>
#import <UserNotifications/UserNotifications.h>

// --- Delegate para lidar com as respostas das notificações ---

// Variável global para a função de callback JavaScript
static Napi::ThreadSafeFunction g_tsfnCallback;

@interface NotificationDelegate : NSObject <UNUserNotificationCenterDelegate>
@end

@implementation NotificationDelegate

// Chamado quando a notificação é entregue enquanto o app está em primeiro plano.
// Decidimos apresentar a notificação mesmo assim.
- (void)userNotificationCenter:(UNUserNotificationCenter *)center
       willPresentNotification:(UNNotification *)notification
         withCompletionHandler:(void (^)(UNNotificationPresentationOptions options))completionHandler {
    completionHandler(UNNotificationPresentationOptionAlert | UNNotificationPresentationOptionSound | UNNotificationPresentationOptionBadge);
}

// Chamado quando o usuário interage com a notificação (clica nela ou em uma ação).
- (void)userNotificationCenter:(UNUserNotificationCenter *)center
didReceiveNotificationResponse:(UNNotificationResponse *)response
         withCompletionHandler:(void (^)(void))completionHandler {

    if (!g_tsfnCallback) {
        completionHandler();
        return;
    }

    NSString *notificationId = response.notification.request.identifier;
    NSString *actionId = response.actionIdentifier;
    
    // Se for uma resposta de texto, pega o texto digitado.
    NSString *responseText = nil;
    if ([response isKindOfClass:[UNTextInputNotificationResponse class]]) {
        responseText = [(UNTextInputNotificationResponse *)response userText];
    }

    // Prepara os dados para enviar ao JavaScript
    auto callback = [notificationId, actionId, responseText](Napi::Env env, Napi::Function jsCallback) {
        Napi::Object result = Napi::Object::New(env);
        result.Set("notificationId", Napi::String::New(env, [notificationId UTF8String]));
        result.Set("actionId", Napi::String::New(env, [actionId UTF8String]));
        if (responseText) {
            result.Set("responseText", Napi::String::New(env, [responseText UTF8String]));
        }
        jsCallback.Call({result});
    };

    // Chama a função JavaScript de forma segura
    g_tsfnCallback.BlockingCall(callback);

    completionHandler();
}

@end

// Instância global do nosso delegate
static NotificationDelegate *g_delegate;

// --- Implementação da API ---

// Função para inicializar o módulo de notificações e solicitar permissão.
Napi::Value InitializeNotifications(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();

    if (info.Length() < 1 || !info[1].IsFunction()) {
        Napi::TypeError::New(env, "Uma função de callback é necessária.").ThrowAsJavaScriptException();
        return env.Null();
    }
    
    // Armazena a função de callback globalmente de forma thread-safe
    g_tsfnCallback = Napi::ThreadSafeFunction::New(
        env,
        info[1].As<Napi::Function>(),
        "Notification Callback",
        0, 1,
        [](Napi::Env) { g_tsfnCallback = nullptr; } // Finalizador
    );

    @autoreleasepool {
        UNUserNotificationCenter *center = [UNUserNotificationCenter currentNotificationCenter];
        
        // Define nosso delegate para lidar com as interações
        if (g_delegate == nil) {
            g_delegate = [[NotificationDelegate alloc] init];
        }
        center.delegate = g_delegate;

        // Solicita autorização ao usuário
        [center requestAuthorizationWithOptions:(UNAuthorizationOptionAlert | UNAuthorizationOptionSound | UNAuthorizationOptionBadge)
                              completionHandler:^(BOOL granted, NSError *_Nullable error) {
            // O resultado da autorização pode ser enviado de volta para o JS se necessário
            // através de um callback separado ou de um evento.
        }];
    }
    return env.Undefined();
}

// Função para enviar uma notificação
Napi::Value SendNotification(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    if (info.Length() < 1 || !info[0].IsObject()) {
        Napi::TypeError::New(env, "Um objeto de opções de notificação é esperado.").ThrowAsJavaScriptException();
        return env.Null();
    }

    Napi::Object options = info[0].As<Napi::Object>();
    std::string title = options.Get("title").As<Napi::String>();
    std::string body = options.Get("body").As<Napi::String>();
    std::string id = options.Get("id").As<Napi::String>();
    std::string categoryId = "defaultCategory"; // Usaremos uma categoria para as ações

    @autoreleasepool {
        UNMutableNotificationContent *content = [[UNMutableNotificationContent alloc] init];
        content.title = [NSString stringWithUTF8String:title.c_str()];
        content.body = [NSString stringWithUTF8String:body.c_str()];
        content.sound = [UNNotificationSound defaultSound];
        content.categoryIdentifier = [NSString stringWithUTF8String:categoryId.c_str()];

        // Define as ações (botões)
        UNNotificationAction *replyAction = [UNTextInputNotificationAction
            actionWithIdentifier:@"reply"
            title:@"Responder"
            options:UNNotificationActionOptionNone
            textInputButtonTitle:@"Enviar"
            textInputPlaceholder:@"Digite sua resposta..."];

        UNNotificationAction *showAction = [UNNotificationAction
            actionWithIdentifier:@"show"
            title:@"Mostrar"
            options:UNNotificationActionOptionForeground];

        // Cria a categoria que contém as ações
        UNNotificationCategory *category = [UNNotificationCategory
            categoryWithIdentifier:content.categoryIdentifier
            actions:@[replyAction, showAction]
            intentIdentifiers:@[]
            options:UNNotificationCategoryOptionNone];
        
        UNUserNotificationCenter *center = [UNUserNotificationCenter currentNotificationCenter];
        [center setNotificationCategories:[NSSet setWithObject:category]];

        // Cria a requisição e a envia
        UNNotificationRequest *request = [UNNotificationRequest
            requestWithIdentifier:[NSString stringWithUTF8String:id.c_str()]
            content:content
            trigger:nil]; // nil = entregar imediatamente

        [center addNotificationRequest:request withCompletionHandler:^(NSError * _Nullable error) {
            if (error) {
                // Em uma implementação real, seria bom reportar este erro de volta ao JS
                NSLog(@"Erro ao enviar notificação: %@", error.localizedDescription);
            }
        }];
    }

    return env.Undefined();
}
