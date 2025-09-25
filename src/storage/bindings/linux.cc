#include <napi.h>
#include <sys/stat.h> // Para stat()
#include <unistd.h>   // Para getpwuid, geteuid
#include <pwd.h>      // Para getpwuid
#include <string>
#include <vector>
#include <map>

// Estrutura para representar um serviço de nuvem
struct CloudService {
    std::string name;
    std::string path;
};

// Função para obter o diretório HOME do usuário atual
std::string GetHomeDirectory() {
    const char* homedir;
    if ((homedir = getenv("HOME")) == NULL) {
        // Se a variável de ambiente HOME não estiver definida, usa getpwuid
        homedir = getpwuid(geteuid())->pw_dir;
    }
    return (homedir) ? std::string(homedir) : "";
}

// Função para verificar se um diretório existe
bool DirectoryExists(const std::string& path) {
    struct stat info;
    if (stat(path.c_str(), &info) != 0) {
        return false; // Não foi possível obter o status do caminho
    }
    return (info.st_mode & S_IFDIR) != 0; // Verifica se é um diretório
}

// Função para obter os serviços de nuvem disponíveis
Napi::Value GetCloudServices(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    std::string homeDir = GetHomeDirectory();

    if (homeDir.empty()) {
        Napi::Error::New(env, "Não foi possível determinar o diretório HOME do usuário.").ThrowAsJavaScriptException();
        return env.Null();
    }

    // Mapeia nomes de serviços para seus caminhos de diretório padrão
    std::map<std::string, std::string> knownServices;
    knownServices["Google Drive"] = homeDir + "/Google Drive";
    knownServices["Dropbox"] = homeDir + "/Dropbox";
    // O OneDrive no Linux (via clientes de terceiros) não tem um local padrão fixo, então é omitido por simplicidade.
    // O iCloud não tem cliente oficial para Linux.

    Napi::Array servicesArray = Napi::Array::New(env);
    uint32_t index = 0;

    for (const auto& pair : knownServices) {
        const std::string& serviceName = pair.first;
        const std::string& servicePath = pair.second;

        if (DirectoryExists(servicePath)) {
            Napi::Object serviceObj = Napi::Object::New(env);
            serviceObj.Set("name", Napi::String::New(env, serviceName));
            serviceObj.Set("path", Napi::String::New(env, servicePath));
            serviceObj.Set("isAvailable", Napi::Boolean::New(env, true));
            servicesArray[index++] = serviceObj;
        }
    }

    return servicesArray;
}

// Função para monitorar um diretório (placeholder)
Napi::Value WatchDirectory(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();

    // TODO: Implementar o monitoramento de diretório usando inotify.
    // A implementação correta requer:
    // 1. Criar um descritor de arquivo inotify com `inotify_init()`.
    // 2. Adicionar um "watch" no diretório com `inotify_add_watch()`.
    // 3. Criar um thread de trabalho (worker thread) para não bloquear o loop de eventos do Node.js.
    // 4. Nesse thread, usar `read()` para bloquear e esperar por eventos do inotify.
    // 5. Quando um evento for recebido, usar uma `Napi::ThreadSafeFunction` para chamar de volta
    //    uma função JavaScript a partir do thread de trabalho de forma segura.
    // 6. A função deve retornar um objeto que permita ao usuário parar o monitoramento (fechando o descritor e o thread).

    Napi::Error::New(env, "WatchDirectory ainda não foi implementado para Linux.").ThrowAsJavaScriptException();
    return env.Null();
}
