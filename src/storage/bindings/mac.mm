#import <napi.h>
#import <Foundation/Foundation.h>
#import <CoreServices/CoreServices.h>

// Estrutura para armazenar os dados necessários para o monitoramento
struct WatcherData {
    Napi::ThreadSafeFunction tsfn; // Função thread-safe para chamar o callback JS
    FSEventStreamRef stream;       // Referência ao stream de eventos
    std::string path;              // Caminho sendo monitorado
};

// Callback que o FSEvents chamará quando ocorrerem eventos
void fs_event_callback(
    ConstFSEventStreamRef streamRef,
    void *clientCallBackInfo,
    size_t numEvents,
    void *eventPaths,
    const FSEventStreamEventFlags eventFlags[],
    const FSEventStreamEventId eventIds[]
) {
    WatcherData* data = static_cast<WatcherData*>(clientCallBackInfo);
    char **paths = (char **)eventPaths;

    // Adquire a função thread-safe para uso
    data->tsfn.Acquire();

    for (size_t i = 0; i < numEvents; i++) {
        std::string pathStr(paths[i]);
        
        // Prepara os dados para enviar ao JavaScript
        auto callback = [pathStr](Napi::Env env, Napi::Function jsCallback) {
            // O FSEvents não detalha o tipo de evento (criação, exclusão),
            // apenas informa que "algo mudou" no caminho.
            jsCallback.Call({Napi::String::New(env, "change"), Napi::String::New(env, pathStr)});
        };

        // Chama a função JavaScript de forma segura a partir deste thread
        napi_status status = data->tsfn.BlockingCall(callback);
        if (status != napi_ok) {
            // Se a chamada falhar, provavelmente o contexto JS foi destruído.
            // Podemos parar de tentar enviar eventos.
            break;
        }
    }
    
    // Libera a função thread-safe
    data->tsfn.Release();
}

// Função para iniciar o monitoramento de um diretório
Napi::Value WatchDirectory(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();

    if (info.Length() < 2 || !info[0].IsString() || !info[1].IsFunction()) {
        Napi::TypeError::New(env, "São necessários um caminho (string) e um callback (function).").ThrowAsJavaScriptException();
        return env.Null();
    }

    std::string path = info[0].As<Napi::String>().Utf8Value();
    Napi::Function callback = info[1].As<Napi::Function>();

    // Cria os dados do watcher
    WatcherData* data = new WatcherData();
    data->path = path;
    data->stream = nullptr;

    // Cria a função thread-safe para o callback
    data->tsfn = Napi::ThreadSafeFunction::New(
        env,
        callback,
        "FSEvents Callback",
        0, // Tamanho ilimitado da fila
        1, // Apenas um thread irá usar
        [data](Napi::Env) { // Finalizador chamado quando o TSFN é destruído
            // Limpeza: para o stream e deleta os dados
            if (data->stream) {
                FSEventStreamStop(data->stream);
                FSEventStreamInvalidate(data->stream);
                FSEventStreamRelease(data->stream);
            }
            delete data;
        }
    );

    // Configura o stream de eventos
    CFStringRef pathRef = CFStringCreateWithCString(NULL, path.c_str(), kCFStringEncodingUTF8);
    CFArrayRef pathsToWatch = CFArrayCreate(NULL, (const void**)&pathRef, 1, NULL);
    
    FSEventStreamContext context = {0, data, NULL, NULL, NULL};
    
    data->stream = FSEventStreamCreate(
        NULL,
        &fs_event_callback,
        &context,
        pathsToWatch,
        kFSEventStreamEventIdSinceNow,
        1.0, // Latência em segundos
        kFSEventStreamCreateFlagFileEvents | kFSEventStreamCreateFlagUseCFTypes
    );

    // Associa o stream a um loop de eventos (o loop de eventos principal da aplicação)
    FSEventStreamScheduleWithRunLoop(data->stream, CFRunLoopGetCurrent(), kCFRunLoopDefaultMode);
    FSEventStreamStart(data->stream);

    CFRelease(pathsToWatch);
    CFRelease(pathRef);

    // Retorna um objeto que permite parar o monitoramento
    Napi::Object controlObject = Napi::Object::New(env);
    controlObject.Set("stop", Napi::Function::New(env, [tsfn = data->tsfn](const Napi::CallbackInfo& info) {
        // Ao chamar stop(), liberamos a função thread-safe, o que aciona seu finalizador para a limpeza.
        tsfn.Release();
    }));

    return controlObject;
}

// Função para obter os serviços de nuvem disponíveis
Napi::Value GetCloudServices(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    Napi::Array servicesArray = Napi::Array::New(env);
    uint32_t index = 0;

    // Usamos um bloco @autoreleasepool para gerenciar a memória dos objetos Objective-C
    @autoreleasepool {
        // 1. Detectar iCloud Drive
        // Esta chamada pode ser nula se o usuário não estiver logado no iCloud
        NSURL *iCloudURL = [[NSFileManager defaultManager] URLForUbiquityContainerIdentifier:nil];
        if (iCloudURL) {
            Napi::Object serviceObj = Napi::Object::New(env);
            serviceObj.Set("name", Napi::String::New(env, "iCloud Drive"));
            serviceObj.Set("path", Napi::String::New(env, [[iCloudURL path] UTF8String]));
            serviceObj.Set("isAvailable", Napi::Boolean::New(env, true));
            servicesArray[index++] = serviceObj;
        }

        // 2. Detectar outros serviços (Dropbox, Google Drive)
        NSString *homeDir = NSHomeDirectory();
        NSDictionary<NSString*, NSString*> *knownServices = @{
            @"Dropbox": [homeDir stringByAppendingPathComponent:@"Dropbox"],
            @"Google Drive": [homeDir stringByAppendingPathComponent:@"Google Drive"]
        };

        for (NSString* serviceName in knownServices) {
            NSString* servicePath = knownServices[serviceName];
            BOOL isDir;
            if ([[NSFileManager defaultManager] fileExistsAtPath:servicePath isDirectory:&isDir] && isDir) {
                Napi::Object serviceObj = Napi::Object::New(env);
                serviceObj.Set("name", Napi::String::New(env, [serviceName UTF8String]));
                serviceObj.Set("path", Napi::String::New(env, [servicePath UTF8String]));
                serviceObj.Set("isAvailable", Napi::Boolean::New(env, true));
                servicesArray[index++] = serviceObj;
            }
        }
    }

    return servicesArray;
}
