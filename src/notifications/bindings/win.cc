// Desativa avisos comuns do C++/WinRT
#pragma warning(disable : 4100)

#include <napi.h>
#include <windows.h>
#include <string>

// Includes do C++/WinRT
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Data.Xml.Dom.h>
#include <winrt/Windows.UI.Notifications.h>

// É necessário fazer o link com a runtime do WindowsApp.sdk
#pragma comment(lib, "windowsapp")

using namespace winrt;
using namespace Windows::Foundation;
using namespace Windows::Data::Xml::Dom;
using namespace Windows::UI::Notifications;

// --- Delegate (Ativador) para lidar com as respostas das notificações ---

// Variável global para a função de callback JavaScript
static Napi::ThreadSafeFunction g_tsfnCallback;

// O AUMID da sua aplicação. DEVE ser o mesmo configurado no atalho do Menu Iniciar.
const wchar_t* AUMID = L"FernandoMartini.ElectronOSIntegrationPro.Example";

// Classe COM que será ativada pelo sistema operacional
struct NotificationActivator : implements<NotificationActivator, INotificationActivationCallback>
{
    // Método chamado quando o usuário interage com a notificação
    STDMETHODIMP Activate(
        LPCWSTR appUserModelId,
        LPCWSTR invokedArgs,
        const NOTIFICATION_USER_INPUT_DATA* data,
        ULONG count)
    {
        if (!g_tsfnCallback) {
            return S_OK;
        }

        std::wstring args_str = invokedArgs;
        std::string notificationId = "";
        std::string actionId = "";
        std::string responseText = "";

        // O formato dos argumentos é "action=actionId&notificationId=123"
        Uri uri(L"http://dummy.com?" + args_str );
        auto params = uri.QueryParsed();
        
        try {
            notificationId = to_string(params.GetFirstValueByName(L"notificationId"));
            actionId = to_string(params.GetFirstValueByName(L"action"));
        } catch(...) { /* Ignora se os parâmetros não existirem */ }

        // Pega o texto digitado pelo usuário
        for (ULONG i = 0; i < count; i++) {
            if (wcscmp(data[i].Key, L"replyText") == 0) {
                responseText = to_string(data[i].Value);
                break;
            }
        }

        // Envia os dados para o JavaScript de forma segura
        g_tsfnCallback.BlockingCall([notificationId, actionId, responseText](Napi::Env env, Napi::Function jsCallback) {
            Napi::Object result = Napi::Object::New(env);
            result.Set("notificationId", Napi::String::New(env, notificationId));
            result.Set("actionId", Napi::String::New(env, actionId));
            if (!responseText.empty()) {
                result.Set("responseText", Napi::String::New(env, responseText));
            }
            jsCallback.Call({result});
        });

        return S_OK;
    }
};

// --- Implementação da API ---

// Função para inicializar o sistema de notificações
Napi::Value InitializeNotifications(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    winrt::init_apartment(); // Inicializa o COM/WinRT para este thread

    if (info.Length() < 2 || !info[0].IsString() || !info[1].IsFunction()) {
        Napi::TypeError::New(env, "Um AUMID (string) e uma função de callback são necessários.").ThrowAsJavaScriptException();
        return env.Null();
    }

    // Registra a classe COM do ativador. Isso só precisa ser feito uma vez.
    CoRegisterClassObject(
        __uuidof(NotificationActivator),
        make<NotificationActivator>().get(),
        CLSCTX_LOCAL_SERVER,
        REGCLS_SINGLEUSE,
        nullptr);

    // Armazena a função de callback globalmente de forma thread-safe
    g_tsfnCallback = Napi::ThreadSafeFunction::New(
        env,
        info[1].As<Napi::Function>(),
        "Notification Callback",
        0, 1,
        [](Napi::Env) { g_tsfnCallback = nullptr; }
    );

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

    // Constrói o payload XML para a notificação
    std::wstring xml_payload = L"<toast launch=\"action=default&amp;notificationId=" + to_hstring(id) + L"\">"
        L"<visual>"
            L"<binding template=\"ToastGeneric\">"
                L"<text>" + to_hstring(title) + L"</text>"
                L"<text>" + to_hstring(body) + L"</text>"
            L"</binding>"
        L"</visual>"
        L"<actions>"
            L"<input id=\"replyText\" type=\"text\" placeholderContent=\"Digite sua resposta...\"/>"
            L"<action activationType=\"background\" content=\"Responder\" arguments=\"action=reply&amp;notificationId=" + to_hstring(id) + L"\"/>"
            L"<action activationType=\"protocol\" content=\"Mostrar\" arguments=\"myapp:show?id=" + to_hstring(id) + L"\"/>"
        L"</actions>"
    L"</toast>";

    XmlDocument doc;
    doc.LoadXml(xml_payload);

    // Cria a notificação a partir do XML
    ToastNotification notification(doc);
    notification.Tag(to_hstring(id)); // Tag para identificar a notificação

    // Envia a notificação
    ToastNotifier notifier = ToastNotificationManager::CreateToastNotifier(AUMID);
    notifier.Show(notification);

    return env.Undefined();
}
