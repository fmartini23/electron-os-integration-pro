/**
 * @file Módulo principal para electron-os-integration-pro.
 * Este arquivo agrega e exporta todas as APIs de alto nível para integração com o SO.
 * @author Fernando Martini
 * @version 0.1.0
 */

// Importa todos os submódulos que foram criados.
const power = require('./power');
const storage = require('./storage');
const sensors = require('./sensors');
const audio = require('./audio');
const display = require('./display');
const notifications = require('./notifications');

/**
 * electron-os-integration-pro
 * 
 * Um módulo que oferece APIs de alto nível para integração profunda com
 * funcionalidades específicas do sistema operacional, além das APIs padrão do Electron.
 * 
 * @module electron-os-integration-pro
 * 
 * @example
 * const os = require('electron-os-integration-pro');
 * 
 * // Exemplo de uso do módulo de energia
 * os.power.getBatteryState().then(state => {
 *   console.log(`Bateria: ${state.percentage}%`);
 * });
 * 
 * // Exemplo de uso do módulo de áudio
 * os.audio.setSystemVolume(0.75).then(() => {
 *   console.log('Volume do sistema definido para 75%');
 * });
 */
module.exports = {
  /**
   * API para gerenciamento avançado de energia.
   * Inclui detecção de estado de bateria e prevenção de suspensão do sistema.
   * @type {import('./power')}
   */
  power,

  /**
   * API para manipulação robusta de arquivos e integração com serviços de nuvem.
   * Inclui monitoramento de diretórios e detecção de pastas de nuvem.
   * @type {import('./storage')}
   */
  storage,

  /**
   * API para acesso a sensores de hardware.
   * Atualmente suporta o sensor de luz ambiente.
   * @type {import('./sensors')}
   */
  sensors,

  /**
   * API para controle de áudio do sistema.
   * Inclui controle de volume mestre, estado de mudo e obtenção do dispositivo padrão.
   * @type {import('./audio')}
   */
  audio,

  /**
   * API para gerenciamento de telas (displays).
   * Inclui controle de brilho e detecção de modo HDR.
   * @type {import('./display')}
   */
  display,

  /**
   * API para notificações avançadas e interativas do sistema.
   * Permite notificações com botões e campos de resposta.
   * @type {import('./notifications')}
   */
  notifications,
};
