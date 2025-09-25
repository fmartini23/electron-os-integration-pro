const { app, BrowserWindow, ipcMain, dialog } = require('electron');
const path = require('path');

// Importa o nosso módulo!
// Em um projeto real, seria: require('electron-os-integration-pro')
// Aqui, usamos o caminho relativo para o código-fonte.
const osIntegration = require('../src/index.js');

// --- Configuração para o Módulo de Notificações (Windows) ---
// Este AUMID deve ser o mesmo usado no empacotamento da aplicação (ex: com electron-builder)
const APP_ID = 'FernandoMartini.ElectronOSIntegrationPro.Example';

let mainWindow;
let directoryWatcher = null; // Variável para guardar nosso watcher

function createWindow() {
  mainWindow = new BrowserWindow({
    width: 1200,
    height: 800,
    webPreferences: {
      // O preload.js é a ponte segura entre o renderer e o main
      preload: path.join(__dirname, 'preload.js'),
    },
  });

  mainWindow.loadFile('examples/index.html');
  // mainWindow.webContents.openDevTools(); // Descomente para abrir o DevTools
}

// --- Inicialização do App ---
app.whenReady().then(() => {
  // No Windows, é crucial definir o AUMID para que as notificações funcionem
  if (process.platform === 'win32') {
    app.setAppUserModelId(APP_ID);
  }

  createWindow();

  // Inicializa o módulo de notificações
  if (osIntegration.notifications.isSupported()) {
    osIntegration.notifications.initialize(APP_ID);
    console.log('Módulo de notificações inicializado.');

    // Ouve por eventos de ação das notificações
    osIntegration.notifications.on('action', (data) => {
      console.log('Ação de notificação recebida:', data);
      // Envia a informação para a interface para ser exibida
      mainWindow.webContents.send('fromMain', {
        channel: 'notification-event',
        data: data,
      });
    });
  }
});

app.on('window-all-closed', () => {
  if (process.platform !== 'darwin') {
    app.quit();
  }
});

app.on('activate', () => {
  if (BrowserWindow.getAllWindows().length === 0) {
    createWindow();
  }
});

// --- Pontes IPC: Ouvindo por solicitações da Interface (Renderer) ---

// Função genérica para lidar com chamadas simples que retornam uma promessa
async function handleApiCall(channel, apiFunction) {
  ipcMain.handle(channel, async () => {
    try {
      const result = await apiFunction();
      return { success: true, data: result };
    } catch (error) {
      console.error(`Erro no canal ${channel}:`, error);
      return { success: false, error: error.message };
    }
  });
}

// Mapeia os canais IPC para as funções do nosso módulo
handleApiCall('power:getBatteryState', osIntegration.power.getBatteryState);
handleApiCall('storage:getCloudServices', osIntegration.storage.getCloudServices);
handleApiCall('audio:getSystemVolume', osIntegration.audio.getSystemVolume);
handleApiCall('audio:isSystemMuted', osIntegration.audio.isSystemMuted);
handleApiCall('audio:getDefaultOutputDevice', osIntegration.audio.getDefaultOutputDevice);
handleApiCall('display:isHDRActive', osIntegration.display.isHDRActive);
handleApiCall('display:getBrightness', osIntegration.display.getBrightness);
handleApiCall('sensors:getAmbientLightSensorValue', osIntegration.sensors.getAmbientLightSensorValue);

// Lida com chamadas que recebem argumentos
ipcMain.handle('power:preventSystemSleep', () => osIntegration.power.preventSystemSleep('Exemplo em execução'));
ipcMain.handle('power:allowSystemSleep', () => osIntegration.power.allowSystemSleep());
ipcMain.handle('audio:setSystemVolume', (event, level) => osIntegration.audio.setSystemVolume(level));
ipcMain.handle('display:setBrightness', (event, level) => osIntegration.display.setBrightness(level));
ipcMain.handle('notifications:send', () => {
  osIntegration.notifications.send({
    id: `notif-${Date.now()}`,
    title: 'Notificação de Teste',
    body: 'Clique em um dos botões abaixo.',
  });
});

// Lida com o monitoramento de diretório, que é mais complexo
ipcMain.handle('storage:watchDirectory', () => {
  if (directoryWatcher) {
    console.log('Monitoramento já está ativo.');
    return;
  }
  const dirToWatch = app.getPath('home'); // Vamos monitorar a pasta home do usuário
  
  try {
    directoryWatcher = osIntegration.storage.watchDirectory(dirToWatch, (eventType, filePath) => {
      console.log(`[Watcher] Evento: ${eventType}, Arquivo: ${filePath}`);
      // Envia o evento para a interface para ser exibido
      mainWindow.webContents.send('fromMain', {
        channel: 'storage-event',
        data: `[${eventType}] ${filePath}`,
      });
    });
    return { success: true, data: `Monitorando o diretório: ${dirToWatch}` };
  } catch (error) {
    return { success: false, error: error.message };
  }
});

ipcMain.handle('storage:stopWatching', () => {
  if (directoryWatcher) {
    directoryWatcher.stop();
    directoryWatcher = null;
    console.log('Monitoramento parado.');
    return { success: true, data: 'Monitoramento parado.' };
  }
  return { success: false, error: 'Nenhum monitoramento ativo para parar.' };
});
