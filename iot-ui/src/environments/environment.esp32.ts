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
  // No task has an enable gate yet (esp32/docs/11, M3d): a checkbox would
  // write a key nobody reads, so none is offered. Add the keys back as each
  // gate is built.
  gatedServices: {} as Record<string, string>
};
