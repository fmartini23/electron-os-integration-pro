// Tenta carregar o addon nativo compilado.
let nativeDisplayModule;
try {
  nativeDisplayModule = require('../../build/Release/electron_os_integration.node');
} catch (error) {
  console.error('Falha ao carregar o módulo nativo de display.', error);
  // Em caso de falha, criamos um objeto com funções vazias.
  nativeDisplayModule = {
    isHDRActive: () => { throw new Error('Módulo nativo não carregado.'); },
    getBrightness: () => { throw new Error('Módulo nativo não carregado.'); },
    setBrightness: () => { throw new Error('Módulo nativo não carregado.'); },
  };
}

/**
 * Verifica se a funcionalidade de display é suportada nesta plataforma.
 * @returns {boolean} True se as funções de display estiverem disponíveis.
 */
function isDisplaySupported() {
  return typeof nativeDisplayModule.getBrightness === 'function';
}

/**
 * Verifica se o monitor principal está operando em modo HDR (High Dynamic Range).
 * @returns {Promise<boolean>} Uma promessa que resolve com `true` se o modo HDR estiver ativo.
 */
function isHDRActive() {
  return new Promise((resolve, reject) => {
    if (!isDisplaySupported() || typeof nativeDisplayModule.isHDRActive !== 'function') {
      return reject(new Error('A detecção de HDR não é suportada nesta plataforma.'));
    }
    try {
      const hdr = nativeDisplayModule.isHDRActive();
      resolve(hdr);
    } catch (err) {
      reject(err);
    }
  });
}

/**
 * Obtém o nível de brilho da tela principal.
 * @returns {Promise<number>} Uma promessa que resolve com o nível de brilho normalizado (um número entre 0.0 e 1.0).
 */
function getBrightness() {
  return new Promise((resolve, reject) => {
    if (!isDisplaySupported()) {
      return reject(new Error('O controle de brilho não é suportado nesta plataforma.'));
    }
    try {
      let brightness = nativeDisplayModule.getBrightness();
      // Normaliza o valor: Windows retorna 0-100, macOS retorna 0.0-1.0.
      if (process.platform === 'win32') {
        brightness = brightness / 100.0;
      }
      resolve(brightness);
    } catch (err) {
      reject(err);
    }
  });
}

/**
 * Define o nível de brilho da tela principal.
 * @param {number} level - O novo nível de brilho, um número normalizado entre 0.0 e 1.0.
 * @returns {Promise<void>} Uma promessa que resolve quando o brilho é definido.
 */
function setBrightness(level) {
  return new Promise((resolve, reject) => {
    if (!isDisplaySupported()) {
      return reject(new Error('O controle de brilho não é suportado nesta plataforma.'));
    }
    if (typeof level !== 'number' || level < 0.0 || level > 1.0) {
      return reject(new TypeError('O nível de brilho deve ser um número entre 0.0 e 1.0.'));
    }
    try {
      let brightnessValue = level;
      // Desnormaliza o valor para a API do Windows (0-100).
      if (process.platform === 'win32') {
        brightnessValue = Math.round(level * 100);
      }
      nativeDisplayModule.setBrightness(brightnessValue);
      resolve();
    } catch (err) {
      reject(err);
    }
  });
}

module.exports = {
  isDisplaySupported,
  isHDRActive,
  getBrightness,
  setBrightness,
};
