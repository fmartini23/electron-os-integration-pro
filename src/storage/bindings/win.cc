#include <napi.h>
#include <windows.h>
#include <shlobj.h> // Para SHGetKnownFolderPath
#include <string>
#include <vector>
#include <thread>
#include <memory>

// --- Início: Monitoramento de Diretório ---

// Estrutura para passar dados para o thread de monitoramento
struct WatcherData {
    std::wstring path;
    Napi::ThreadSafeFunction tsfn;
    HANDLE hStopEvent; // Evento para sinalizar a parada do thread
};

// Função que executa no thread de trabalho para monitorar o diretório
void DirectoryWatcherThread(WatcherData* data) {
    HANDLE hDir = CreateFileW(
        data->path.c_str(),
        FILE_LIST_DIRECTORY,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL,
        OPEN_EXISTING,
        FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OVERLAPPED,
        NULL
    );

    if (hDir == INVALID_HANDLE_VALUE) {
        // Não foi possível abrir o diretório, então liberamos a TSFN para sinalizar o fim.
        data->tsfn.Release();
        return;
    }

    OVERLAPPED overlapped;
    overlapped.hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
    
    BYTE buffer[4096];
    DWORD bytesReturned;

    HANDLE waitHandles[2] = { overlapped.hEvent, data->hStopEvent };

    while (true) {
        if (!ReadDirectoryChangesW(
            hDir,
            buffer,
            sizeof(buffer),
            TRUE, // Monitorar subdiretórios
            FILE_NOTIFY_CHANGE_FILE_NAME | FILE_NOTIFY_CHANGE_DIR_NAME | FILE_NOTIFY_CHANGE_LAST_WRITE,
            &bytesReturned,
            &overlapped,
            NULL
        )) {
            break; // Erro ao ler, sai do loop
        }

        DWORD waitStatus = WaitForMultipleObjects(2, waitHandles, FALSE, INFINITE);

        if (waitStatus == WAIT_OBJECT_0) { // Evento de alteração de diretório
            DWORD offset = 0;
            FILE_NOTIFY_INFORMATION* pni;

            do {
                pni = (FILE_NOTIFY_INFORMATION*)(buffer + offset);
                
                // Converte o nome do arquivo de WCHAR* para std::string
                int len = WideCharToMultiByte(CP_UTF8, 0, pni->FileName, pni->FileNameLength / sizeof(WCHAR), NULL, 0, NULL, NULL);
                std::string filename(len, 0);
                WideCharToMultiByte(CP_UTF8, 0, pni->FileName, pni->FileNameLength / sizeof(WCHAR), &filename[0], len, NULL, NULL);

                std::string action;
                switch (pni->Action) {
                    case FILE_ACTION_ADDED: action = "added"; break;
                    case FILE_ACTION_REMOVED: action = "removed"; break;
                    case FILE_ACTION_MODIFIED: action = "modified"; break;
                    case FILE_ACTION_RENAMED_OLD_NAME: action = "renamed_old"; break;
                    case FILE_ACTION_RENAMED_NEW_NAME: action = "renamed_new"; break;
                    default: action = "unknown"; break;
                }

                // Envia o evento para o JavaScript de forma segura
                data->tsfn.BlockingCall([action, filename](Napi::Env env, Napi::Function jsCallback) {
                    jsCallback.Call({Napi::String::New(env, action), Napi::String::New(env, filename)});
                });

                offset += pni->NextEntryOffset;
            } while (pni->NextEntryOffset != 0);

            ResetEvent(overlapped.hEvent);
        } else { // WAIT_OBJECT_0 + 1 (hStopEvent) ou erro
            break; // Sinal de parada recebido ou erro, sai do loop
        }
    }

    // Limpeza
    CloseHandle(hDir);
    CloseHandle(overlapped.hEvent);
    data->tsfn.Release(); // Libera a TSFN, o que acionará o finalizador
}

