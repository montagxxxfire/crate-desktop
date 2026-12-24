'use strict';
// Preload for the GitHub token window only: three calls, nothing else.
const { contextBridge, ipcRenderer } = require('electron');
contextBridge.exposeInMainWorld('updater', {
  saveToken: (t) => ipcRenderer.invoke('updater:save-token', String(t)),
  removeToken: () => ipcRenderer.invoke('updater:remove-token'),
  openGitHub: () => ipcRenderer.invoke('updater:open-github')
});
