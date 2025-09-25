// examples/renderer.js

// Função auxiliar para exibir a saída em um dos <pre> cards
function displayOutput(module, message) {
    const outputElement = document.getElementById(`${module}-output`);
    if (typeof message === 'object') {
      outputElement.textContent = JSON.stringify(message, null, 2);
    } else {
      outputElement.textContent = message;
    }
    console.log(`[${module}]`, message);
  }
  
  // Função auxiliar para lidar com chamadas de API e exibir o resultado
  async function handleApiRequest(module, channel, ...args) {
    displayOutput(module, `Executando ${channel}...`);
    const result = await window.api.invoke(channel, ...args);
    if (result.success) {
      displayOutput(module, result.data);
    } else {
      displayOutput(module, `ERRO: ${result.error}`);
    }
  }
  
  // --- Módulo Power ---
  document.getElementById('get-battery').addEventListener('click', () => {
    handleApiRequest('power', 'power:getBatteryState');
  });
  document.getElementById('prevent-sleep').addEventListener('click', () => {
    handleApiRequest('power', 'power:preventSystemSleep');
    displayOutput('power', 'Bloqueio de suspensão ativado.');
  });
  document.getElementById('allow-sleep').addEventListener('click', () => {
    handleApiRequest('power', 'power:allowSystemSleep');
    displayOutput('power', 'Bloqueio de suspensão liberado.');
  });
  
  // --- Módulo Storage ---
  document.getElementById('get-cloud').addEventListener('click', () => {
    handleApiRequest('storage', 'storage:getCloudServices');
  });
  document.getElementById('watch-dir').addEventListener('click', () => {
    handleApiRequest('storage', 'storage:watchDirectory');
  });
  document.getElementById('stop-watch').addEventListener('click', () => {
    handleApiRequest('storage', 'storage:stopWatching');
  });
  
  // --- Módulo Audio ---
  document.getElementById('get-volume').addEventListener('click', () => {
    handleApiRequest('audio', 'audio:getSystemVolume');
  });
  document.getElementById('is-muted').addEventListener('click', () => {
    handleApiRequest('audio', 'audio:isSystemMuted');
  });
  document.getElementById('get-device').addEventListener('click', () => {
    handleApiRequest('audio', 'audio:getDefaultOutputDevice');
  });
  document.getElementById('volume-slider').addEventListener('input', (event) => {
    const level = parseFloat(event.target.value);
    window.api.invoke('audio:setSystemVolume', level);
    displayOutput('audio', `Definindo volume para: ${Math.round(level * 100)}%`);
  });
  
  // --- Módulo Display ---
  document.getElementById('is-hdr').addEventListener('click', () => {
    handleApiRequest('display', 'display:isHDRActive');
  });
  document.getElementById('get-brightness').addEventListener('click', () => {
    handleApiRequest('display', 'display:getBrightness');
  });
  document.getElementById('brightness-slider').addEventListener('input', (event) => {
    const level = parseFloat(event.target.value);
    window.api.invoke('display:setBrightness', level);
    displayOutput('display', `Definindo brilho para: ${Math.round(level * 100)}%`);
  });
  
  // --- Módulo Sensors ---
  document.getElementById('get-light').addEventListener('click', () => {
    handleApiRequest('sensors', 'sensors:getAmbientLightSensorValue');
  });
  
  // --- Módulo Notifications ---
  document.getElementById('send-notification').addEventListener('click', () => {
    window.api.invoke('notifications:send');
    displayOutput('notifications', 'Comando para enviar notificação enviado.');
  });
  
  
  // --- Ouvintes para eventos vindos do Main Process ---
  window.api.on('fromMain', (event) => {
    console.log('Evento recebido do Main Process:', event);
    
    // Evento de alteração de arquivo do módulo de armazenamento
    if (event.channel === 'storage-event') {
      const outputElement = document.getElementById('storage-output');
      // Adiciona o novo evento ao log, sem apagar o antigo
      outputElement.textContent = `${event.data}\n${outputElement.textContent}`;
    }
  
    // Evento de interação com notificação
    if (event.channel === 'notification-event') {
      displayOutput('notifications', event.data);
    }
  });
  
  // Mensagem inicial
  displayOutput('power', 'Pronto para testar.');
  displayOutput('storage', 'Pronto para testar.');
  displayOutput('audio', 'Pronto para testar.');
  displayOutput('display', 'Pronto para testar.');
  displayOutput('sensors', 'Pronto para testar.');
  displayOutput('notifications', 'Pronto para testar. Lembre-se de inicializar o módulo no main.js.');
  