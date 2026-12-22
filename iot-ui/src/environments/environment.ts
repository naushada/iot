export const environment = {
  production: false,
  apiUrl: '',   // proxied through Angular dev server
  device: 'linux',
  hiddenMenus: ['lan'] as string[],  // ESP32 only: its own access point
  hiddenTabs: ['nat'] as string[],  // ESP32 only: Linux has no flow feed
  gatedServices: {} as Record<string, string>
};
