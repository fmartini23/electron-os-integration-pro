#include <napi.h>
#include <windows.h>
#include <sensorsapi.h> // API de Sensores do Windows
#include <sensors.h>    // Definições de sensores, como SENSOR_TYPE_AMBIENT_LIGHT
#include <propkeydef.h> // Para PKEY_Light_Lux

// É necessário fazer o link com sensorsapi.lib e propsys.lib
// O propsys.lib é necessário para as definições de PROPERTYKEY
#pragma comment(lib, "sensorsapi.lib")
#pragma comment(lib, "propsys.lib")

// Função para obter a leitura do sensor de luz ambiente
Napi::Value GetAmbientLightSensorValue(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    HRESULT hr;

    // 1. Inicializa o COM para este thread. Essencial para usar a API de Sensores.
    hr = CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    if (FAILED(hr)) {
        // Se já estiver inicializado, está OK. Outros erros são problemáticos.
        if (hr != RPC_E_CHANGED_MODE) {
            Napi::Error::New(env, "Falha ao inicializar COM (CoInitializeEx).").ThrowAsJavaScriptException();
            return env.Null();
        }
    }

    ISensorManager* pSensorManager = nullptr;
    ISensorCollection* pSensorCollection = nullptr;
    ISensor* pLightSensor = nullptr;
    double luxValue = -1.0; // Valor padrão para indicar falha ou ausência de sensor

    // 2. Cria uma instância do Gerenciador de Sensores
    hr = CoCreateInstance(CLSID_SensorManager, NULL, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&pSensorManager));
    if (SUCCEEDED(hr)) {
        // 3. Obtém a coleção de sensores de luz ambiente
        hr = pSensorManager->GetSensorsByType(SENSOR_TYPE_AMBIENT_LIGHT, &pSensorCollection);
    }

    if (SUCCEEDED(hr)) {
        ULONG count = 0;
        hr = pSensorCollection->GetCount(&count);
        if (SUCCEEDED(hr) && count > 0) {
            // 4. Pega o primeiro sensor de luz da coleção
            hr = pSensorCollection->GetAt(0, &pLightSensor);
        } else {
            // Se não houver sensores, não é um erro, apenas não há hardware.
            // A função retornará o valor padrão -1.0.
        }
    }

    if (SUCCEEDED(hr) && pLightSensor != nullptr) {
        ISensorDataReport* pDataReport = nullptr;

        // 5. Obtém o relatório de dados mais recente do sensor
        hr = pLightSensor->GetData(&pDataReport);
        if (SUCCEEDED(hr)) {
            PROPVARIANT varLux;
            PropVariantInit(&varLux);

            // 6. Extrai o valor de iluminância (LUX) do relatório de dados
            hr = pDataReport->GetSensorValue(PKEY_Light_Lux, &varLux);
            if (SUCCEEDED(hr) && varLux.vt == VT_R4) { // VT_R4 é um float
                luxValue = varLux.fltVal;
            }
            PropVariantClear(&varLux);
            pDataReport->Release();
        }
    }

    // 7. Libera todos os objetos COM para evitar vazamentos de memória
    if (pLightSensor) pLightSensor->Release();
    if (pSensorCollection) pSensorCollection->Release();
    if (pSensorManager) pSensorManager->Release();

    // Desinicializa o COM
    CoUninitialize();

    // Se luxValue permaneceu -1.0, significa que um sensor não foi encontrado ou falhou a leitura.
    if (luxValue < 0) {
        Napi::Error::New(env, "Sensor de luz ambiente não encontrado ou falha na leitura.").ThrowAsJavaScriptException();
        return env.Null();
    }

    return Napi::Number::New(env, luxValue);
}
