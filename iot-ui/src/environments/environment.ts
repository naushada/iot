export const environment = {
  production: false,
  apiUrl: '',   // proxied through Angular dev server
  device: 'linux',
  hiddenMenus: [] as string[],
  hiddenTabs: ['nat'] as string[],  // ESP32 only: Linux has no flow feed
  gatedServices: {} as Record<string, string>
};
