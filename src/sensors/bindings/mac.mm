#import <napi.h>
#import <Foundation/Foundation.h>
#import <IOKit/IOKitLib.h>

// Assinaturas de funções para a API não documentada do sensor de luz.
// Usamos extern "C" para garantir a ligação correta.
extern "C" {
    kern_return_t AppleLMUControllerOpen(io_connect_t *connect);
    kern_return_t AppleLMUControllerClose(io_connect_t connect);
    kern_return_t AppleLMUControllerGetSensorReading(io_connect_t connect, int index, uint64_t *value);
}

// Função para obter a leitura do sensor de luz ambiente
Napi::Value GetAmbientLightSensorValue(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    io_connect_t dataPort = 0;
    kern_return_t result;

    // 1. Encontra o serviço do sensor de luz
    io_service_t service = IOServiceGetMatchingService(kIOMasterPortDefault, IOServiceMatching("AppleLMUController"));
    if (!service) {
        Napi::Error::New(env, "Serviço do sensor de luz (AppleLMUController) não encontrado.").ThrowAsJavaScriptException();
        return env.Null();
    }

    // 2. Abre uma conexão com o serviço
    result = AppleLMUControllerOpen(&dataPort);
    if (result != KERN_SUCCESS) {
        IOObjectRelease(service);
        Napi::Error::New(env, "Falha ao abrir a conexão com o sensor de luz.").ThrowAsJavaScriptException();
        return env.Null();
    }

    // Libera a referência ao serviço, pois já temos a conexão (dataPort)
    IOObjectRelease(service);

    // 3. Lê os valores dos sensores.
    // Geralmente, existem dois sensores, um à esquerda (índice 0) e um à direita (índice 1) do teclado/tela.
    // Vamos ler ambos e retornar a média.
    uint64_t left_value = 0;
    uint64_t right_value = 0;

    result = AppleLMUControllerGetSensorReading(dataPort, 0, &left_value);
    if (result != KERN_SUCCESS) {
        // Não lança um erro, pois um dos sensores pode não existir.
        // Apenas loga um aviso seria o ideal em uma implementação final.
    }

    result = AppleLMUControllerGetSensorReading(dataPort, 1, &right_value);
    if (result != KERN_SUCCESS) {
        // Idem.
    }

    // 4. Fecha a conexão com o serviço
    AppleLMUControllerClose(dataPort);

    // Os valores retornados são geralmente muito altos. A normalização é necessária.
    // Um valor de ~500-1000 pode ser considerado um ambiente interno bem iluminado.
    // Um valor de 0-50 é um ambiente escuro.
    // A escala exata não é documentada, então retornamos a média bruta.
    double average_value = (left_value + right_value) / 2.0;

    return Napi::Number::New(env, average_value);
}
