#include <napi.h>
#include <windows.h>
#include <highlevelmonitorconfigurationapi.h> // Para controle de brilho
#include <physicalmonitorenumerationapi.h>   // Para enumerar monitores físicos
#include <dxgi1_6.h> // Para DXGI e detecção de HDR

// É necessário fazer o link com as bibliotecas correspondentes
#pragma comment(lib, "Dxgi.lib")
#pragma comment(lib, "Dxva2.lib") // Para as APIs de monitor

// --- Funções Auxiliares ---

// Função auxiliar para obter o handle do monitor principal
static HMONITOR GetPrimaryMonitorHandle() {
    const POINT ptZero = { 0, 0 };
    return MonitorFromPoint(ptZero, MONITOR_DEFAULTTOPRIMARY);
}

// --- Implementações das Funções da API ---

// Função para verificar se o modo HDR está ativo na tela principal
Napi::Value IsHDRActive(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    CoInitialize(NULL); // DXGI usa COM

    IDXGIFactory1* pFactory = nullptr;
    HRESULT hr = CreateDXGIFactory1(__uuidof(IDXGIFactory1), (void**)&pFactory);
    if (FAILED(hr)) {
        CoUninitialize();
        Napi::Error::New(env, "Falha ao criar a DXGI Factory.").ThrowAsJavaScriptException();
        return env.Null();
    }

    bool isHDR = false;
    IDXGIAdapter1* pAdapter = nullptr;
    for (UINT i = 0; pFactory->EnumAdapters1(i, &pAdapter) != DXGI_ERROR_NOT_FOUND; ++i) {
        IDXGIOutput* pOutput = nullptr;
        for (UINT j = 0; pAdapter->EnumOutputs(j, &pOutput) != DXGI_ERROR_NOT_FOUND; ++j) {
            DXGI_OUTPUT_DESC desc;
            pOutput->GetDesc(&desc);

            // Verifica se este é o monitor principal
            if (desc.Monitor == GetPrimaryMonitorHandle()) {
                IDXGIOutput6* pOutput6 = nullptr;
                if (SUCCEEDED(pOutput->QueryInterface(__uuidof(IDXGIOutput6), (void**)&pOutput6))) {
                    DXGI_OUTPUT_DESC1 desc1;
                    if (SUCCEEDED(pOutput6->GetDesc1(&desc1))) {
                        // Se o espaço de cor for BT.2020 e o tipo de cor for 10-bit, está em modo HDR
                        if (desc1.ColorSpace == DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020) {
                            isHDR = true;
                        }
                    }
                    pOutput6->Release();
                }
            }
            pOutput->Release();
            if (isHDR) break;
        }
        pAdapter->Release();
        if (isHDR) break;
    }

    pFactory->Release();
    CoUninitialize();

    return Napi::Boolean::New(env, isHDR);
}

// Função para obter o brilho da tela (0 a 100)
Napi::Value GetBrightness(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    HMONITOR hMonitor = GetPrimaryMonitorHandle();
    DWORD dwMonitorCount = 0;
    
    if (!GetNumberOfPhysicalMonitorsFromHMONITOR(hMonitor, &dwMonitorCount) || dwMonitorCount == 0) {
        Napi::Error::New(env, "Não foi possível encontrar monitores físicos para o handle principal.").ThrowAsJavaScriptException();
        return env.Null();
    }

    PHYSICAL_MONITOR* pPhysicalMonitors = new PHYSICAL_MONITOR[dwMonitorCount];
    if (!GetPhysicalMonitorsFromHMONITOR(hMonitor, dwMonitorCount, pPhysicalMonitors)) {
        delete[] pPhysicalMonitors;
        Napi::Error::New(env, "Falha ao obter os monitores físicos.").ThrowAsJavaScriptException();
        return env.Null();
    }

    HANDLE hPhysicalMonitor = pPhysicalMonitors[0].hPhysicalMonitor;
    DWORD pdwMinimumBrightness = 0, pdwCurrentBrightness = 0, pdwMaximumBrightness = 0;

    bool success = GetMonitorBrightness(hPhysicalMonitor, &pdwMinimumBrightness, &pdwCurrentBrightness, &pdwMaximumBrightness);
    
    DestroyPhysicalMonitors(dwMonitorCount, pPhysicalMonitors);
    delete[] pPhysicalMonitors;

    if (!success) {
        Napi::Error::New(env, "Falha ao obter o brilho do monitor (GetMonitorBrightness).").ThrowAsJavaScriptException();
        return env.Null();
    }

    return Napi::Number::New(env, pdwCurrentBrightness);
}

// Função para definir o brilho da tela (0 a 100)
Napi::Value SetBrightness(const Napi::CallbackInfo& info) {
    Napi::Env env = info.Env();
    if (info.Length() < 1 || !info[0].IsNumber()) {
        Napi::TypeError::New(env, "Um número (nível de brilho) é esperado.").ThrowAsJavaScriptException();
        return env.Null();
    }

    DWORD brightness = info[0].As<Napi::Number>().Uint32Value();
    if (brightness > 100) brightness = 100;

    HMONITOR hMonitor = GetPrimaryMonitorHandle();
    DWORD dwMonitorCount = 0;

    if (!GetNumberOfPhysicalMonitorsFromHMONITOR(hMonitor, &dwMonitorCount) || dwMonitorCount == 0) {
        Napi::Error::New(env, "Não foi possível encontrar monitores físicos.").ThrowAsJavaScriptException();
        return env.Null();
    }

    PHYSICAL_MONITOR* pPhysicalMonitors = new PHYSICAL_MONITOR[dwMonitorCount];
    if (!GetPhysicalMonitorsFromHMONITOR(hMonitor, dwMonitorCount, pPhysicalMonitors)) {
        delete[] pPhysicalMonitors;
        Napi::Error::New(env, "Falha ao obter os monitores físicos.").ThrowAsJavaScriptException();
        return env.Null();
    }

    HANDLE hPhysicalMonitor = pPhysicalMonitors[0].hPhysicalMonitor;
    bool success = SetMonitorBrightness(hPhysicalMonitor, brightness);

    DestroyPhysicalMonitors(dwMonitorCount, pPhysicalMonitors);
    delete[] pPhysicalMonitors;

    if (!success) {
        Napi::Error::New(env, "Falha ao definir o brilho do monitor (SetMonitorBrightness).").ThrowAsJavaScriptException();
        return env.Null();
    }

    return env.Undefined();
}
