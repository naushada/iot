export const environment = {
  production: true,
  apiUrl: '',   // SPA is served by iot-httpd itself on the same origin
  device: 'linux',
  hiddenMenus: [] as string[],
  hiddenTabs: [] as string[],
  gatedServices: {} as Record<string, string>
};
