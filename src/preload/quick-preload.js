'use strict';
// Preload for the Quick Search window only.
const { contextBridge, ipcRenderer } = require('electron');
contextBridge.exposeInMainWorld('quick', {
  search: q => ipcRenderer.invoke('quick:search', q), play: id => ipcRenderer.invoke('quick:play', id), stop: () => ipcRenderer.invoke('quick:stop'),
  file: id => ipcRenderer.invoke('quick:file', id), drag: f => ipcRenderer.invoke('quick:drag', f), record: () => ipcRenderer.invoke('quick:record'),
  hide: () => ipcRenderer.send('quick:hide'), show: id => ipcRenderer.send('quick:show', id), onOpen: f => ipcRenderer.on('quick:open', () => f())
});
