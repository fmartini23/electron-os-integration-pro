// Tenta carregar o addon nativo compilado.
let nativeAudioModule;
try {
  nativeAudioModule = require('../../build/Release/electron_os_integration.node');
} catch (error) {
  console.error('Falha ao carregar o módulo nativo de áudio.', error);
  // Em caso de falha, criamos um objeto com funções vazias para evitar que a aplicação quebre.
  nativeAudioModule = {
    getSystemVolume: () => { throw new Error('Módulo nativo não carregado.'); },
    setSystemVolume: () => { throw new Error('Módulo nativo não carregado.'); },
    isSystemMuted: () => { throw new Error('Módulo nativo não carregado.'); },
    getDefaultOutputDevice: () => { throw new Error('Módulo nativo não carregado.'); },
  };
}

/**
 * Verifica se a funcionalidade de áudio é suportada nesta plataforma.
 * @returns {boolean} True se as funções de áudio estiverem disponíveis.
 */
function isAudioSupported() {
  return typeof nativeAudioModule.getSystemVolume === 'function';
}

/**
 * Obtém o nível de volume mestre do sistema.
 * @returns {Promise<number>} Uma promessa que resolve com o nível de volume (um número entre 0.0 e 1.0).
 */
function getSystemVolume() {
  return new Promise((resolve, reject) => {
    if (!isAudioSupported()) {
      return reject(new Error('O controle de áudio do sistema não é suportado nesta plataforma.'));
    }
    try {
      const volume = nativeAudioModule.getSystemVolume();
      resolve(volume);
    } catch (err) {
      reject(err);
    }
  });
}

/**
 * Define o nível de volume mestre do sistema.
 * @param {number} level - O novo nível de volume, um número entre 0.0 e 1.0.
 * @returns {Promise<void>} Uma promessa que resolve quando o volume é definido.
 */
function setSystemVolume(level) {
  return new Promise((resolve, reject) => {
    if (!isAudioSupported()) {
      return reject(new Error('O controle de áudio do sistema não é suportado nesta plataforma.'));
    }
    if (typeof level !== 'number') {
      return reject(new TypeError('O nível de volume deve ser um número.'));
    }
    try {
      nativeAudioModule.setSystemVolume(level);
      resolve();
    } catch (err) {
      reject(err);
    }
  });
}

/**
 * Verifica se o áudio do sistema está mudo.
 * @returns {Promise<boolean>} Uma promessa que resolve com `true` se o sistema estiver mudo, caso contrário `false`.
 */
function isSystemMuted() {
  return new Promise((resolve, reject) => {
    if (!isAudioSupported()) {
      return reject(new Error('O controle de áudio do sistema não é suportado nesta plataforma.'));
    }
    try {
      const muted = nativeAudioModule.isSystemMuted();
      resolve(muted);
    } catch (err) {
      reject(err);
    }
  });
}

/**
 * Obtém o nome do dispositivo de saída de áudio padrão do sistema.
 * @returns {Promise<string>} Uma promessa que resolve com o nome do dispositivo (ex: "Speakers (Realtek)", "MacBook Pro Speakers").
 */
function getDefaultOutputDevice() {
  return new Promise((resolve, reject) => {
    if (!isAudioSupported()) {
      return reject(new Error('O controle de áudio do sistema não é suportado nesta plataforma.'));
    }
    try {
      const deviceName = nativeAudioModule.getDefaultOutputDevice();
      resolve(deviceName);
    } catch (err) {
      reject(err);
    }
  });
}

module.exports = {
  isAudioSupported,
  getSystemVolume,
  setSystemVolume,
  isSystemMuted,
  getDefaultOutputDevice,
};
