// The English text, and the list of keys every other language must have
// (apps/docs/tdd-ui-languages.md). A key names the place and the meaning.
export const en = {
  'lang.label': 'Language',
  'lang.size': 'Text size',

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

  // Shared
  'common.save': 'Save',
  'common.saving': 'Saving…',
  'common.saveFailed': 'Save failed',
  'common.loading': 'Loading…',
  'common.property': 'Property',
  'common.value': 'Value',
  'common.properties': '{n} properties',
  'common.unknown': 'unknown',
  'common.none': 'none',

  // Dashboard
  'dash.title': 'Connection Status',
  'dash.vpnClient': 'OpenVPN Client',
  'dash.uptime': 'Uptime {time}',
  'dash.domain': 'Domain {name}',
  'dash.lease': 'Lease {n} s',
  'dash.activeWan': 'Active WAN Interface',
  'dash.lwm2m': 'LwM2M Connection',
  'state.connected': 'Connected',
  'state.disconnected': 'Disconnected',
  'state.connecting': 'Connecting',
  'lwm2m.bootstrapping': 'Bootstrap: Connecting',
  'lwm2m.bootstrapped': 'Bootstrap: Connected',
  'lwm2m.dmConnecting': 'Device Management: Connecting',
  'lwm2m.dmConnected': 'Device Management: Connected',
  'lwm2m.registered': 'LwM2M Connected',
  'lwm2m.failed': 'Connection Failed',

  // Sub-menus
  'tab.reboot': 'Reboot',
  'tab.factory': 'Factory Reset',
  'tab.transfer': 'Transfer',
  'tab.server': 'Server',
  'tab.security': 'Security',
  'tab.routes': 'Routes',
  'tab.ports': 'Port Forward',
  'tab.dnat': 'DNAT Target',
  'tab.nat': 'NAT',
  'tab.rules': 'Firewall Rules',
  'tab.sensors': 'Sensors',
  'tab.gps': 'Location (GPS)',
  'tab.allServices': 'All Services',
  'tab.configuration': 'Configuration',
  'tab.status': 'Status',
  'tab.wifiConfig': 'WiFi Config',
  'tab.scan': 'Scan Results',
  'tab.priority': 'Priority',
  'tab.cellConfig': 'Cellular Config',
  'tab.cellStatus': 'Cellular Status',

  // VPN
  'vpn.statusTitle': 'VPN Connection Status',
  'vpn.state': 'State',
  'vpn.ip': 'Assigned IP',
  'vpn.gateway': 'Gateway',
  'vpn.netmask': 'Netmask',
  'vpn.exitCode': 'Exit Code',
  'vpn.gateReason': 'Gate Reason',
  'vpn.boundIface': 'Bound Interface',
  'vpn.configTitle': 'OpenVPN Client Configuration',
  'vpn.remoteHost': 'Remote Host',
  'vpn.port': 'Port',
  'vpn.protocol': 'Protocol',
  'vpn.cipher': 'Cipher',
  'vpn.deviceType': 'Device Type',
  'vpn.mgmtPort': 'Management Port',
  'vpn.certPath': 'Client Certificate Path',
  'vpn.keyPath': 'Private Key Path',
  'vpn.caPath': 'CA Certificate Path',
  'vpn.saved': 'VPN config saved',

  // Wi-Fi
  'wifi.title': 'WiFi Configuration',

  // Wi-Fi
  'wifi.iface': 'Interface',

  // Wi-Fi
  'wifi.wpaPath': 'wpa_supplicant Path',

  // Wi-Fi
  'wifi.ctrlDir': 'Control Directory',

  // Wi-Fi
  'wifi.dhcp': 'DHCP Client',

  // Wi-Fi
  'wifi.scanInterval': 'Scan Interval (s)',

  // Wi-Fi
  'wifi.maxResults': 'Max Scan Results',

  // Wi-Fi
  'wifi.savedNetworks': 'Saved Networks',

  // Wi-Fi
  'wifi.priority': 'Priority',

  // Wi-Fi
  'wifi.keyMgmt': 'Key Mgmt',

  // Wi-Fi
  'common.actions': 'Actions',

  // Wi-Fi
  'wifi.notShown': 'not shown',

  // Wi-Fi
  'wifi.lastResort': 'last resort',

  // Wi-Fi
  'wifi.builtin': 'built into firmware',

  // Wi-Fi
  'wifi.connected': 'connected',

  // Wi-Fi
  'wifi.open': 'Open',

  // Wi-Fi
  'common.remove': 'Remove',

  // Wi-Fi
  'wifi.addNetwork': '+ Add Network',

  // Wi-Fi
  'wifi.savedCount': '{n} saved',

  // Wi-Fi
  'wifi.saved': 'WiFi config saved',

  // Wi-Fi scan
  'scan.scanning': 'Scanning…',
  'scan.now': 'Scan Now',
  'scan.connectedTo': 'Connected to {ssid}',
  'scan.triggered': 'Scan triggered (request #{n})',
  'common.error': 'Error: {err}',
  'scan.hidden': '(hidden)',
  'scan.found': '{n} networks found',

  // Wi-Fi scan
  'scan.title': 'WiFi Scan Results',

  // Wi-Fi scan
  'scan.signal': 'Signal',

  // Wi-Fi scan
  'scan.flags': 'Flags',

  // Wi-Fi scan
  'scan.empty': 'No scan results yet — click "Scan Now" to trigger a scan.',

  // Wi-Fi scan
  'scan.failed': 'Scan request failed',

  // Interface priority
  'prio.title': 'Interface Priority',

  // Interface priority
  'prio.desc': 'Comma-separated priority list — highest-priority OPER-UP interface becomes the active WAN path.',

  // Interface priority
  'prio.list': 'Priority List',

  // Interface priority
  'prio.eth': 'Ethernet Interface',

  // Interface priority
  'prio.wifi': 'WiFi Interface',

  // Interface priority
  'prio.cell': 'Cellular Interface',

  // Interface priority
  'common.pollInterval': 'Poll Interval (s)',

  // Interface priority
  'prio.active': 'Active Interface',

  // Interface priority
  'prio.saved': 'Interface priority saved',

  // Cellular settings
  'cellcfg.title': 'Cellular Configuration',

  // Cellular settings
  'cellcfg.hint1': 'The cellular-client service reads these at startup (restart it to apply). Find the AT port with',

  // Cellular settings
  'cellcfg.hint2': '; leave GPS TTY empty only on Quectel modems (Sierra WP uses the NMEA port).',

  // Cellular settings
  'cellcfg.apnHelp': 'Operator/SIM APN for the data context.',

  // Cellular settings
  'cellcfg.atTty': 'Modem AT TTY',

  // Cellular settings
  'cellcfg.atHelp': 'The AT control port.',

  // Cellular settings
  'cellcfg.gpsTty': 'GPS NMEA TTY',

  // Cellular settings
  'cellcfg.gpsHelp': 'Empty = GPS over AT (Quectel only).',

  // Cellular settings
  'cellcfg.pollHelp': 'Status poll cadence.',

  // Cellular settings
  'cellcfg.rat': 'Radio Access Tech',

  // Cellular settings
  'cellcfg.unchanged': 'Leave unchanged',

  // Cellular settings
  'cellcfg.auto': 'Automatic',

  // Cellular settings
  'cellcfg.gsm': 'GSM (2G) only',

  // Cellular settings
  'cellcfg.umts': 'UMTS (3G) only',

  // Cellular settings
  'cellcfg.lte': 'LTE only',

  // Cellular settings
  'cellcfg.ratHelp': 'Applied via AT!SELRAT (Sierra). Pick GSM if only 2G is in range.',

  // Cellular settings
  'cellcfg.enableGps': 'Enable GPS',

  // Cellular settings
  'cellcfg.receiveSms': 'Receive SMS',

  // Cellular settings
  'cellcfg.cid': 'Data Context (cid)',

  // Cellular settings
  'cellcfg.cidHelp': 'Which PDP context we provision — see Data Contexts on the status page.',

  // Cellular settings
  'smsctl.title': 'SMS Device Control',

  // Cellular settings
  'smsctl.gate1': 'SMS control needs a modem that is enumerated',

  // Cellular settings
  'smsctl.and': 'and',

  // Cellular settings
  'smsctl.gate2': 'registered on the network — the device receives its commands as SMS. Current modem state:',

  // Cellular settings
  'smsctl.gate3': '. These fields unlock once it reaches',

  // Cellular settings
  'smsctl.hint1': 'Lets an operator control this device by texting it — the last channel left when the device has no IP path. Commands are authenticated with a device login:',

  // Cellular settings
  'smsctl.then': ', then',

  // Cellular settings
  'smsctl.plain': 'The password crosses the carrier in plaintext',

  // Cellular settings
  'smsctl.hint2': '— prefer a dedicated Admin account, and set an allowlist so unknown senders are ignored without a reply.',

  // Cellular settings
  'smsctl.label': 'SMS Control',

  // Cellular settings
  'smsctl.accept': 'Accept IOT commands',

  // Cellular settings
  'smsctl.numbers': 'Allowed Numbers',

  // Cellular settings
  'smsctl.numbersHelp': 'Comma-separated. Empty = any sender may attempt login.',

  // Cellular settings
  'smsctl.ttl': 'Session TTL (s)',

  // Cellular settings
  'smsctl.ttlHelp': 'How long a login stays valid.',

  // Cellular settings
  'smsctl.lockout': 'Lockout After',

  // Cellular settings
  'smsctl.lockoutHelp': 'Failed logins per number before lockout.',

  // Cellular settings
  'cellcfg.saved': 'Saved — SMS control applies immediately; cell.* needs a cellular-client restart (or use Restart Module)',

  // Cellular settings
  'cell.absent': 'absent',

  // Cellular status
  'cell.restarting': 'Restarting…',
  'cell.restart': 'Restart Module',
  'cell.clearing': 'Clearing…',
  'common.clear': 'Clear',
  'cell.sending': 'Sending…',
  'cell.send': 'Send',
  'cell.sendStatus': 'Status: {status}',
  'cell.undefined': '(undefined)',

  // Cellular status
  'cell.profilesHint2': 'marks the context this device configures',
  'cell.profilesHint3': 'and reads its IP and DNS back from.',

  // Cellular status
  'cell.title': 'Cellular Modem',

  // Cellular status
  'cell.noData': 'No cellular telemetry yet — the cellular-client service publishes this once a WP modem is attached and enabled.',

  // Cellular status
  'cell.offline': 'Modem not detected — it may be powered off or unplugged. The values below are the last known readings.',

  // Cellular status
  'cell.profiles': 'Data Contexts (PDP Profiles)',

  // Cellular status
  'cell.profilesHint1': 'Every context the modem holds. A module ships more than the one we provision — the eSIM parks its own profile here too — so',

  // Cellular status
  'cell.ours': 'Ours',

  // Cellular status
  'cell.pdpType': 'PDP Type',

  // Cellular status
  'cell.noContexts': 'No data contexts read yet.',

  // Cellular status
  'cell.oursTag': 'ours',

  // Cellular status
  'cell.received': 'Received SMS',

  // Cellular status
  'common.time': 'Time',

  // Cellular status
  'cell.sender': 'Sender',

  // Cellular status
  'cell.message': 'Message',

  // Cellular status
  'cell.noSms': 'No SMS received yet.',

  // Cellular status
  'cell.sendTitle': 'Send SMS',

  // Cellular status
  'cell.moHint': 'Mobile-originated via the modem (AT+CMGS). Delivery depends on the SIM\'s SMS plan.',

  // Cellular status
  'cell.restartRequested': 'Module restart requested — watch the State badge',

  // Cellular status
  'cell.restartFailed': 'Restart request failed',

  // Cellular status
  'cell.queued': 'SMS queued — see status below',

  // Cellular status
  'cell.sendFailed': 'Send failed',

  // Cellular status
  'cell.cleared': 'SMS history cleared',

  // Cellular status
  'cell.clearFailed': 'Clear failed',

  // Cellular status
  'cell.operator': 'Operator',

  // Cellular status
  'cell.tech': 'Technology',

  // Cellular status
  'cell.reg': 'Registration',

  // Cellular status
  'cell.regCs': 'Reg (CS / SMS)',

  // Cellular status
  'cell.regPs': 'Reg (PS / Data)',

  // Cellular status
  'cell.regLte': 'Reg (LTE)',

  // Cellular status
  'cell.capability': 'Capability',

  // Cellular status
  'cell.ip': 'IP Address',

  // Cellular status
  'cell.model': 'Model',

  // Cellular status
  'cell.fw': 'Firmware',

  // Cellular status
  'cell.reject': 'Reject Reason',

  // Cellular status
  'cell.smsCount': 'SMS Received',

  // Cellular status
  'cell.smsStorage': 'SIM SMS Storage',

  // LAN
  'lan.nameNote': 'Opens this page by name, without knowing the device\'s address:',
  'lan.hostHelp': 'a-z, 0-9 and -, up to 63; empty: {name}',
  'lan.lockoutOpen': 'To carry on, join the access point and open',
  'lan.maximum': 'maximum',
  'lan.up': 'up',
  'lan.off': 'off',
  'lan.moving': 'Moving to {url}; sign in again there',
  'lan.apNote': 'The network the device hosts. Clients get addresses from its /24 and share the uplink. An address that is not private or that overlaps the uplink is refused. Turning it off disconnects its clients.',
  'lan.offNote': 'Saving with Enabled unticked turns router mode off: this network disappears. On a build with no Wi-Fi built in, the setup network iot-<mac> at 192.168.4.1 takes its place, with your password, or the generated one if you have set none. The name, password and address here are kept for when you enable it again.',
  'lan.radioNote': 'One radio serves this network and the uplink: less power also weakens the link to your router. While the device is joined to a network, the access point uses that network\'s channel.',
  'lan.lockout1': 'With Web UI access set to Access point only, this page will answer the access point\'s clients and nobody else. If you are connected through your router, it stops responding as soon as you save.',
  'lan.lockoutKeep': 'To keep using it from your network, cancel and choose Both (access point and WAN).',
  'lan.lockoutWan': 'With Web UI access set to WAN only, this page will stop answering the access point\'s clients while the device has an uplink. If you are connected to the access point, it stops responding as soon as you save.',
  'lan.lockoutWanKeep': 'To keep using it from the access point, cancel and choose Both (access point and WAN).',
  'lan.lockoutWanTitle': 'Close this page to the access point?',
  'lan.reset1': 'The name goes back to iot-<mac> and your password is removed, so the device\'s generated password applies again. It is shown only on the USB serial console when the device starts. The setup network uses it too.',
  'lan.reset2': 'Everyone on the access point, including you if you are on it, is disconnected. Router mode and the address do not change.',

  // LAN
  'lan.title': 'LAN',

  // LAN
  'lan.deviceName': 'Device Name',

  // LAN
  'lan.hostName': 'Host name',

  // LAN
  'lan.saveName': 'Save name',

  // LAN
  'lan.ap': 'Access Point',

  // LAN
  'lan.enabled': 'Enabled',

  // LAN
  'lan.ssid': 'Name (SSID)',

  // LAN
  'lan.password': 'Password',

  // LAN
  'lan.unchanged': 'unchanged',

  // LAN
  'lan.pskHelp': '8–63 characters; empty: unchanged. Also protects the setup network iot-<mac>',

  // LAN
  'lan.emptyMac': 'Empty: iot-<mac>',

  // LAN
  'lan.address': 'Address',

  // LAN
  'lan.addressHelp': 'Device address; clients use the rest of its /24',

  // LAN
  'lan.webAccess': 'Web UI access',

  // LAN
  'lan.apOnly': 'Access point only',
  'lan.wanOnly': 'WAN only',

  // LAN
  'lan.bothSides': 'Both (access point and WAN)',

  // LAN
  'lan.webAccessHelp': 'Who reaches this page while the access point is enabled. WAN only still answers the access point while there is no uplink.',

  // LAN
  'lan.resetDefaults': 'Reset to defaults',

  // LAN
  'lan.radio': 'Radio',

  // LAN
  'lan.country': 'Country',

  // LAN
  'lan.countryHelp': 'Sets the legal channels and power limit',

  // LAN
  'lan.txPower': 'Transmit power',

  // LAN
  'lan.channel': 'Channel',

  // LAN
  'lan.channelHelp': 'Clients rejoin after a change',

  // LAN
  'lan.saveRadio': 'Save radio',

  // LAN
  'lan.lockoutTitle': 'Close this page to your network?',

  // LAN
  'common.cancel': 'Cancel',

  // LAN
  'lan.saveAnyway': 'Save anyway',

  // LAN
  'lan.resetTitle': 'Reset the access point?',

  // LAN
  'common.reset': 'Reset',

  // LAN
  'lan.networks': 'Networks',

  // LAN
  'lan.securityCol': 'Security',

  // LAN
  'lan.clients': 'Clients',

  // LAN
  'lan.oneNetwork': '1 network',

  // LAN
  'lan.connected': 'Connected Clients',

  // LAN
  'lan.noClients': 'No client has joined the access point.',

  // LAN
  'lan.nameSaved': 'Device name saved',

  // LAN
  'lan.resetFailed': 'Reset failed',

  // LAN
  'lan.resetDone': 'Access point reset to defaults',

  // LAN
  'lan.noAnswer': 'No answer. If you were on this network it may have changed; join it again.',

  // LAN
  'lan.radioSaved': 'Radio settings saved',

  // LAN
  'lan.saved': 'LAN config saved',

  // LAN
  'lan.countryNotSet': 'Not set (world safe)',

  // Counts
  'count.client.one': '{n} client',
  'count.client.many': '{n} clients',
  'count.context.one': '{n} context',
  'count.context.many': '{n} contexts',
  'count.message.one': '{n} message',
  'count.message.many': '{n} messages',

  // Counts
  'count.rule.one': '{n} rule',
  'count.rule.many': '{n} rules',

  // Firewall
  'fw.addButton': 'Add Rule',
  'fw.router': 'router {state}',
  'common.optional': 'optional',

  // Firewall
  'fw.badJson': 'Malformed rules JSON — the daemon kept the previous ruleset.',

  // Firewall
  'fw.addTitle': 'Add Firewall Rule',

  // Firewall
  'fw.action': 'Action',

  // Firewall
  'fw.dport': 'Dest Port',

  // Firewall
  'fw.sport': 'Src Port',

  // Firewall
  'fw.toIp': 'Forward To IP',

  // Firewall
  'fw.toPort': 'Forward To Port',

  // Firewall
  'fw.to': 'Forward To',

  // Firewall
  'common.delete': 'Delete',

  // Firewall
  'fw.required': 'Action and protocol are required',

  // Firewall
  'fw.needIp': 'forward action needs a target IP',

  // Firewall
  'fw.added': 'Rule added',

  // Firewall
  'fw.deleted': 'Rule deleted',

  // Counts
  'count.flow.one': '{n} flow',
  'count.flow.many': '{n} flows',

  // NAT
  'nat.note': 'Connections of the clients on the device\'s access point, shared through the uplink address. TCP flows are kept for 30 minutes without traffic, others for 30 seconds.',

  // NAT
  'nat.client': 'Client',

  // NAT
  'nat.destination': 'Destination',

  // NAT
  'nat.packets': 'Packets',

  // NAT
  'nat.bytes': 'Bytes',

  // NAT
  'nat.idle': 'Idle (s)',

  // NAT
  'nat.empty': 'No client connections. The router must be enabled (Services) and a client joined to its access point.',

  // Port forward
  'pf.saveDnat': 'Save DNAT',
  'pf.savePorts': 'Save Ports',
  'pf.targetIp': 'Target IP',
  'pf.portsHelp': 'Comma-separated, DNAT\'d to {ip}:{port}',
  'pf.targetIpShort': 'target IP',

  // Port forward
  'pf.targetPort': 'Target Port',

  // Port forward
  'pf.ports': 'Forwarded Ports',

  // Port forward
  'pf.portList': 'Port List',

  // Port forward
  'pf.rulesApplied': 'Rules Applied',

  // Port forward
  'pf.lastApply': 'Last Apply',

  // Port forward
  'pf.dnatSaved': 'DNAT saved',

  // Port forward
  'pf.dnatFailed': 'DNAT save failed',

  // Port forward
  'pf.portsSaved': 'Ports saved',

  // Port forward
  'pf.portsFailed': 'Port save failed',

  // Counts
  'count.route.one': '{n} route',
  'count.route.many': '{n} routes',

  // Counts
  'count.iface.one': '{n} interface',
  'count.iface.many': '{n} interfaces',

  // Routes
  'rt.defaultGw': 'Default Gateway',

  // Routes
  'rt.scope': 'Scope',

  // Routes
  'rt.source': 'Source',

  // Routes
  'rt.metric': 'Metric',

  // Routes
  'rt.noRoutes': 'No routes published yet — the net-router service refreshes these every few seconds.',

  // Routes
  'rt.name': 'Name',

  // Routes
  'rt.noIfaces': 'No interfaces published yet.',

  // GPS
  'gps.noFix': 'No GPS fix yet — needs the WP module\'s GNSS enabled (cell.gps.enable) and sky visibility. Fix:',

  // GPS
  'gps.fix': 'Fix',

  // GPS
  'gps.position': 'Position',

  // GPS
  'gps.altitude': 'Altitude',

  // GPS
  'gps.speed': 'Speed',

  // GPS
  'gps.course': 'Course',

  // GPS
  'gps.sats': 'Satellites',

  // Sensors
  'sensors.count': '{n} sensors',

  // Sensors
  'sensors.none': 'No sensor telemetry yet — the iot-sensord service publishes this once the mangOH Yellow board is attached and the service is enabled.',

  // Sensors
  'sensors.sensor': 'Sensor',

  // Sensors
  'sensors.temp': 'Temperature',

  // Sensors
  'sensors.humidity': 'Humidity',

  // Sensors
  'sensors.pressure': 'Pressure',

  // Sensors
  'sensors.lux': 'Illuminance',

  // Sensors
  'sensors.accel': 'Accelerometer',

  // Sensors
  'sensors.gyro': 'Gyroscope',

  // Vehicle
  'vehicle.count': '{n} signals',

  // Vehicle
  'vehicle.title': 'Vehicle (OBD-II)',

  // Vehicle
  'vehicle.busLink': 'Bus link:',

  // Vehicle
  'vehicle.none': 'No vehicle telemetry yet — the iot-vehicled service publishes this once a CAN/OBD-II adapter is attached (can0 up) and the service is enabled.',

  // Vehicle
  'vehicle.noEcu': 'Bus up, no ECU response',

  // Vehicle
  'vehicle.down': 'Down',

  // Vehicle
  'vehicle.rpm': 'Engine RPM',

  // Vehicle
  'vehicle.coolant': 'Coolant Temp',

  // Vehicle
  'vehicle.throttle': 'Throttle',

  // Vehicle
  'vehicle.load': 'Engine Load',

  // Vehicle
  'vehicle.fuel': 'Fuel Level',

  // Vehicle
  'vehicle.iat': 'Intake Air Temp',

  // MQTT
  'mqtt.hint1': 'Publish vehicle telemetry to your own MQTT broker. Topic:',
  'mqtt.hint2': 'The client stays parked until a broker host is set.',

  // MQTT
  'svc.mqtt': 'MQTT Mirror',

  // MQTT
  'mqtt.brokerHost': 'Broker Host',

  // MQTT
  'mqtt.user': 'Username',

  // MQTT
  'mqtt.suffix': 'Topic Suffix',

  // MQTT
  'mqtt.mirror': 'Mirror vehicle telemetry to the broker',

  // MQTT
  'mqtt.saved': 'MQTT settings saved',

  // Dynamic DNS
  'svc.ddns': 'Dynamic DNS',

  // Dynamic DNS
  'ddns.hint': 'Keep a public hostname pointed at this device\'s changing public IP. The daemon detects the IP via an HTTPS echo and updates the record through your provider. Stays parked until enabled with a hostname + credentials.',

  // Dynamic DNS
  'ddns.publicIp': 'Public IP',

  // Dynamic DNS
  'ddns.lastUpdate': 'Last update',

  // Dynamic DNS
  'ddns.lastError': 'Last error',

  // Dynamic DNS
  'ddns.provider': 'Provider',

  // Dynamic DNS
  'ddns.generic': 'dyndns2 (generic: No-IP / Dynu / deSEC …)',

  // Dynamic DNS
  'ddns.hostname': 'Hostname',

  // Dynamic DNS
  'ddns.interval': 'Interval (s)',

  // Dynamic DNS
  'ddns.ipSource': 'IP source',

  // Dynamic DNS
  'ddns.echo': 'echo (HTTPS IP lookup)',

  // Dynamic DNS
  'ddns.auto': 'provider auto-detect',

  // Dynamic DNS
  'ddns.server': 'Update server',

  // Dynamic DNS
  'ddns.token': 'Token',

  // Dynamic DNS
  'ddns.domains': 'Domains (label)',

  // Dynamic DNS
  'ddns.zone': 'Zone ID',

  // Dynamic DNS
  'ddns.apiToken': 'API token',

  // Dynamic DNS
  'ddns.hostedZone': 'Hosted Zone ID',

  // Dynamic DNS
  'ddns.accessKey': 'Access Key ID',

  // Dynamic DNS
  'ddns.secretKey': 'Secret Access Key',

  // Dynamic DNS
  'ddns.enable': 'Enable Dynamic DNS',

  // Dynamic DNS
  'ddns.saved': 'DDNS settings saved',

  // Services
  'svc.ds': 'Data Store',
  'svc.net_router': 'Network Router',
  'svc.openvpn_client': 'OpenVPN Client',
  'svc.lwm2m_client': 'LwM2M Client',
  'svc.lwm2m_server': 'LwM2M Server',
  'svc.wifi_client': 'Wi-Fi Client',
  'svc.cellular': 'Cellular Modem',
  'svc.sensors': 'Sensors (I²C)',
  'svc.vehicle': 'Vehicle (OBD-II)',
  'svc.container': 'Containers',
  'svc.smsctl': 'SMS Control',
  'svc.httpd': 'Web Server',

  // Services
  'svc.hint1': 'Rows are discovered live — any daemon publishing',
  'svc.hint2': 'appears here. Restart: gated daemons flip their enable key (disable → 2 s → enable); the rest get a systemd restart. ds-server cannot self-restart. “—” under Enabled means the daemon has no enable gate.',
  'svc.restarted': 'Restarted',

  // Services
  'svc.restart': 'Restart',
  'svc.noGate': 'This daemon has no enable gate — use Restart',
  'svc.cpuHint': 'Percent of one CPU core; can exceed 100% across multiple cores',
  'svc.coresHint': 'Cores available to the container',

  // Shared
  'common.requestFailed': 'Request failed',

  // Services
  'svc.title': 'Service Management',

  // Services
  'svc.service': 'Service',

  // Services
  'svc.memory': 'Memory',

  // Services
  'svc.threads': 'Threads',

  // Services
  'svc.uptime': 'Uptime',

  // Users
  'users.adminEsp': 'Enter <code>admin</code> to change the built-in admin\'s password.',

  // Users
  'users.adminLinux': 'The built-in <code>admin</code> can\'t be created or deleted here.',

  // Counts
  'count.user.one': '{n} user',
  'count.user.many': '{n} users',

  // Users
  'users.hint': 'Existing ID updates that user\'s password & access.',
  'users.add': 'Add / Update',
  'common.noDevice': 'The device did not answer.',

  // Users
  'users.saved': 'User {id} saved',

  // Users
  'users.deleted': 'User {id} deleted',

  // Users
  'users.access': 'Access',

  // Users
  'common.retry': 'Retry',

  // Users
  'users.builtin': 'built-in',

  // Users
  'users.noAccess': 'You need Admin access to manage users.',

  // Users
  'users.required': 'ID and password required',

  // Users
  'users.saveFailed': 'Failed to save user',

  // Users
  'users.deleteFailed': 'Delete failed',

  // Logs
  'log.setTo': 'Set to {level}',

  // Logs
  'log.level': 'Log Level',

  // Logs
  'log.entries': '{n} entries',

  // Logs
  'log.keySet': '{key} set to {level}',

  // Logs
  'log.inherited': 'inherited',

  // Logs
  'log.all': 'All Daemons',

  // Logs
  'log.globalHelp': 'Global default — used when per-daemon is unset',

  // Logs
  'log.counter': 'Counter',

  // Logs
  'log.noCounters': 'No counters yet.',

  // Logs
  'log.output': 'Output',

  // Logs
  'log.export': 'Export',

  // Logs
  'log.auto': 'auto',

  // Logs
  'log.empty': 'No log output yet...',

  // Logs
  'log.setFailed': 'Failed to set log level',

  // Advanced
  'adv.rebootHint': 'Restart the device now. Services are briefly unavailable while it comes back up; configuration and credentials are preserved.',

  // Advanced
  'adv.factoryWarn': '⚠ This <b>wipes ALL persisted configuration, credentials, and network settings</b>, returning the device to first-boot (Lua schema) defaults, then reboots. The device will likely drop off the network and need re-setup from the console. <b>This cannot be undone.</b>',

  // Advanced
  'adv.transferWarn': '⚠ This <b>re-homes the device to a new owner</b>: it wipes the current customer\'s credentials and VPN trust and forgets the cloud binding, then parks for re-commissioning. <b>Network settings (WiFi / cellular) are kept</b> so the new owner can re-commission from this UI — this is not a factory reset. The device leaves your fleet.',

  // Advanced
  'adv.needAdmin': 'Admin access is required for these actions.',

  // Advanced
  'adv.typePre': 'Type',
  'adv.typePost': 'to confirm:',
  'adv.understand': 'I understand the device will reboot immediately.',
  'adv.rebootButton': 'Reboot Device',
  'adv.transferButton': 'Transfer Device',
  'adv.failed': 'failed',

  // Advanced
  'adv.rebooting': 'Reboot requested — the device is restarting…',

  // Advanced
  'adv.rebootSent': 'Request sent; the device may already be rebooting.',

  // Advanced
  'adv.resetting': 'Factory reset requested — wiping to defaults and rebooting…',

  // Advanced
  'adv.resetSent': 'Request sent; the device may already be resetting.',

  // Advanced
  'adv.transferring': 'Transfer requested — wiping owner credentials; the device will park for re-commissioning.',

  // Advanced
  'adv.transferFailed': 'Error: transfer request failed.',

  // Firmware
  'fw2.choose': 'Choose an <code>iot-esp32s3-&lt;version&gt;.tar</code> package. The new firmware starts after a restart. If it serves no page within 10 minutes, the device goes back to this one, so keep this page open.',

  // Firmware
  'fw2.updateBy': 'Update by {source}: {stage}',
  'fw2.received': '{done} of {total} KB received by the core',
  'fw2.written': '{n} KB written to flash',
  'fw2.rolledBackAt': 'rolled back (installed {when})',

  // Firmware
  'fw2.update': 'Update',

  // Firmware
  'fw2.needHttps': 'Uploading needs HTTPS.',

  // Firmware
  'fw2.adminOnly': 'Only an admin can update.',

  // Firmware
  'fw2.install': 'Install',

  // Firmware
  'fw2.version': 'Version',

  // Firmware
  'fw2.board': 'Board',

  // Firmware
  'fw2.runningSlot': 'Running slot',

  // Firmware
  'fw2.otherSlot': 'Other slot',

  // Firmware
  'fw2.empty': 'empty',

  // Firmware
  'fw2.pending': 'not yet confirmed',

  // Firmware
  'fw2.confirmed': 'confirmed',

  // Firmware
  'fw2.rolledBack': 'rolled back',

  // Firmware
  'fw2.uploading': 'Uploading…',

  // Firmware
  'fw2.installed': 'Installed. Restarting the device…',

  // Firmware
  'fw2.notBack': 'The device has not come back. Open this page again within 10 minutes, or it goes back to the old firmware.',

  // System
  'sys.firmware': 'Firmware',
  'sys.web': 'Web UI',
  'sys.system': 'Settings and system',
  'sys.free': 'Not allocated',
  'sys.flash': 'flash',
  'sys.count': '{n} partitions',
  'sys.area': 'system area',
  'sys.notKnown': 'not known',
  'sys.running': 'running',
  'sys.previous': 'previous',
  'sys.firmwareIn': 'Firmware {version} ({state})',
  'sys.webRunning': 'Web UI (running)',
  'sys.webSpare': 'Web UI (spare)',

  // System
  'sys.partitions': 'Flash partitions',

  // System
  'sys.used': 'Utilised space',

  // System
  'sys.partition': 'Partition',

  // System
  'sys.contents': 'Contents',

  // System
  'sys.size': 'Size',

  // System
  'sys.usedCol': 'Used',

  // System
  'sys.usage': 'Usage',

  // System
  'sys.empty': 'Empty firmware slot',

  // System
  'sys.nvs': 'Wi-Fi and system data',

  // System
  'sys.phy': 'Radio calibration',

  // System
  'sys.otadata': 'Which firmware slot boots',

  // System
  'sys.config': 'Settings (shared by both slots)',

  // Terminal
  'shell.hint': 'Shell on this device — runs as the <code>iot-httpd</code> service user, <strong>not root</strong> (so <code>ping</code>, package installs, and writes under <code>/etc</code> lack privilege). Admin-only; session ends on idle or when you leave the page.',

  // Terminal
  'shell.closed': 'closed',
  'shell.connecting': 'connecting…',

  // Terminal
  'shell.new': 'New session',

  // HTTP
  'http.info': 'The device web UI / REST API is served by <code>iot-httpd</code> from the <code>http.*</code> schema. TLS paths + Auth hot-reload within ~2s; <code>http.workers</code> needs a restart. <strong>Listen IP / Port / Scheme are read-only</strong> — the device container publishes a fixed port (and the cloud reaches this UI through its VPN proxy on it); editing them would rebind the server into a publish mismatch and lock the device UI out.',

  // HTTP
  'http.shellWarn': 'A remote <strong>shell</strong> on this device — runs as the <code>iot-httpd</code> service user (<strong>not root</strong>), but still a remote shell and the largest attack surface here. Admin-only, idle-reaped. Leave OFF unless you need it. Each open terminal holds one HTTP worker, so set Worker Threads ≥ 2 (and restart) before enabling.',

  // HTTP
  'http.tlsHint': '(required for https)',
  'http.ca': 'CA Bundle (PEM)',
  'http.caHint': '(optional — enables mTLS)',
  'http.shell': 'Remote Shell',
  'http.shellPage': '(device-ui Terminal page)',

  // HTTP
  'http.authState': 'Auth {state}',

  // HTTP
  'http.shellState': 'Remote shell {state}',

  // HTTP
  'http.on': 'enabled',
  'http.off': 'disabled',

  // HTTP
  'http.title': 'HTTP Server Configuration',

  // HTTP
  'http.listen': 'Listen',

  // HTTP
  'http.portHelp': 'Fixed by the container on a device deploy.',

  // HTTP
  'http.scheme': 'Scheme',

  // HTTP
  'http.workers': 'Worker Threads',

  // HTTP
  'http.workersHelp': '0 = inline. Requires restart to change.',

  // HTTP
  'http.cert': 'Certificate (PEM)',

  // HTTP
  'http.key': 'Private Key (PEM)',

  // HTTP
  'http.auth': 'Enable Authentication',

  // HTTP
  'http.authHelp': 'When disabled, all /api/v1/* routes are public',

  // HTTP
  'http.enableShell': 'Enable Remote Shell (Terminal)',

  // HTTP
  'http.toggleFailed': 'Toggle failed',

  // HTTP
  'http.saved': 'HTTP config saved',

  // LwM2M
  'm2m.pushed': 'These values are pushed by the bootstrap server during commissioning and are read-only. Configure the bootstrap server + PSK on the <strong>Security</strong> tab.',
  'm2m.securityTitle': 'LwM2M Security (Bootstrap)',
  'm2m.serverTitle': 'LwM2M Server (Device Management)',
  'm2m.generating': 'Generating…',
  'm2m.generate': 'Generate BS PSK',
  'm2m.saveCustom': 'Save custom BS PSK',

  // LwM2M
  'm2m.pskText': 'Generate the 32-byte pre-shared key for the bootstrap handshake, then copy the <strong>Serial Number</strong> and the generated key into the cloud-ui provisioning page. The key is stored write-only and shown here only once.',

  // LwM2M
  'm2m.pskDev': 'Enable commissioning mode (<code>iot.dev.mode</code>) to generate and store the BS PSK.',

  // LwM2M
  'm2m.overrideHelp': 'Off → identity is derived as sha256(endpoint) (default). On → use the vendor-supplied identity + key below. Does not change DM config.',

  // LwM2M
  'm2m.overrideNote': 'Saving tears down the current bootstrap DTLS session and the client re-establishes a new one with these credentials automatically.',

  // LwM2M
  'm2m.useCustom': 'Use custom Bootstrap PSK (third-party vendor)',

  // LwM2M
  'm2m.dmUri': 'DM Server URI',

  // LwM2M
  'm2m.binding': 'Binding Mode',

  // LwM2M
  'm2m.lifetime': 'Lifetime (s)',

  // LwM2M
  'm2m.serial': 'Serial Number',

  // LwM2M
  'm2m.serialPh': 'enter device serial number',

  // LwM2M
  'm2m.serialSet': 'Already set — read-only. Used as endpoint + BS PSK identity.',

  // LwM2M
  'm2m.serialPrinted': 'Printed on the device. Used as endpoint + BS PSK identity.',

  // LwM2M
  'm2m.serialNeedDev': 'Enable commissioning mode (iot.dev.mode) to set the serial',

  // LwM2M
  'm2m.bsUri': 'Bootstrap Server URI',

  // LwM2M
  'm2m.bsFrom': 'Where the device bootstraps from',

  // LwM2M
  'm2m.bsNeedDev': 'Enable commissioning mode to set the bootstrap URI',

  // LwM2M
  'm2m.pskTitle': 'Bootstrap PSK (commissioning)',

  // LwM2M
  'm2m.generated': 'Generated BS PSK (copy now)',

  // LwM2M
  'm2m.identity': 'BS PSK Identity',

  // LwM2M
  'm2m.identityPh': 'vendor bootstrap identity',

  // LwM2M
  'm2m.identityHelp': 'Used verbatim as the DTLS PSK identity',

  // LwM2M
  'm2m.keyHex': 'BS PSK Key (hex)',

  // LwM2M
  'm2m.keyPh': 'hex, e.g. 64 chars — leave blank to keep current',

  // LwM2M
  'm2m.keyHelp': 'Write-only. Blank on save keeps the stored key.',

  // LwM2M
  'm2m.commSaved': 'Commissioning saved',

  // LwM2M
  'm2m.pskDone': 'BS PSK generated — copy serial + key into cloud-ui provisioning',

  // LwM2M
  'm2m.pskFailed': 'PSK store failed',

  // LwM2M
  'm2m.needIdentity': 'Enter the bootstrap PSK identity',

  // LwM2M
  'm2m.notHex': 'PSK key must be hex (0-9, a-f)',

  // LwM2M
  'm2m.oddHex': 'PSK key hex length must be even',

  // LwM2M
  'm2m.customOn': 'Custom bootstrap PSK saved — client restarting to re-establish DTLS',

  // LwM2M
  'm2m.customOff': 'Custom bootstrap PSK disabled — client restarting (derived identity)',

  // Software
  'sw.switchHint': 'Switching marks the selected bank for the next boot and reboots the device. If the new bank fails to come up cleanly after {bootAttempts} attempts, the bootloader automatically rolls back to the current bank.',

  // Software
  'sw.switchWarn': 'The device reboots immediately. If the selected bank does not come up cleanly it rolls back to the current bank automatically — but the device will be briefly offline either way.',

  // Software
  'sw.opkgHint': 'Runs <code>opkg install</code> on the device and restarts the affected daemons. The URL may carry <code>?sha256=</code> &amp; <code>?version=</code>.',

  // Software
  'sw.drop': 'Drag &amp; drop a <code>.ipk</code> / <code>.tar.gz</code> / <code>.raucb</code>, or click to browse',

  // Software
  'sw.chunks': 'Uploaded to the device in chunks and installed there: <code>.ipk</code>/<code>.tar.gz</code> via <code>opkg</code>, <code>.raucb</code> via <code>rauc</code> (A/B image — requires the RAUC-enabled image).',

  // Software
  'sw.installing': 'Uploaded — installing {name}…',

  // Software
  'sw.rebootInto': 'Reboot into bank',
  'sw.versionLower': 'version {version}',
  'sw.runningBank': 'Running Bank',
  'sw.abImage': '(A/B image)',
  'sw.banks': 'A/B Banks',
  'sw.dualBank': '(dual-bank image)',
  'sw.unconfirmed': 'unconfirmed',
  'sw.standby': 'standby',
  'sw.switch': 'Switch & reboot',
  'sw.uploadingFile': 'Uploading {name} — {pct}%…',
  'sw.applying': 'Applying…',
  'sw.apply': 'Apply',
  'sw.idle': 'idle',
  'sw.downloading': 'downloading',
  'sw.downloaded': 'downloaded',
  'sw.updating': 'updating',
  'sw.success': 'success',
  'sw.integrity': 'integrity error',
  'sw.uri': 'uri error',
  'sw.install': 'install error',
  'sw.skipped': 'skipped',
  'sw.errorN': 'error {n}',

  // Software
  'sw.title': 'Software Update',

  // Software
  'sw.installedVersion': 'Installed Version',

  // Software
  'sw.package': 'Package',

  // Software
  'sw.download': 'Download',

  // Software
  'sw.downloadingDots': 'downloading…',

  // Software
  'sw.result': 'Result',

  // Software
  'sw.bank': 'Bank',

  // Software
  'sw.status': 'Status',

  // Software
  'sw.current': 'current',

  // Software
  'sw.switchTitle': 'Switch bank & reboot?',

  // Software
  'sw.rebooting': 'Rebooting…',

  // Software
  'sw.applyTitle': 'Apply a package (.ipk URL)',

  // Software
  'sw.packageUrl': 'Package URL',

  // Software
  'sw.orDrop': 'Or drop a package',

  // Software
  'sw.noAccess': 'You need Admin access to update software.',

  // Software
  'sw.switchRequested': 'Bank switch requested — the device is rebooting…',

  // Software
  'sw.switchFailed': 'Bank switch failed',

  // Software
  'sw.urlRequired': 'Package URL required',

  // Software
  'sw.started': 'Update started',

  // Software
  'sw.updateFailed': 'Update failed',

  // Software
  'sw.pick': 'Pick a .ipk, .tar, .tar.gz, .tgz or .raucb file',

  // Software
  'sw.uploadFailed': 'Upload failed',

  // Containers
  'ct.hint': 'Pulls from an OCI/Docker registry for this device\'s architecture (linux/arm64) into a new container named above, then <strong>Run</strong> it from its row. <strong>Host</strong> networking shares the device IP; <strong>Bridge</strong> gives each container its own IP (<code>10.88.0.2</code>, <code>.3</code>, …) with masqueraded egress. Credentials are write-only — sent once, never read back.',

  // Counts
  'count.container.one': '{n} container',
  'count.container.many': '{n} containers',

  // Containers
  'ct.pullingPct': 'pulling {pct}%',
  'ct.pulling': 'Pulling…',
  'ct.pull': 'Pull',
  'ct.limit': 'limit {n}',
  'ct.noLimit': 'no limit',
  'ct.override': '(override)',
  'ct.regUser': 'Registry user',
  'ct.regPass': 'Registry password',
  'ct.orBlank': 'or blank',
  'ct.noOutput': '(no console output captured)',

  // Containers
  'ct.fetching': 'Fetching logs for {name}…',

  // Containers
  'ct.refreshing': 'Refreshing logs…',

  // Containers
  'ct.pullingAs': 'Pulling {image} as {name}…',

  // Containers
  'ct.starting': 'Starting {name}…',

  // Containers
  'ct.stopFirst': 'Stopping {name} — Remove again once stopped',

  // Containers
  'ct.stopping': 'Stopping {name}…',

  // Containers
  'ct.removing': 'Removing {name}…',

  // Containers
  'ct.actionFailed': '{action} failed',

  // Containers
  'ct.image': 'Image',

  // Containers
  'ct.net': 'Net',

  // Containers
  'ct.mem': 'Mem',

  // Containers
  'ct.run': 'Run',

  // Containers
  'ct.stop': 'Stop',

  // Containers
  'ct.empty': 'No containers yet — pull an image below to create one.',

  // Containers
  'ct.add': 'Add a container',

  // Containers
  'ct.imageRef': 'Image reference',

  // Containers
  'ct.network': 'Network',

  // Containers
  'ct.host': 'Host (shared device IP)',

  // Containers
  'ct.bridge': 'Bridge (own IP)',

  // Containers
  'ct.memLimit': 'Memory limit',

  // Containers
  'ct.close': 'Close',

  // Containers
  'ct.noAccess': 'You need Admin access to manage containers.',

  // Containers
  'ct.nameRequired': 'Container name required',

  // Containers
  'ct.refRequired': 'Image reference required',

  // Containers
  'ct.pullFailed': 'Pull failed',

  // Routes
  'rt.routerState': 'Router State',

  // Routes
  'rt.table': 'Routing Table',

  // Routes
  'rt.ifaces': 'Interfaces',

  // Logs
  'log.diag': 'Diagnostics',

  // Containers
  'ct.entrypoint': 'Entrypoint',

  // Port forward
  'pf.client': '(LwM2M client)',
};

export type TextKey = keyof typeof en;
/** A language must have exactly these keys, or the build fails. */
export type Dictionary = Record<TextKey, string>;
