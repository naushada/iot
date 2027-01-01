// The English text, and the list of keys every other language must have
// (apps/docs/tdd-ui-languages.md). A key names the place and the meaning.
export const en = {
  'lang.label': 'Language',

  'login.subtitle': 'LwM2M Device Management',
  'login.userId': 'User ID',
  'login.password': 'Password',
  'login.signIn': 'Sign in',
  'login.signingIn': 'Signing in…',
  'login.missing': 'ID and password are required',
  'login.failed': 'Login failed',
  'login.unreachable': 'Connection failed — is iot-httpd running?',

  'nav.dashboard': 'Dashboard',
  'nav.vpn': 'VPN',
  'nav.http': 'HTTP',
  'nav.wan': 'WAN',
  'nav.lan': 'LAN',
  'nav.sensors': 'Sensors',
  'nav.vehicle': 'Vehicle',
  'nav.mqtt': 'MQTT',
  'nav.ddns': 'DDNS',
  'nav.routing': 'Routing',
  'nav.lwm2m': 'LwM2M',
  'nav.services': 'Services',
  'nav.logs': 'Logs',
  'nav.users': 'Users',
  'nav.software': 'Software',
  'nav.system': 'System',
  'nav.containers': 'Containers',
  'nav.shell': 'Terminal',
  'nav.advanced': 'Advanced',
  'nav.drag': 'Drag to reorder',
  'nav.resetOrder': 'Reset order',
  'nav.resetOrderHint': 'Reset menu order to default',
  'nav.light': 'Light',
  'nav.dark': 'Dark',
  'nav.theme': 'Toggle theme',
  'nav.debug': 'Debug',
  'nav.debugOff': 'Debug Off',
  'nav.debugHint': 'Show the data-store key under each form field',
  'nav.signOut': 'Sign out',
  'nav.serialHint': 'Serial number',
  'nav.releaseHint': 'Running release',

  'top.live': 'LIVE',
  'top.services': '{n} services',
  'top.uptime': 'up {time}',
  'top.refresh': 'Refresh',
};

export type TextKey = keyof typeof en;
/** A language must have exactly these keys, or the build fails. */
export type Dictionary = Record<TextKey, string>;
