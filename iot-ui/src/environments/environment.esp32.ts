// ESP32-S3 device build (ng build --configuration esp32).
// The device has no VPN, HTTP settings, containers, MQTT, DDNS or shell
// (esp32/docs/01), so those menus are not offered. Routing and Services stay,
// filled from lwIP and FreeRTOS (esp32/docs/11).
export const environment = {
  production: true,
  apiUrl: '',
  device: 'esp32',
  hiddenMenus: ['vpn', 'http', 'mqtt', 'ddns', 'containers', 'shell'],
  hiddenTabs: ['env', 'transfer'] as string[],
  // Only the router has an enable gate so far (esp32/docs/11, M3d): a checkbox
  // for any other task would write a key nobody reads. Add each back as its
  // gate is built.
  gatedServices: {
    net_router: 'services.net.router.enable'
  } as Record<string, string>
};
