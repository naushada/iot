export const environment = {
  production: false,
  apiUrl: '',   // proxied through Angular dev server
  device: 'linux',
  hiddenMenus: [] as string[],
  hiddenTabs: [] as string[],
  gatedServices: {} as Record<string, string>
};
