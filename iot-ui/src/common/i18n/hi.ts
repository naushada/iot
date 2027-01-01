// Hindi. Draft, not yet reviewed by a speaker: see languages.ts.
import { Dictionary } from './en';

export const dictionary: Dictionary = {
  'lang.label': 'भाषा',

  'login.subtitle': 'LwM2M डिवाइस प्रबंधन',
  'login.userId': 'यूज़र आईडी',
  'login.password': 'पासवर्ड',
  'login.signIn': 'साइन इन करें',
  'login.signingIn': 'साइन इन हो रहा है…',
  'login.missing': 'आईडी और पासवर्ड ज़रूरी हैं',
  'login.failed': 'लॉगिन नहीं हो सका',
  'login.unreachable': 'कनेक्शन नहीं हो सका — क्या iot-httpd चल रहा है?',

  'nav.dashboard': 'डैशबोर्ड',
  'nav.vpn': 'VPN',
  'nav.http': 'HTTP',
  'nav.wan': 'WAN',
  'nav.lan': 'LAN',
  'nav.sensors': 'सेंसर',
  'nav.vehicle': 'वाहन',
  'nav.mqtt': 'MQTT',
  'nav.ddns': 'DDNS',
  'nav.routing': 'राउटिंग',
  'nav.lwm2m': 'LwM2M',
  'nav.services': 'सेवाएँ',
  'nav.logs': 'लॉग',
  'nav.users': 'उपयोगकर्ता',
  'nav.software': 'सॉफ़्टवेयर',
  'nav.system': 'सिस्टम',
  'nav.containers': 'कंटेनर',
  'nav.shell': 'टर्मिनल',
  'nav.advanced': 'उन्नत',
  'nav.drag': 'क्रम बदलने के लिए खींचें',
  'nav.resetOrder': 'क्रम रीसेट करें',
  'nav.resetOrderHint': 'मेनू का क्रम पहले जैसा करें',
  'nav.light': 'लाइट',
  'nav.dark': 'डार्क',
  'nav.theme': 'थीम बदलें',
  'nav.debug': 'डीबग',
  'nav.debugOff': 'डीबग बंद करें',
  'nav.debugHint': 'हर फ़ील्ड के नीचे डेटा-स्टोर की (key) दिखाएँ',
  'nav.signOut': 'साइन आउट',
  'nav.serialHint': 'क्रम संख्या',
  'nav.releaseHint': 'चालू रिलीज़',

  'top.live': 'लाइव',
  'top.services': '{n} सेवाएँ',
  'top.uptime': '{time} से चालू',
  'top.refresh': 'रीफ़्रेश करें',

  // Shared
  'common.save': 'सहेजें',
  'common.saving': 'सहेजा जा रहा है…',
  'common.saveFailed': 'सहेजा नहीं जा सका',
  'common.loading': 'लोड हो रहा है…',
  'common.property': 'गुण',
  'common.value': 'मान',
  'common.properties': '{n} गुण',
  'common.unknown': 'अज्ञात',
  'common.none': 'कोई नहीं',

  // Dashboard
  'dash.title': 'कनेक्शन की स्थिति',
  'dash.vpnClient': 'OpenVPN क्लाइंट',
  'dash.uptime': 'चालू समय {time}',
  'dash.domain': 'डोमेन {name}',
  'dash.lease': 'लीज़ {n} s',
  'dash.activeWan': 'सक्रिय WAN इंटरफ़ेस',
  'dash.lwm2m': 'LwM2M कनेक्शन',
  'state.connected': 'जुड़ा हुआ',
  'state.disconnected': 'कनेक्शन नहीं है',
  'state.connecting': 'जुड़ रहा है',
  'lwm2m.bootstrapping': 'बूटस्ट्रैप: जुड़ रहा है',
  'lwm2m.bootstrapped': 'बूटस्ट्रैप: जुड़ा हुआ',
  'lwm2m.dmConnecting': 'डिवाइस प्रबंधन: जुड़ रहा है',
  'lwm2m.dmConnected': 'डिवाइस प्रबंधन: जुड़ा हुआ',
  'lwm2m.registered': 'LwM2M जुड़ा हुआ',
  'lwm2m.failed': 'कनेक्शन विफल',

  // Sub-menus
  'tab.reboot': 'रीबूट',
  'tab.factory': 'फ़ैक्टरी रीसेट',
  'tab.transfer': 'ट्रांसफ़र',
  'tab.server': 'सर्वर',
  'tab.security': 'सुरक्षा',
  'tab.routes': 'रूट',
  'tab.ports': 'पोर्ट फ़ॉरवर्ड',
  'tab.dnat': 'DNAT लक्ष्य',
  'tab.nat': 'NAT',
  'tab.rules': 'फ़ायरवॉल नियम',
  'tab.sensors': 'सेंसर',
  'tab.gps': 'स्थान (GPS)',
  'tab.allServices': 'सभी सेवाएँ',
  'tab.configuration': 'कॉन्फ़िगरेशन',
  'tab.status': 'स्थिति',
  'tab.wifiConfig': 'WiFi कॉन्फ़िगरेशन',
  'tab.scan': 'स्कैन के नतीजे',
  'tab.priority': 'प्राथमिकता',
  'tab.cellConfig': 'सेल्युलर कॉन्फ़िगरेशन',
  'tab.cellStatus': 'सेल्युलर स्थिति',

  // VPN
  'vpn.statusTitle': 'VPN कनेक्शन की स्थिति',
  'vpn.state': 'स्थिति',
  'vpn.ip': 'मिला हुआ IP',
  'vpn.gateway': 'गेटवे',
  'vpn.netmask': 'नेटमास्क',
  'vpn.exitCode': 'एग्ज़िट कोड',
  'vpn.gateReason': 'रुकने का कारण',
  'vpn.boundIface': 'जुड़ा इंटरफ़ेस',
  'vpn.configTitle': 'OpenVPN क्लाइंट कॉन्फ़िगरेशन',
  'vpn.remoteHost': 'रिमोट होस्ट',
  'vpn.port': 'पोर्ट',
  'vpn.protocol': 'प्रोटोकॉल',
  'vpn.cipher': 'साइफ़र',
  'vpn.deviceType': 'डिवाइस का प्रकार',
  'vpn.mgmtPort': 'प्रबंधन पोर्ट',
  'vpn.certPath': 'क्लाइंट सर्टिफ़िकेट का पाथ',
  'vpn.keyPath': 'निजी कुंजी का पाथ',
  'vpn.caPath': 'CA सर्टिफ़िकेट का पाथ',
  'vpn.saved': 'VPN कॉन्फ़िगरेशन सहेजा गया',

  // Wi-Fi
  'wifi.title': 'WiFi कॉन्फ़िगरेशन',

  // Wi-Fi
  'wifi.iface': 'इंटरफ़ेस',

  // Wi-Fi
  'wifi.wpaPath': 'wpa_supplicant का पाथ',

  // Wi-Fi
  'wifi.ctrlDir': 'कंट्रोल डायरेक्टरी',

  // Wi-Fi
  'wifi.dhcp': 'DHCP क्लाइंट',

  // Wi-Fi
  'wifi.scanInterval': 'स्कैन का अंतराल (s)',

  // Wi-Fi
  'wifi.maxResults': 'अधिकतम स्कैन नतीजे',

  // Wi-Fi
  'wifi.savedNetworks': 'सहेजे हुए नेटवर्क',

  // Wi-Fi
  'wifi.priority': 'प्राथमिकता',

  // Wi-Fi
  'wifi.keyMgmt': 'की प्रबंधन',

  // Wi-Fi
  'common.actions': 'कार्रवाई',

  // Wi-Fi
  'wifi.notShown': 'दिखाया नहीं जाता',

  // Wi-Fi
  'wifi.lastResort': 'अंतिम विकल्प',

  // Wi-Fi
  'wifi.builtin': 'फ़र्मवेयर में शामिल',

  // Wi-Fi
  'wifi.connected': 'जुड़ा हुआ',

  // Wi-Fi
  'wifi.open': 'खुला',

  // Wi-Fi
  'common.remove': 'हटाएँ',

  // Wi-Fi
  'wifi.addNetwork': '+ नेटवर्क जोड़ें',

  // Wi-Fi
  'wifi.savedCount': '{n} सहेजे गए',

  // Wi-Fi
  'wifi.saved': 'WiFi कॉन्फ़िगरेशन सहेजा गया',

  // Wi-Fi scan
  'scan.scanning': 'स्कैन हो रहा है…',
  'scan.now': 'अभी स्कैन करें',
  'scan.connectedTo': '{ssid} से जुड़ा है',
  'scan.triggered': 'स्कैन शुरू हुआ (अनुरोध #{n})',
  'common.error': 'त्रुटि: {err}',
  'scan.hidden': '(छिपा हुआ)',
  'scan.found': '{n} नेटवर्क मिले',

  // Wi-Fi scan
  'scan.title': 'WiFi स्कैन के नतीजे',

  // Wi-Fi scan
  'scan.signal': 'सिग्नल',

  // Wi-Fi scan
  'scan.flags': 'फ़्लैग',

  // Wi-Fi scan
  'scan.empty': 'अभी कोई नतीजा नहीं — स्कैन करने के लिए "अभी स्कैन करें" दबाएँ।',

  // Wi-Fi scan
  'scan.failed': 'स्कैन का अनुरोध विफल हुआ',

  // Interface priority
  'prio.title': 'इंटरफ़ेस प्राथमिकता',

  // Interface priority
  'prio.desc': 'अल्पविराम से अलग की हुई प्राथमिकता सूची — सबसे ऊँची प्राथमिकता वाला OPER-UP इंटरफ़ेस सक्रिय WAN रास्ता बनता है।',

  // Interface priority
  'prio.list': 'प्राथमिकता सूची',

  // Interface priority
  'prio.eth': 'Ethernet इंटरफ़ेस',

  // Interface priority
  'prio.wifi': 'WiFi इंटरफ़ेस',

  // Interface priority
  'prio.cell': 'सेल्युलर इंटरफ़ेस',

  // Interface priority
  'common.pollInterval': 'पोल अंतराल (s)',

  // Interface priority
  'prio.active': 'सक्रिय इंटरफ़ेस',

  // Interface priority
  'prio.saved': 'इंटरफ़ेस प्राथमिकता सहेजी गई',

  // Cellular settings
  'cellcfg.title': 'सेल्युलर कॉन्फ़िगरेशन',

  // Cellular settings
  'cellcfg.hint1': 'cellular-client सेवा इन्हें शुरू होते समय पढ़ती है (लागू करने के लिए उसे दोबारा शुरू करें)। AT पोर्ट इससे पहचानें:',

  // Cellular settings
  'cellcfg.hint2': '; GPS TTY केवल Quectel मॉडेम पर खाली छोड़ें (Sierra WP NMEA पोर्ट का उपयोग करता है)।',

  // Cellular settings
  'cellcfg.apnHelp': 'डेटा कॉन्टेक्स्ट के लिए ऑपरेटर/SIM का APN।',

  // Cellular settings
  'cellcfg.atTty': 'मॉडेम AT TTY',

  // Cellular settings
  'cellcfg.atHelp': 'AT कंट्रोल पोर्ट।',

  // Cellular settings
  'cellcfg.gpsTty': 'GPS NMEA TTY',

  // Cellular settings
  'cellcfg.gpsHelp': 'खाली = AT से GPS (केवल Quectel)।',

  // Cellular settings
  'cellcfg.pollHelp': 'स्थिति कितनी देर में पढ़ी जाए।',

  // Cellular settings
  'cellcfg.rat': 'रेडियो तकनीक',

  // Cellular settings
  'cellcfg.unchanged': 'जैसा है वैसा रहने दें',

  // Cellular settings
  'cellcfg.auto': 'स्वचालित',

  // Cellular settings
  'cellcfg.gsm': 'केवल GSM (2G)',

  // Cellular settings
  'cellcfg.umts': 'केवल UMTS (3G)',

  // Cellular settings
  'cellcfg.lte': 'केवल LTE',

  // Cellular settings
  'cellcfg.ratHelp': 'AT!SELRAT से लागू होता है (Sierra)। यदि केवल 2G मिलता हो तो GSM चुनें।',

  // Cellular settings
  'cellcfg.enableGps': 'GPS चालू करें',

  // Cellular settings
  'cellcfg.receiveSms': 'SMS प्राप्त करें',

  // Cellular settings
  'cellcfg.cid': 'डेटा कॉन्टेक्स्ट (cid)',

  // Cellular settings
  'cellcfg.cidHelp': 'कौन सा PDP कॉन्टेक्स्ट सेट किया जाए — स्थिति पेज पर डेटा कॉन्टेक्स्ट देखें।',

  // Cellular settings
  'smsctl.title': 'SMS से डिवाइस नियंत्रण',

  // Cellular settings
  'smsctl.gate1': 'SMS नियंत्रण के लिए ऐसा मॉडेम चाहिए जो पहचाना गया हो',

  // Cellular settings
  'smsctl.and': 'और',

  // Cellular settings
  'smsctl.gate2': 'नेटवर्क पर रजिस्टर हो — डिवाइस को आदेश SMS से मिलते हैं। मॉडेम की मौजूदा स्थिति:',

  // Cellular settings
  'smsctl.gate3': '। ये फ़ील्ड तब खुलते हैं जब स्थिति हो',

  // Cellular settings
  'smsctl.hint1': 'ऑपरेटर SMS भेजकर इस डिवाइस को नियंत्रित कर सकता है — जब डिवाइस के पास कोई IP रास्ता न हो तब यही आख़िरी साधन है। आदेश डिवाइस के लॉगिन से जाँचे जाते हैं:',

  // Cellular settings
  'smsctl.then': ', फिर',

  // Cellular settings
  'smsctl.plain': 'पासवर्ड कैरियर के नेटवर्क पर बिना एन्क्रिप्शन के जाता है',

  // Cellular settings
  'smsctl.hint2': '— इसके लिए अलग Admin खाता रखें, और अनुमत नंबरों की सूची बनाएँ ताकि अनजान भेजने वालों को बिना जवाब के अनदेखा किया जाए।',

  // Cellular settings
  'smsctl.label': 'SMS नियंत्रण',

  // Cellular settings
  'smsctl.accept': 'IOT आदेश स्वीकार करें',

  // Cellular settings
  'smsctl.numbers': 'अनुमत नंबर',

  // Cellular settings
  'smsctl.numbersHelp': 'अल्पविराम से अलग करें। खाली = कोई भी भेजने वाला लॉगिन का प्रयास कर सकता है।',

  // Cellular settings
  'smsctl.ttl': 'सत्र की अवधि (s)',

  // Cellular settings
  'smsctl.ttlHelp': 'लॉगिन कितनी देर तक मान्य रहे।',

  // Cellular settings
  'smsctl.lockout': 'इतनी बार के बाद रोकें',

  // Cellular settings
  'smsctl.lockoutHelp': 'रोकने से पहले प्रति नंबर विफल लॉगिन।',

  // Cellular settings
  'cellcfg.saved': 'सहेजा गया — SMS नियंत्रण तुरंत लागू होता है; cell.* के लिए cellular-client को दोबारा शुरू करना होगा (या मॉड्यूल रीस्टार्ट करें)',

  // Cellular settings
  'cell.absent': 'अनुपस्थित',

  // Cellular status
  'cell.restarting': 'दोबारा शुरू हो रहा है…',
  'cell.restart': 'मॉड्यूल रीस्टार्ट करें',
  'cell.clearing': 'मिटाया जा रहा है…',
  'common.clear': 'मिटाएँ',
  'cell.sending': 'भेजा जा रहा है…',
  'cell.send': 'भेजें',
  'cell.sendStatus': 'स्थिति: {status}',
  'cell.undefined': '(तय नहीं)',

  // Cellular status
  'cell.profilesHint2': 'उस कॉन्टेक्स्ट को दिखाता है जिसे यह डिवाइस सेट करता है',
  'cell.profilesHint3': 'और जिससे IP और DNS पढ़ता है।',

  // Cellular status
  'cell.title': 'सेल्युलर मॉडेम',

  // Cellular status
  'cell.noData': 'अभी कोई सेल्युलर जानकारी नहीं — WP मॉडेम लगने और चालू होने पर cellular-client सेवा इसे भेजती है।',

  // Cellular status
  'cell.offline': 'मॉडेम नहीं मिला — वह बंद या निकला हुआ हो सकता है। नीचे के मान आख़िरी बार पढ़े गए हैं।',

  // Cellular status
  'cell.profiles': 'डेटा कॉन्टेक्स्ट (PDP प्रोफ़ाइल)',

  // Cellular status
  'cell.profilesHint1': 'मॉडेम के सभी कॉन्टेक्स्ट। मॉड्यूल में हमारे बनाए कॉन्टेक्स्ट के अलावा भी होते हैं — eSIM भी अपनी प्रोफ़ाइल यहीं रखती है — इसलिए',

  // Cellular status
  'cell.ours': 'हमारा',

  // Cellular status
  'cell.pdpType': 'PDP प्रकार',

  // Cellular status
  'cell.noContexts': 'अभी कोई डेटा कॉन्टेक्स्ट नहीं पढ़ा गया।',

  // Cellular status
  'cell.oursTag': 'हमारा',

  // Cellular status
  'cell.received': 'प्राप्त SMS',

  // Cellular status
  'common.time': 'समय',

  // Cellular status
  'cell.sender': 'भेजने वाला',

  // Cellular status
  'cell.message': 'संदेश',

  // Cellular status
  'cell.noSms': 'अभी कोई SMS नहीं आया।',

  // Cellular status
  'cell.sendTitle': 'SMS भेजें',

  // Cellular status
  'cell.moHint': 'मॉडेम से भेजा जाता है (AT+CMGS)। पहुँचना SIM के SMS प्लान पर निर्भर है।',

  // Cellular status
  'cell.restartRequested': 'मॉड्यूल रीस्टार्ट का अनुरोध भेजा गया — स्थिति पर नज़र रखें',

  // Cellular status
  'cell.restartFailed': 'रीस्टार्ट का अनुरोध विफल हुआ',

  // Cellular status
  'cell.queued': 'SMS कतार में है — नीचे स्थिति देखें',

  // Cellular status
  'cell.sendFailed': 'भेजा नहीं जा सका',

  // Cellular status
  'cell.cleared': 'SMS इतिहास मिटा दिया गया',

  // Cellular status
  'cell.clearFailed': 'मिटाया नहीं जा सका',

  // Cellular status
  'cell.operator': 'ऑपरेटर',

  // Cellular status
  'cell.tech': 'तकनीक',

  // Cellular status
  'cell.reg': 'रजिस्ट्रेशन',

  // Cellular status
  'cell.regCs': 'रजिस्ट्रेशन (CS / SMS)',

  // Cellular status
  'cell.regPs': 'रजिस्ट्रेशन (PS / डेटा)',

  // Cellular status
  'cell.regLte': 'रजिस्ट्रेशन (LTE)',

  // Cellular status
  'cell.capability': 'क्षमता',

  // Cellular status
  'cell.ip': 'IP पता',

  // Cellular status
  'cell.model': 'मॉडल',

  // Cellular status
  'cell.fw': 'फ़र्मवेयर',

  // Cellular status
  'cell.reject': 'अस्वीकार का कारण',

  // Cellular status
  'cell.smsCount': 'प्राप्त SMS',

  // Cellular status
  'cell.smsStorage': 'SIM में SMS स्टोरेज',

  // LAN
  'lan.nameNote': 'डिवाइस का पता जाने बिना यह पेज नाम से खोलें:',
  'lan.hostHelp': 'a-z, 0-9 और -, अधिकतम 63; खाली: {name}',
  'lan.lockoutOpen': 'आगे काम करने के लिए एक्सेस पॉइंट से जुड़ें और खोलें',
  'lan.maximum': 'अधिकतम',
  'lan.up': 'चालू',
  'lan.off': 'बंद',
  'lan.moving': '{url} पर जा रहे हैं; वहाँ दोबारा साइन इन करें',
  'lan.apNote': 'डिवाइस का अपना नेटवर्क। क्लाइंट को इसके /24 से पते मिलते हैं और वे अपलिंक साझा करते हैं। जो पता निजी न हो या अपलिंक से टकराए, वह अस्वीकार होता है। इसे बंद करने से इसके क्लाइंट कट जाते हैं।',
  'lan.offNote': '"चालू" का निशान हटाकर सहेजने से राउटर मोड बंद हो जाता है: यह नेटवर्क गायब हो जाता है। जिस बिल्ड में कोई Wi-Fi पहले से नहीं है, उसमें 192.168.4.1 पर सेटअप नेटवर्क iot-<mac> इसकी जगह लेता है, आपके पासवर्ड के साथ, या आपने न रखा हो तो बनाए गए पासवर्ड के साथ। यहाँ का नाम, पासवर्ड और पता दोबारा चालू करने के लिए रखे जाते हैं।',
  'lan.radioNote': 'यह नेटवर्क और अपलिंक एक ही रेडियो से चलते हैं: कम पावर से राउटर से कनेक्शन भी कमज़ोर होता है। जब डिवाइस किसी नेटवर्क से जुड़ा हो, तो एक्सेस पॉइंट उसी नेटवर्क का चैनल इस्तेमाल करता है।',
  'lan.lockout1': 'वेब UI एक्सेस "केवल एक्सेस पॉइंट" होने पर यह पेज सिर्फ़ एक्सेस पॉइंट के क्लाइंट को जवाब देगा। यदि आप राउटर के ज़रिये जुड़े हैं, तो सहेजते ही यह जवाब देना बंद कर देगा।',
  'lan.lockoutKeep': 'अपने नेटवर्क से इस्तेमाल जारी रखने के लिए रद्द करें और "दोनों तरफ़" चुनें।',
  'lan.reset1': 'नाम फिर iot-<mac> हो जाएगा और आपका पासवर्ड हट जाएगा, इसलिए डिवाइस का बनाया हुआ पासवर्ड फिर लागू होगा। वह केवल डिवाइस शुरू होते समय USB सीरियल कंसोल पर दिखता है। सेटअप नेटवर्क भी वही इस्तेमाल करता है।',
  'lan.reset2': 'एक्सेस पॉइंट पर जुड़े सभी लोग, आप भी यदि उस पर हैं, कट जाएँगे। राउटर मोड और पता नहीं बदलते।',

  // LAN
  'lan.title': 'LAN',

  // LAN
  'lan.deviceName': 'डिवाइस का नाम',

  // LAN
  'lan.hostName': 'होस्ट का नाम',

  // LAN
  'lan.saveName': 'नाम सहेजें',

  // LAN
  'lan.ap': 'एक्सेस पॉइंट',

  // LAN
  'lan.enabled': 'चालू',

  // LAN
  'lan.ssid': 'नाम (SSID)',

  // LAN
  'lan.password': 'पासवर्ड',

  // LAN
  'lan.unchanged': 'पहले जैसा',

  // LAN
  'lan.pskHelp': '8–63 अक्षर; खाली: पहले जैसा। सेटअप नेटवर्क iot-<mac> भी इसी से सुरक्षित है',

  // LAN
  'lan.emptyMac': 'खाली: iot-<mac>',

  // LAN
  'lan.address': 'पता',

  // LAN
  'lan.addressHelp': 'डिवाइस का पता; बाकी /24 क्लाइंट इस्तेमाल करते हैं',

  // LAN
  'lan.webAccess': 'वेब UI एक्सेस',

  // LAN
  'lan.apOnly': 'केवल एक्सेस पॉइंट',

  // LAN
  'lan.bothSides': 'दोनों तरफ़',

  // LAN
  'lan.webAccessHelp': 'एक्सेस पॉइंट चालू होने पर इस पेज तक कौन पहुँच सकता है',

  // LAN
  'lan.resetDefaults': 'डिफ़ॉल्ट पर लौटाएँ',

  // LAN
  'lan.radio': 'रेडियो',

  // LAN
  'lan.country': 'देश',

  // LAN
  'lan.countryHelp': 'कानूनी चैनल और पावर सीमा तय करता है',

  // LAN
  'lan.txPower': 'ट्रांसमिट पावर',

  // LAN
  'lan.channel': 'चैनल',

  // LAN
  'lan.channelHelp': 'बदलने पर क्लाइंट दोबारा जुड़ते हैं',

  // LAN
  'lan.saveRadio': 'रेडियो सहेजें',

  // LAN
  'lan.lockoutTitle': 'यह पेज आपके नेटवर्क के लिए बंद करें?',

  // LAN
  'common.cancel': 'रद्द करें',

  // LAN
  'lan.saveAnyway': 'फिर भी सहेजें',

  // LAN
  'lan.resetTitle': 'एक्सेस पॉइंट रीसेट करें?',

  // LAN
  'common.reset': 'रीसेट करें',

  // LAN
  'lan.networks': 'नेटवर्क',

  // LAN
  'lan.securityCol': 'सुरक्षा',

  // LAN
  'lan.clients': 'क्लाइंट',

  // LAN
  'lan.oneNetwork': '1 नेटवर्क',

  // LAN
  'lan.connected': 'जुड़े हुए क्लाइंट',

  // LAN
  'lan.noClients': 'एक्सेस पॉइंट से कोई क्लाइंट नहीं जुड़ा है।',

  // LAN
  'lan.nameSaved': 'डिवाइस का नाम सहेजा गया',

  // LAN
  'lan.resetFailed': 'रीसेट विफल हुआ',

  // LAN
  'lan.resetDone': 'एक्सेस पॉइंट डिफ़ॉल्ट पर लौट गया',

  // LAN
  'lan.noAnswer': 'कोई जवाब नहीं। यदि आप इस नेटवर्क पर थे तो वह बदल गया हो सकता है; दोबारा जुड़ें।',

  // LAN
  'lan.radioSaved': 'रेडियो सेटिंग सहेजी गई',

  // LAN
  'lan.saved': 'LAN कॉन्फ़िगरेशन सहेजा गया',

  // LAN
  'lan.countryNotSet': 'तय नहीं (हर जगह के लिए सुरक्षित)',

  // Counts
  'count.client.one': '{n} क्लाइंट',
  'count.client.many': '{n} क्लाइंट',
  'count.context.one': '{n} कॉन्टेक्स्ट',
  'count.context.many': '{n} कॉन्टेक्स्ट',
  'count.message.one': '{n} संदेश',
  'count.message.many': '{n} संदेश',

  // Counts
  'count.rule.one': '{n} नियम',
  'count.rule.many': '{n} नियम',

  // Firewall
  'fw.addButton': 'नियम जोड़ें',
  'fw.router': 'राउटर {state}',
  'common.optional': 'वैकल्पिक',

  // Firewall
  'fw.badJson': 'नियमों का JSON ग़लत है — डेमन ने पिछले नियम बनाए रखे।',

  // Firewall
  'fw.addTitle': 'फ़ायरवॉल नियम जोड़ें',

  // Firewall
  'fw.action': 'क्रिया',

  // Firewall
  'fw.dport': 'गंतव्य पोर्ट',

  // Firewall
  'fw.sport': 'स्रोत पोर्ट',

  // Firewall
  'fw.toIp': 'इस IP पर फ़ॉरवर्ड करें',

  // Firewall
  'fw.toPort': 'इस पोर्ट पर फ़ॉरवर्ड करें',

  // Firewall
  'fw.to': 'फ़ॉरवर्ड कहाँ',

  // Firewall
  'common.delete': 'हटाएँ',

  // Firewall
  'fw.required': 'क्रिया और प्रोटोकॉल ज़रूरी हैं',

  // Firewall
  'fw.needIp': 'फ़ॉरवर्ड के लिए लक्ष्य IP चाहिए',

  // Firewall
  'fw.added': 'नियम जोड़ा गया',

  // Firewall
  'fw.deleted': 'नियम हटाया गया',

  // Counts
  'count.flow.one': '{n} फ़्लो',
  'count.flow.many': '{n} फ़्लो',

  // NAT
  'nat.note': 'डिवाइस के एक्सेस पॉइंट पर जुड़े क्लाइंट के कनेक्शन, जो अपलिंक पते से साझा होते हैं। बिना ट्रैफ़िक के TCP फ़्लो 30 मिनट और बाकी 30 सेकंड तक रखे जाते हैं।',

  // NAT
  'nat.client': 'क्लाइंट',

  // NAT
  'nat.destination': 'गंतव्य',

  // NAT
  'nat.packets': 'पैकेट',

  // NAT
  'nat.bytes': 'बाइट',

  // NAT
  'nat.idle': 'निष्क्रिय (s)',

  // NAT
  'nat.empty': 'कोई क्लाइंट कनेक्शन नहीं। राउटर चालू होना चाहिए (सेवाएँ) और कोई क्लाइंट उसके एक्सेस पॉइंट से जुड़ा होना चाहिए।',

  // Port forward
  'pf.saveDnat': 'DNAT सहेजें',
  'pf.savePorts': 'पोर्ट सहेजें',
  'pf.targetIp': 'लक्ष्य IP',
  'pf.portsHelp': 'अल्पविराम से अलग करें, {ip}:{port} पर DNAT होते हैं',
  'pf.targetIpShort': 'लक्ष्य IP',

  // Port forward
  'pf.targetPort': 'लक्ष्य पोर्ट',

  // Port forward
  'pf.ports': 'फ़ॉरवर्ड किए गए पोर्ट',

  // Port forward
  'pf.portList': 'पोर्ट सूची',

  // Port forward
  'pf.rulesApplied': 'लागू नियम',

  // Port forward
  'pf.lastApply': 'पिछली बार लागू',

  // Port forward
  'pf.dnatSaved': 'DNAT सहेजा गया',

  // Port forward
  'pf.dnatFailed': 'DNAT सहेजा नहीं जा सका',

  // Port forward
  'pf.portsSaved': 'पोर्ट सहेजे गए',

  // Port forward
  'pf.portsFailed': 'पोर्ट सहेजे नहीं जा सके',

  // Counts
  'count.route.one': '{n} रूट',
  'count.route.many': '{n} रूट',

  // Counts
  'count.iface.one': '{n} इंटरफ़ेस',
  'count.iface.many': '{n} इंटरफ़ेस',

  // Routes
  'rt.defaultGw': 'डिफ़ॉल्ट गेटवे',

  // Routes
  'rt.scope': 'दायरा',

  // Routes
  'rt.source': 'स्रोत',

  // Routes
  'rt.metric': 'मेट्रिक',

  // Routes
  'rt.noRoutes': 'अभी कोई रूट नहीं — net-router सेवा इन्हें हर कुछ सेकंड में ताज़ा करती है।',

  // Routes
  'rt.name': 'नाम',

  // Routes
  'rt.noIfaces': 'अभी कोई इंटरफ़ेस नहीं।',

  // GPS
  'gps.noFix': 'अभी GPS स्थान नहीं मिला — WP मॉड्यूल का GNSS चालू होना (cell.gps.enable) और खुला आसमान चाहिए। Fix:',

  // GPS
  'gps.fix': 'GPS फ़िक्स',

  // GPS
  'gps.position': 'स्थान',

  // GPS
  'gps.altitude': 'ऊँचाई',

  // GPS
  'gps.speed': 'गति',

  // GPS
  'gps.course': 'दिशा',

  // GPS
  'gps.sats': 'उपग्रह',

  // Sensors
  'sensors.count': '{n} सेंसर',

  // Sensors
  'sensors.none': 'अभी सेंसर की कोई जानकारी नहीं — mangOH Yellow बोर्ड लगने और सेवा चालू होने पर iot-sensord इसे भेजती है।',

  // Sensors
  'sensors.sensor': 'सेंसर',

  // Sensors
  'sensors.temp': 'तापमान',

  // Sensors
  'sensors.humidity': 'नमी',

  // Sensors
  'sensors.pressure': 'दबाव',

  // Sensors
  'sensors.lux': 'रोशनी',

  // Sensors
  'sensors.accel': 'एक्सेलेरोमीटर',

  // Sensors
  'sensors.gyro': 'जाइरोस्कोप',

  // Vehicle
  'vehicle.count': '{n} सिग्नल',

  // Vehicle
  'vehicle.title': 'वाहन (OBD-II)',

  // Vehicle
  'vehicle.busLink': 'बस लिंक:',

  // Vehicle
  'vehicle.none': 'अभी वाहन की कोई जानकारी नहीं — CAN/OBD-II एडॉप्टर लगने (can0 चालू) और सेवा चालू होने पर iot-vehicled इसे भेजती है।',

  // Vehicle
  'vehicle.noEcu': 'बस चालू है, ECU से जवाब नहीं',

  // Vehicle
  'vehicle.down': 'बंद',

  // Vehicle
  'vehicle.rpm': 'इंजन RPM',

  // Vehicle
  'vehicle.coolant': 'कूलेंट तापमान',

  // Vehicle
  'vehicle.throttle': 'थ्रॉटल',

  // Vehicle
  'vehicle.load': 'इंजन लोड',

  // Vehicle
  'vehicle.fuel': 'ईंधन का स्तर',

  // Vehicle
  'vehicle.iat': 'इनटेक हवा का तापमान',

  // MQTT
  'mqtt.hint1': 'वाहन की जानकारी अपने MQTT ब्रोकर पर भेजें। टॉपिक:',
  'mqtt.hint2': 'ब्रोकर होस्ट तय होने तक क्लाइंट रुका रहता है।',

  // MQTT
  'svc.mqtt': 'MQTT मिरर',

  // MQTT
  'mqtt.brokerHost': 'ब्रोकर होस्ट',

  // MQTT
  'mqtt.user': 'यूज़र नाम',

  // MQTT
  'mqtt.suffix': 'टॉपिक का अंतिम भाग',

  // MQTT
  'mqtt.mirror': 'वाहन की जानकारी ब्रोकर पर भेजें',

  // MQTT
  'mqtt.saved': 'MQTT सेटिंग सहेजी गई',

  // Dynamic DNS
  'svc.ddns': 'डायनेमिक DNS',

  // Dynamic DNS
  'ddns.hint': 'इस डिवाइस का बदलता सार्वजनिक IP एक सार्वजनिक होस्ट नाम से जुड़ा रखें। डेमन HTTPS से IP पता करता है और आपके प्रदाता के ज़रिये रिकॉर्ड बदलता है। होस्ट नाम और क्रेडेंशियल के साथ चालू करने तक रुका रहता है।',

  // Dynamic DNS
  'ddns.publicIp': 'सार्वजनिक IP',

  // Dynamic DNS
  'ddns.lastUpdate': 'पिछला अपडेट',

  // Dynamic DNS
  'ddns.lastError': 'पिछली त्रुटि',

  // Dynamic DNS
  'ddns.provider': 'प्रदाता',

  // Dynamic DNS
  'ddns.generic': 'dyndns2 (सामान्य: No-IP / Dynu / deSEC …)',

  // Dynamic DNS
  'ddns.hostname': 'होस्ट नाम',

  // Dynamic DNS
  'ddns.interval': 'अंतराल (s)',

  // Dynamic DNS
  'ddns.ipSource': 'IP का स्रोत',

  // Dynamic DNS
  'ddns.echo': 'echo (HTTPS से IP पता करना)',

  // Dynamic DNS
  'ddns.auto': 'प्रदाता खुद पहचाने',

  // Dynamic DNS
  'ddns.server': 'अपडेट सर्वर',

  // Dynamic DNS
  'ddns.token': 'टोकन',

  // Dynamic DNS
  'ddns.domains': 'डोमेन (लेबल)',

  // Dynamic DNS
  'ddns.zone': 'ज़ोन ID',

  // Dynamic DNS
  'ddns.apiToken': 'API टोकन',

  // Dynamic DNS
  'ddns.hostedZone': 'होस्टेड ज़ोन ID',

  // Dynamic DNS
  'ddns.accessKey': 'एक्सेस की ID',

  // Dynamic DNS
  'ddns.secretKey': 'गुप्त एक्सेस की',

  // Dynamic DNS
  'ddns.enable': 'डायनेमिक DNS चालू करें',

  // Dynamic DNS
  'ddns.saved': 'DDNS सेटिंग सहेजी गई',

  // Services
  'svc.ds': 'डेटा स्टोर',
  'svc.net_router': 'नेटवर्क राउटर',
  'svc.openvpn_client': 'OpenVPN क्लाइंट',
  'svc.lwm2m_client': 'LwM2M क्लाइंट',
  'svc.lwm2m_server': 'LwM2M सर्वर',
  'svc.wifi_client': 'Wi-Fi क्लाइंट',
  'svc.cellular': 'सेल्युलर मॉडेम',
  'svc.sensors': 'सेंसर (I²C)',
  'svc.vehicle': 'वाहन (OBD-II)',
  'svc.container': 'कंटेनर',
  'svc.smsctl': 'SMS नियंत्रण',
  'svc.httpd': 'वेब सर्वर',

  // Services
  'svc.hint1': 'पंक्तियाँ अपने आप जुड़ती हैं — जो भी डेमन',
  'svc.hint2': 'भेजता है वह यहाँ दिखता है। रीस्टार्ट: जिन डेमन में चालू-बंद की सुविधा है उन्हें बंद करके 2 s बाद चालू किया जाता है; बाकी को systemd दोबारा शुरू करता है। ds-server खुद को दोबारा शुरू नहीं कर सकता। "चालू" के नीचे “—” का अर्थ है कि डेमन में यह सुविधा नहीं है।',
  'svc.restarted': 'दोबारा शुरू हुआ',

  // Services
  'svc.restart': 'रीस्टार्ट',
  'svc.noGate': 'इस डेमन को चालू-बंद नहीं किया जा सकता — रीस्टार्ट करें',
  'svc.cpuHint': 'एक CPU कोर का प्रतिशत; कई कोर पर 100% से अधिक हो सकता है',
  'svc.coresHint': 'कंटेनर के लिए उपलब्ध कोर',

  // Shared
  'common.requestFailed': 'अनुरोध विफल हुआ',

  // Services
  'svc.title': 'सेवा प्रबंधन',

  // Services
  'svc.service': 'सेवा',

  // Services
  'svc.memory': 'मेमोरी',

  // Services
  'svc.threads': 'थ्रेड',

  // Services
  'svc.uptime': 'चालू समय',
};
