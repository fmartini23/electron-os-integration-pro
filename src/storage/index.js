// Tenta carregar o addon nativo compilado.
// O nome 'electron_os_integration' foi definido como 'target_name' no arquivo binding.gyp.
let nativeStorageModule;
try {
  nativeStorageModule = require('../../build/Release/electron_os_integration.node');
} catch (error) {
  console.error('Falha ao carregar o módulo nativo de armazenamento.', error);
  // Em caso de falha, criamos um objeto com funções vazias para evitar que a aplicação quebre.
  nativeStorageModule = {
    getCloudServices: () => Promise.reject(new Error('Módulo nativo não carregado.')),
    watchDirectory: () => {
      console.warn('Módulo nativo não carregado, não é possível monitorar diretórios.');
      return { stop: () => {} }; // Retorna um objeto de controle vazio
    },
  };
}

/**
 * @typedef {object} CloudService
 * @property {string} name - O nome do serviço de nuvem (ex: "iCloud Drive", "OneDrive").
 * @property {string} path - O caminho absoluto para a pasta de sincronização local do serviço.
 * @property {boolean} isAvailable - True se o serviço foi detectado no sistema.
 */

/**
 * Detecta os serviços de armazenamento em nuvem (iCloud, OneDrive, Google Drive, Dropbox)
 * instalados e configurados no sistema.
 * 
 * @returns {Promise<CloudService[]>} Uma promessa que resolve com um array de serviços de nuvem encontrados.
 */
function getCloudServices() {
  return new Promise((resolve, reject) => {
    if (typeof nativeStorageModule.getCloudServices !== 'function') {
      return reject(new Error('A detecção de serviços de nuvem não é suportada.'));
    }
    try {
      const services = nativeStorageModule.getCloudServices();
      resolve(services);
    } catch (err) {
      reject(err);
    }
  });
}

/**
 * @typedef {object} DirectoryWatcher
 * @property {function(): void} stop - Uma função que, quando chamada, para de monitorar o diretório e libera os recursos do sistema.
 */

/**
 * Monitora um diretório e seus subdiretórios para alterações de arquivos (adição, remoção, modificação).
 * 
 * @param {string} directoryPath - O caminho absoluto para o diretório a ser monitorado.
 * @param {function(string, string): void} callback - Uma função a ser chamada quando uma alteração é detectada.
 *   Recebe dois argumentos: `eventType` (uma string como "added", "removed", "modified") e `filePath` (o caminho do arquivo/pasta afetado).
 * @returns {DirectoryWatcher} Um objeto contendo um método `stop()` para encerrar o monitoramento.
 */
function watchDirectory(directoryPath, callback) {
  if (typeof directoryPath !== 'string' || !directoryPath) {
    throw new TypeError('O caminho do diretório deve ser uma string não vazia.');
  }
  if (typeof callback !== 'function') {
    throw new TypeError('O callback deve ser uma função.');
  }

  if (typeof nativeStorageModule.watchDirectory !== 'function') {
    console.error('A função watchDirectory não é suportada nesta plataforma ou o módulo nativo falhou.');
    return { stop: () => {} }; // Retorna um objeto de controle inócuo
  }

  try {
    // A função nativa retorna um objeto com um método `stop`.
    const watcherControl = nativeStorageModule.watchDirectory(directoryPath, callback);
    return watcherControl;
  } catch (err) {
    console.error(`Erro ao iniciar o monitoramento do diretório "${directoryPath}":`, err);
    // Em caso de erro na inicialização, retorna um objeto de controle que não faz nada.
    return { stop: () => {} };
  }
}

module.exports = {
  getCloudServices,
  watchDirectory,
};