// Função para iniciar o monitoramento de um diretório
Napi::Value WatchDirectory(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();

    if (info.Length() < 2 || !info[0].IsString() || !info[1].IsFunction()) {
        Napi::TypeError::New(env, "São necessários um caminho (string) e um callback (function).").ThrowAsJavaScriptException();
        return env.Null();
    }

    std::string path_utf8 = info[0].As<Napi::String>().Utf8Value();
    int len = MultiByteToWideChar(CP_UTF8, 0, path_utf8.c_str(), -1, NULL, 0);
    std::wstring path_w(len, 0);
    MultiByteToWideChar(CP_UTF8, 0, path_utf8.c_str(), -1, &path_w[0], len);
    // Remove o caractere nulo extra que MultiByteToWideChar pode adicionar
    path_w.pop_back();

    Napi::Function callback = info[1].As<Napi::Function>();

    WatcherData* data = new WatcherData();
    data->path = path_w;
    data->hStopEvent = CreateEvent(NULL, TRUE, FALSE, NULL);

    data->tsfn = Napi::ThreadSafeFunction::New(
        env,
        callback,
        "Directory Watcher Callback",
        0, 1,
        [data](Napi::Env) { // Finalizador
            CloseHandle(data->hStopEvent);
            delete data;
        }
    );

    // Inicia o thread de monitoramento
    std::thread(DirectoryWatcherThread, data).detach();

    // Retorna um objeto para parar o monitoramento
    Napi::Object controlObject = Napi::Object::New(env);
    controlObject.Set("stop", Napi::Function::New(env, [hStopEvent = data->hStopEvent](const Napi::CallbackInfo& info) {
        SetEvent(hStopEvent); // Sinaliza para o thread parar
    }));

    return controlObject;
}

// --- Fim: Monitoramento de Diretório ---
// --- Início: Detecção de Serviços de Nuvem ---

// Função auxiliar para ler um valor de string do registro do Windows
std::string GetRegStringValue(HKEY hKey, const std::wstring& subKey, const std::wstring& valueName) {
    HKEY hSubKey;
    if (RegOpenKeyExW(hKey, subKey.c_str(), 0, KEY_READ, &hSubKey) != ERROR_SUCCESS) {
        return "";
    }

    WCHAR buffer[MAX_PATH];
    DWORD bufferSize = sizeof(buffer);
    if (RegQueryValueExW(hSubKey, valueName.c_str(), NULL, NULL, (LPBYTE)buffer, &bufferSize) != ERROR_SUCCESS) {
        RegCloseKey(hSubKey);
        return "";
    }

    RegCloseKey(hSubKey);

    int len = WideCharToMultiByte(CP_UTF8, 0, buffer, -1, NULL, 0, NULL, NULL);
    std::string result(len, 0);
    WideCharToMultiByte(CP_UTF8, 0, buffer, -1, &result[0], len, NULL, NULL);
    
    // Remove o caractere nulo extra
    if (!result.empty()) {
        result.pop_back();
    }
    return result;
}

// Função para obter os serviços de nuvem disponíveis
Napi::Value GetCloudServices(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    Napi::Array servicesArray = Napi::Array::New(env);
    uint32_t index = 0;

    // 1. Detectar OneDrive
    std::string oneDrivePath = GetRegStringValue(HKEY_CURRENT_USER, L"Software\\Microsoft\\OneDrive", L"UserFolder");
    if (oneDrivePath.empty()) { // Fallback para variável de ambiente
        char* pOneDrive = nullptr;
        size_t len;
        _dupenv_s(&pOneDrive, &len, "OneDrive");
        if (pOneDrive) {
            oneDrivePath = pOneDrive;
            free(pOneDrive);
        }
    }
    if (!oneDrivePath.empty()) {
        Napi::Object serviceObj = Napi::Object::New(env);
        serviceObj.Set("name", "OneDrive");
        serviceObj.Set("path", oneDrivePath);
        serviceObj.Set("isAvailable", true);
        servicesArray[index++] = serviceObj;
    }

    // 2. Detectar Dropbox
    std::string dropboxPath = GetRegStringValue(HKEY_CURRENT_USER, L"Software\\Dropbox\\Client\\2.0", L"path");
    if (dropboxPath.empty()) { // Fallback para método antigo
        dropboxPath = GetRegStringValue(HKEY_CURRENT_USER, L"Software\\Dropbox", L"InstallPath");
    }
    if (!dropboxPath.empty()) {
        Napi::Object serviceObj = Napi::Object::New(env);
        serviceObj.Set("name", "Dropbox");
        serviceObj.Set("path", dropboxPath);
        serviceObj.Set("isAvailable", true);
        servicesArray[index++] = serviceObj;
    }

    // 3. Detectar Google Drive (Drive File Stream / Backup and Sync)
    std::string gdrivePath = GetRegStringValue(HKEY_CURRENT_USER, L"Software\\Google\\Drive", L"RootFolder");
    if (!gdrivePath.empty()) {
        Napi::Object serviceObj = Napi::Object::New(env);
        serviceObj.Set("name", "Google Drive");
        serviceObj.Set("path", gdrivePath);
        serviceObj.Set("isAvailable", true);
        servicesArray[index++] = serviceObj;
    }

    return servicesArray;
}

// --- Fim: Detecção de Serviços de Nuvem ---
