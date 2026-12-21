// ESP32-S3 device build (ng build --configuration esp32).
// The device has no VPN, HTTP settings, containers, MQTT, DDNS or shell
// (esp32/docs/01), so those menus are not offered. Routing and Services stay,
// filled from lwIP and FreeRTOS (esp32/docs/11).
export const environment = {
  production: true,
  apiUrl: '',
  device: 'esp32',
  hiddenMenus: ['vpn', 'http', 'mqtt', 'ddns', 'containers', 'shell'],
  hiddenTabs: ['env', 'transfer', 'rules'] as string[],
  // Every task has an enable switch (esp32/docs/11).
  gatedServices: {
    net_router: 'services.net.router.enable',
    wifi_client: 'services.wifi.client.enable',
    lwm2m_client: 'services.lwm2m.client.enable',
    cellular: 'services.cellular.enable',
    vehicle: 'services.vehicle.enable'
  } as Record<string, string>
};
