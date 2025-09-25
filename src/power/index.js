// Tenta carregar o addon nativo compilado.
// O nome 'electron_os_integration' foi definido como 'target_name' no arquivo binding.gyp.
let nativePowerModule;
try {
  nativePowerModule = require('../../build/Release/electron_os_integration.node');
} catch (error) {
  console.error('Falha ao carregar o módulo nativo de energia.', error);
  // Em caso de falha, criamos um objeto com funções vazias para evitar que a aplicação quebre.
  nativePowerModule = {
    getBatteryState: () => Promise.reject(new Error('Módulo nativo não carregado.')),
    preventSystemSleep: () => {
      console.warn('Módulo nativo não carregado, não é possível prevenir a suspensão do sistema.');
      return null;
    },
    allowSystemSleep: () => {
      console.warn('Módulo nativo não carregado, não há bloqueio de suspensão para liberar.');
    },
  };
}

/**
 * @typedef {object} BatteryState
 * @property {number} percentage - A porcentagem da bateria (0-100).
 * @property {boolean} isCharging - True se o dispositivo estiver conectado à energia e carregando.
 * @property {string} [error] - Uma mensagem de erro se nenhuma bateria for encontrada (ex: em um desktop).
 */

/**
 * Obtém o estado atual da bateria do sistema.
 * @returns {Promise<BatteryState>} Uma promessa que resolve com o estado da bateria.
 */
function getBatteryState() {
  return new Promise((resolve, reject) => {
    try {
      const state = nativePowerModule.getBatteryState();
      resolve(state);
    } catch (err) {
      reject(err);
    }
  });
}

/**
 * Previne que o sistema operacional entre em modo de suspensão por inatividade.
 * Útil para operações de longa duração, como downloads, uploads ou renderizações.
 * @param {string} reason - Uma breve descrição do motivo do bloqueio (usado pelo macOS no Monitor de Atividade).
 * @returns {number | null} Um ID de bloqueio (em algumas plataformas) ou null. Guarde este ID se precisar liberar bloqueios específicos no futuro.
 */
function preventSystemSleep(reason = 'Operação de longa duração em andamento') {
  if (typeof reason !== 'string') {
    throw new TypeError('O motivo para prevenir a suspensão deve ser uma string.');
  }
  try {
    return nativePowerModule.preventSystemSleep(reason);
  } catch (err) {
    console.error('Falha ao tentar prevenir a suspensão do sistema:', err);
    return null;
  }
}

/**
 * Libera um bloqueio de suspensão previamente criado, permitindo que o sistema
 * volte a dormir normalmente por inatividade.
 * @param {number | null} blockerId - O ID retornado por preventSystemSleep (atualmente usado internamente).
 */
function allowSystemSleep(blockerId = null) {
  try {
    nativePowerModule.allowSystemSleep(blockerId);
  } catch (err) {
    console.error('Falha ao tentar permitir a suspensão do sistema:', err);
  }
}

module.exports = {
  getBatteryState,
  preventSystemSleep,
  allowSystemSleep,
};
