// Tenta carregar o addon nativo compilado.
// O nome 'electron_os_integration' foi definido como 'target_name' no arquivo binding.gyp.
let nativeSensorsModule;
try {
  nativeSensorsModule = require('../../build/Release/electron_os_integration.node');
} catch (error) {
  console.error('Falha ao carregar o módulo nativo de sensores.', error);
  // Em caso de falha, criamos um objeto com funções vazias para evitar que a aplicação quebre.
  nativeSensorsModule = {
    getAmbientLightSensorValue: () => Promise.reject(new Error('Módulo nativo não carregado.')),
  };
}

/**
 * @typedef {object} AmbientLightValue
 * @property {number} value - O valor lido do sensor. No Windows, este valor é em LUX. No macOS, é um valor bruto que requer calibração.
 * @property {'lux' | 'raw'} unit - A unidade do valor retornado. 'lux' para Windows, 'raw' para macOS.
 */

/**
 * Obtém o valor do sensor de luz ambiente do sistema, se disponível.
 * 
 * @returns {Promise<AmbientLightValue>} Uma promessa que resolve com o valor do sensor e sua unidade.
 * A promessa será rejeitada se o sensor não for encontrado, se houver um erro de leitura,
 * ou se a funcionalidade não for suportada na plataforma atual (ex: Linux).
 */
function getAmbientLightSensorValue() {
  return new Promise((resolve, reject) => {
    // Verifica se a função existe no módulo nativo.
    // Isso é importante porque a função pode não ser compilada para todas as plataformas (ex: Linux).
    if (typeof nativeSensorsModule.getAmbientLightSensorValue !== 'function') {
      return reject(new Error('A leitura do sensor de luz ambiente não é suportada nesta plataforma.'));
    }

    try {
      const value = nativeSensorsModule.getAmbientLightSensorValue();
      
      // Determina a unidade com base na plataforma
      const unit = process.platform === 'win32' ? 'lux' : 'raw';

      resolve({ value, unit });
    } catch (err) {
      // A exceção lançada pelo C++ será capturada aqui e usada para rejeitar a promessa.
      reject(err);
    }
  });
}

module.exports = {
  getAmbientLightSensorValue,
};
