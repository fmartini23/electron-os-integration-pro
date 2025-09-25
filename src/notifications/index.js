const EventEmitter = require('events');

// Tenta carregar o addon nativo compilado.
let nativeNotificationsModule;
try {
  nativeNotificationsModule = require('../../build/Release/electron_os_integration.node');
} catch (error) {
  console.error('Falha ao carregar o módulo nativo de notificações.', error);
  // Em caso de falha, criamos um objeto com funções vazias.
  nativeNotificationsModule = {
    initializeNotifications: () => { throw new Error('Módulo nativo não carregado.'); },
    sendNotification: () => { throw new Error('Módulo nativo não carregado.'); },
  };
}

/**
 * Gerenciador de notificações que emite eventos quando o usuário interage com uma notificação.
 * @extends EventEmitter
 */
class NotificationManager extends EventEmitter {
  constructor() {
    super();
    this._isInitialized = false;
  }

  /**
   * Verifica se o módulo de notificações é suportado na plataforma atual.
   * @returns {boolean}
   */
  isSupported() {
    return typeof nativeNotificationsModule.initializeNotifications === 'function';
  }

  /**
   * Inicializa o sistema de notificações. Deve ser chamado uma vez no processo principal da aplicação.
   * @param {string} [appId] - (Apenas Windows) O AppUserModelID (AUMID) da sua aplicação. Essencial para que as notificações funcionem no Windows.
   * @returns {void}
   */
  initialize(appId = '') {
    if (!this.isSupported()) {
      console.warn('O módulo de notificações não é suportado nesta plataforma.');
      return;
    }
    if (this._isInitialized) {
      console.warn('O módulo de notificações já foi inicializado.');
      return;
    }

    // O callback que será passado para a camada nativa.
    // Ele recebe os dados da interação e emite um evento.
    const onInteraction = (data) => {
      /**
       * Evento emitido quando um usuário interage com uma notificação.
       * @event NotificationManager#action
       * @type {object}
       * @property {string} notificationId - O ID da notificação que sofreu a interação.
       * @property {string} actionId - O ID da ação (botão) que foi clicada.
       * @property {string} [responseText] - O texto digitado pelo usuário, se a ação foi um campo de texto.
       */
      this.emit('action', data);
    };

    try {
      nativeNotificationsModule.initializeNotifications(appId, onInteraction);
      this._isInitialized = true;
    } catch (err) {
      console.error('Erro ao inicializar o módulo de notificações:', err);
    }
  }

  /**
   * Envia uma notificação para o sistema operacional.
   * @param {object} options - As opções da notificação.
   * @param {string} options.id - Um ID único para esta notificação.
   * @param {string} options.title - O título da notificação.
   * @param {string} options.body - O corpo do texto da notificação.
   * @returns {void}
   */
  send(options) {
    if (!this._isInitialized) {
      throw new Error('O módulo de notificações deve ser inicializado antes de enviar uma notificação. Chame .initialize() primeiro.');
    }
    if (!options || !options.id || !options.title || !options.body) {
      throw new Error('As opções de notificação devem incluir id, title e body.');
    }

    try {
      nativeNotificationsModule.sendNotification(options);
    } catch (err) {
      console.error(`Erro ao enviar a notificação "${options.id}":`, err);
    }
  }
}

// Exporta uma instância única (singleton) do gerenciador.
module.exports = new NotificationManager();
