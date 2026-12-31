export const environment = {
  production: true,
  apiUrl: '',   // SPA is served by iot-httpd itself on the same origin
  device: 'linux',
  hiddenMenus: ['lan', 'system'] as string[],  // ESP32 only: access point, flash
  hiddenTabs: ['nat'] as string[],  // ESP32 only: Linux has no flow feed
  gatedServices: {} as Record<string, string>
};
