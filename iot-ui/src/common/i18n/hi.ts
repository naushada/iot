// Hindi. Not yet reviewed by a speaker.
import { Dictionary } from './en';

export const dictionary: Dictionary = {
  'lang.label': 'भाषा',
  'lang.size': 'अक्षर का आकार',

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
  'lan.lockoutKeep': 'अपने नेटवर्क से इस्तेमाल जारी रखने के लिए रद्द करें और "दोनों (एक्सेस पॉइंट और WAN)" चुनें।',
  'lan.lockoutWan': 'वेब UI एक्सेस "केवल WAN" होने पर, जब तक डिवाइस के पास अपलिंक है, यह पेज एक्सेस पॉइंट के क्लाइंट को जवाब नहीं देगा। यदि आप एक्सेस पॉइंट से जुड़े हैं, तो सहेजते ही यह जवाब देना बंद कर देगा।',
  'lan.lockoutWanKeep': 'एक्सेस पॉइंट से इस्तेमाल जारी रखने के लिए रद्द करें और "दोनों (एक्सेस पॉइंट और WAN)" चुनें।',
  'lan.lockoutWanTitle': 'यह पेज एक्सेस पॉइंट के लिए बंद करें?',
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
  'lan.wanOnly': 'केवल WAN',

  // LAN
  'lan.bothSides': 'दोनों (एक्सेस पॉइंट और WAN)',

  // LAN
  'lan.webAccessHelp': 'एक्सेस पॉइंट चालू होने पर इस पेज तक कौन पहुँच सकता है। "केवल WAN" में भी अपलिंक न होने पर एक्सेस पॉइंट को जवाब मिलता है।',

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

  // Users
  'users.adminEsp': 'पहले से बने admin का पासवर्ड बदलने के लिए <code>admin</code> लिखें।',

  // Users
  'users.adminLinux': 'पहले से बना <code>admin</code> यहाँ न बनाया जा सकता है, न हटाया जा सकता है।',

  // Counts
  'count.user.one': '{n} उपयोगकर्ता',
  'count.user.many': '{n} उपयोगकर्ता',

  // Users
  'users.hint': 'मौजूदा आईडी देने पर उस उपयोगकर्ता का पासवर्ड और एक्सेस बदलता है।',
  'users.add': 'जोड़ें / बदलें',
  'common.noDevice': 'डिवाइस से जवाब नहीं मिला।',

  // Users
  'users.saved': 'उपयोगकर्ता {id} सहेजा गया',

  // Users
  'users.deleted': 'उपयोगकर्ता {id} हटाया गया',

  // Users
  'users.access': 'एक्सेस',

  // Users
  'common.retry': 'दोबारा कोशिश करें',

  // Users
  'users.builtin': 'पहले से बना',

  // Users
  'users.noAccess': 'उपयोगकर्ता प्रबंधन के लिए Admin एक्सेस चाहिए।',

  // Users
  'users.required': 'आईडी और पासवर्ड ज़रूरी हैं',

  // Users
  'users.saveFailed': 'उपयोगकर्ता सहेजा नहीं जा सका',

  // Users
  'users.deleteFailed': 'हटाया नहीं जा सका',

  // Logs
  'log.setTo': '{level} पर सेट किया',

  // Logs
  'log.level': 'लॉग स्तर',

  // Logs
  'log.entries': '{n} प्रविष्टियाँ',

  // Logs
  'log.keySet': '{key} को {level} पर सेट किया',

  // Logs
  'log.inherited': 'विरासत में मिला',

  // Logs
  'log.all': 'सभी डेमन',

  // Logs
  'log.globalHelp': 'सामान्य डिफ़ॉल्ट — जब किसी डेमन का अलग स्तर तय न हो',

  // Logs
  'log.counter': 'काउंटर',

  // Logs
  'log.noCounters': 'अभी कोई काउंटर नहीं।',

  // Logs
  'log.output': 'आउटपुट',

  // Logs
  'log.export': 'एक्सपोर्ट',

  // Logs
  'log.auto': 'अपने आप',

  // Logs
  'log.empty': 'अभी कोई लॉग नहीं...',

  // Logs
  'log.setFailed': 'लॉग स्तर सेट नहीं हो सका',

  // Advanced
  'adv.rebootHint': 'डिवाइस को अभी दोबारा शुरू करें। उसके लौटने तक सेवाएँ कुछ देर बंद रहती हैं; कॉन्फ़िगरेशन और क्रेडेंशियल बने रहते हैं।',

  // Advanced
  'adv.factoryWarn': '⚠ यह <b>सहेजा हुआ सारा कॉन्फ़िगरेशन, क्रेडेंशियल और नेटवर्क सेटिंग मिटा देता है</b>, डिवाइस को पहली बार शुरू होने वाले डिफ़ॉल्ट पर लौटाता है और फिर रीबूट करता है। डिवाइस शायद नेटवर्क से हट जाएगा और उसे कंसोल से दोबारा सेट करना होगा। <b>इसे पलटा नहीं जा सकता।</b>',

  // Advanced
  'adv.transferWarn': '⚠ यह <b>डिवाइस को नए मालिक को सौंपता है</b>: मौजूदा ग्राहक के क्रेडेंशियल और VPN भरोसा मिटाता है, क्लाउड से जोड़ भूल जाता है, और दोबारा चालू किए जाने का इंतज़ार करता है। <b>नेटवर्क सेटिंग (WiFi / सेल्युलर) बनी रहती हैं</b> ताकि नया मालिक इसी UI से इसे चालू कर सके — यह फ़ैक्टरी रीसेट नहीं है। डिवाइस आपके बेड़े से निकल जाता है।',

  // Advanced
  'adv.needAdmin': 'इन कार्रवाइयों के लिए Admin एक्सेस चाहिए।',

  // Advanced
  'adv.typePre': 'पुष्टि के लिए',
  'adv.typePost': 'लिखें:',
  'adv.understand': 'मैं समझता/समझती हूँ कि डिवाइस तुरंत रीबूट होगा।',
  'adv.rebootButton': 'डिवाइस रीबूट करें',
  'adv.transferButton': 'डिवाइस सौंपें',
  'adv.failed': 'विफल',

  // Advanced
  'adv.rebooting': 'रीबूट का अनुरोध भेजा गया — डिवाइस दोबारा शुरू हो रहा है…',

  // Advanced
  'adv.rebootSent': 'अनुरोध भेजा गया; हो सकता है डिवाइस रीबूट हो रहा हो।',

  // Advanced
  'adv.resetting': 'फ़ैक्टरी रीसेट का अनुरोध — डिफ़ॉल्ट पर लौटकर रीबूट हो रहा है…',

  // Advanced
  'adv.resetSent': 'अनुरोध भेजा गया; हो सकता है डिवाइस रीसेट हो रहा हो।',

  // Advanced
  'adv.transferring': 'ट्रांसफ़र का अनुरोध — मालिक के क्रेडेंशियल मिटाए जा रहे हैं; डिवाइस दोबारा चालू किए जाने का इंतज़ार करेगा।',

  // Advanced
  'adv.transferFailed': 'त्रुटि: ट्रांसफ़र का अनुरोध विफल हुआ।',

  // Firmware
  'fw2.choose': '<code>iot-esp32s3-&lt;version&gt;.tar</code> पैकेज चुनें। नया फ़र्मवेयर दोबारा शुरू होने पर चलता है। यदि वह 10 मिनट में कोई पेज न दे, तो डिवाइस इसी फ़र्मवेयर पर लौट आता है, इसलिए यह पेज खुला रखें।',

  // Firmware
  'fw2.updateBy': '{source} से अपडेट: {stage}',
  'fw2.received': '{total} में से {done} KB प्राप्त',
  'fw2.written': '{n} KB फ़्लैश में लिखा गया',
  'fw2.rolledBackAt': 'वापस लौटाया गया ({when} को इंस्टॉल हुआ था)',

  // Firmware
  'fw2.update': 'अपडेट',

  // Firmware
  'fw2.needHttps': 'अपलोड के लिए HTTPS चाहिए।',

  // Firmware
  'fw2.adminOnly': 'केवल admin अपडेट कर सकता है।',

  // Firmware
  'fw2.install': 'इंस्टॉल करें',

  // Firmware
  'fw2.version': 'संस्करण',

  // Firmware
  'fw2.board': 'बोर्ड',

  // Firmware
  'fw2.runningSlot': 'चालू स्लॉट',

  // Firmware
  'fw2.otherSlot': 'दूसरा स्लॉट',

  // Firmware
  'fw2.empty': 'खाली',

  // Firmware
  'fw2.pending': 'अभी पुष्टि नहीं हुई',

  // Firmware
  'fw2.confirmed': 'पुष्टि हो चुकी',

  // Firmware
  'fw2.rolledBack': 'वापस लौटाया गया',

  // Firmware
  'fw2.uploading': 'अपलोड हो रहा है…',

  // Firmware
  'fw2.installed': 'इंस्टॉल हो गया। डिवाइस दोबारा शुरू हो रहा है…',

  // Firmware
  'fw2.notBack': 'डिवाइस वापस नहीं आया। 10 मिनट के भीतर यह पेज फिर खोलें, नहीं तो वह पुराने फ़र्मवेयर पर लौट जाएगा।',

  // System
  'sys.firmware': 'फ़र्मवेयर',
  'sys.web': 'वेब UI',
  'sys.system': 'सेटिंग और सिस्टम',
  'sys.free': 'आवंटित नहीं',
  'sys.flash': 'फ़्लैश',
  'sys.count': '{n} पार्टिशन',
  'sys.area': 'सिस्टम क्षेत्र',
  'sys.notKnown': 'पता नहीं',
  'sys.running': 'चालू',
  'sys.previous': 'पिछला',
  'sys.firmwareIn': 'फ़र्मवेयर {version} ({state})',
  'sys.webRunning': 'वेब UI (चालू)',
  'sys.webSpare': 'वेब UI (अतिरिक्त)',

  // System
  'sys.partitions': 'फ़्लैश पार्टिशन',

  // System
  'sys.used': 'इस्तेमाल हुई जगह',

  // System
  'sys.partition': 'पार्टिशन',

  // System
  'sys.contents': 'सामग्री',

  // System
  'sys.size': 'आकार',

  // System
  'sys.usedCol': 'इस्तेमाल',

  // System
  'sys.usage': 'उपयोग',

  // System
  'sys.empty': 'खाली फ़र्मवेयर स्लॉट',

  // System
  'sys.nvs': 'Wi-Fi और सिस्टम डेटा',

  // System
  'sys.phy': 'रेडियो कैलिब्रेशन',

  // System
  'sys.otadata': 'कौन सा फ़र्मवेयर स्लॉट बूट होता है',

  // System
  'sys.config': 'सेटिंग (दोनों स्लॉट में साझा)',

  // Terminal
  'shell.hint': 'इस डिवाइस का शेल — <code>iot-httpd</code> सेवा उपयोगकर्ता के रूप में चलता है, <strong>root के रूप में नहीं</strong> (इसलिए <code>ping</code>, पैकेज इंस्टॉल और <code>/etc</code> में लिखने का अधिकार नहीं है)। केवल Admin के लिए; खाली रहने पर या पेज छोड़ने पर सत्र ख़त्म हो जाता है।',

  // Terminal
  'shell.closed': 'बंद',
  'shell.connecting': 'जुड़ रहा है…',

  // Terminal
  'shell.new': 'नया सत्र',

  // HTTP
  'http.info': 'डिवाइस का वेब UI / REST API <code>http.*</code> स्कीमा से <code>iot-httpd</code> चलाता है। TLS पाथ और Auth ~2s में लागू हो जाते हैं; <code>http.workers</code> के लिए दोबारा शुरू करना पड़ता है। <strong>Listen IP / Port / Scheme केवल पढ़ने के लिए हैं</strong> — डिवाइस कंटेनर एक तय पोर्ट खोलता है (और क्लाउड अपने VPN प्रॉक्सी से इसी पर पहुँचता है); इन्हें बदलने पर UI तक पहुँच बंद हो जाएगी।',

  // HTTP
  'http.shellWarn': 'इस डिवाइस पर रिमोट <strong>शेल</strong> — <code>iot-httpd</code> सेवा उपयोगकर्ता के रूप में चलता है (<strong>root नहीं</strong>), फिर भी यह रिमोट शेल है और यहाँ हमले का सबसे बड़ा रास्ता है। केवल Admin, खाली रहने पर बंद। ज़रूरत न हो तो बंद रखें। हर खुला टर्मिनल एक HTTP वर्कर रोकता है, इसलिए चालू करने से पहले वर्कर थ्रेड ≥ 2 रखें (और दोबारा शुरू करें)।',

  // HTTP
  'http.tlsHint': '(https के लिए ज़रूरी)',
  'http.ca': 'CA बंडल (PEM)',
  'http.caHint': '(वैकल्पिक — mTLS चालू करता है)',
  'http.shell': 'रिमोट शेल',
  'http.shellPage': '(टर्मिनल पेज)',

  // HTTP
  'http.authState': 'Auth {state}',

  // HTTP
  'http.shellState': 'रिमोट शेल {state}',

  // HTTP
  'http.on': 'चालू',
  'http.off': 'बंद',

  // HTTP
  'http.title': 'HTTP सर्वर कॉन्फ़िगरेशन',

  // HTTP
  'http.listen': 'सुनने का पता',

  // HTTP
  'http.portHelp': 'डिवाइस पर कंटेनर इसे तय करता है।',

  // HTTP
  'http.scheme': 'स्कीम',

  // HTTP
  'http.workers': 'वर्कर थ्रेड',

  // HTTP
  'http.workersHelp': '0 = उसी थ्रेड में। बदलने के लिए दोबारा शुरू करना होगा।',

  // HTTP
  'http.cert': 'सर्टिफ़िकेट (PEM)',

  // HTTP
  'http.key': 'निजी कुंजी (PEM)',

  // HTTP
  'http.auth': 'प्रमाणीकरण चालू करें',

  // HTTP
  'http.authHelp': 'बंद होने पर सभी /api/v1/* रास्ते सार्वजनिक होते हैं',

  // HTTP
  'http.enableShell': 'रिमोट शेल (टर्मिनल) चालू करें',

  // HTTP
  'http.toggleFailed': 'बदला नहीं जा सका',

  // HTTP
  'http.saved': 'HTTP कॉन्फ़िगरेशन सहेजा गया',

  // LwM2M
  'm2m.pushed': 'ये मान चालू करते समय बूटस्ट्रैप सर्वर भेजता है और केवल पढ़े जा सकते हैं। बूटस्ट्रैप सर्वर और PSK <strong>सुरक्षा</strong> टैब पर सेट करें।',
  'm2m.securityTitle': 'LwM2M सुरक्षा (बूटस्ट्रैप)',
  'm2m.serverTitle': 'LwM2M सर्वर (डिवाइस प्रबंधन)',
  'm2m.generating': 'बनाया जा रहा है…',
  'm2m.generate': 'BS PSK बनाएँ',
  'm2m.saveCustom': 'कस्टम BS PSK सहेजें',

  // LwM2M
  'm2m.pskText': 'बूटस्ट्रैप हैंडशेक के लिए 32-बाइट की साझा कुंजी बनाएँ, फिर <strong>क्रम संख्या</strong> और बनी कुंजी cloud-ui के प्रोविज़निंग पेज में डालें। कुंजी सहेजी जाती है पर पढ़ी नहीं जा सकती, और यहाँ केवल एक बार दिखती है।',

  // LwM2M
  'm2m.pskDev': 'BS PSK बनाने और सहेजने के लिए कमीशनिंग मोड (<code>iot.dev.mode</code>) चालू करें।',

  // LwM2M
  'm2m.overrideHelp': 'बंद → पहचान sha256(endpoint) से बनती है (डिफ़ॉल्ट)। चालू → नीचे दी गई वेंडर की पहचान और कुंजी इस्तेमाल होती है। DM कॉन्फ़िगरेशन नहीं बदलता।',

  // LwM2M
  'm2m.overrideNote': 'सहेजने पर मौजूदा बूटस्ट्रैप DTLS सत्र बंद होता है और क्लाइंट इन क्रेडेंशियल से अपने आप नया सत्र बनाता है।',

  // LwM2M
  'm2m.useCustom': 'कस्टम बूटस्ट्रैप PSK इस्तेमाल करें (तीसरे पक्ष का वेंडर)',

  // LwM2M
  'm2m.dmUri': 'DM सर्वर URI',

  // LwM2M
  'm2m.binding': 'बाइंडिंग मोड',

  // LwM2M
  'm2m.lifetime': 'अवधि (s)',

  // LwM2M
  'm2m.serial': 'क्रम संख्या',

  // LwM2M
  'm2m.serialPh': 'डिवाइस की क्रम संख्या लिखें',

  // LwM2M
  'm2m.serialSet': 'पहले से तय — केवल पढ़ने के लिए। endpoint और BS PSK पहचान के रूप में इस्तेमाल होती है।',

  // LwM2M
  'm2m.serialPrinted': 'डिवाइस पर छपी है। endpoint और BS PSK पहचान के रूप में इस्तेमाल होती है।',

  // LwM2M
  'm2m.serialNeedDev': 'क्रम संख्या डालने के लिए कमीशनिंग मोड (iot.dev.mode) चालू करें',

  // LwM2M
  'm2m.bsUri': 'बूटस्ट्रैप सर्वर URI',

  // LwM2M
  'm2m.bsFrom': 'डिवाइस कहाँ से बूटस्ट्रैप होता है',

  // LwM2M
  'm2m.bsNeedDev': 'बूटस्ट्रैप URI डालने के लिए कमीशनिंग मोड चालू करें',

  // LwM2M
  'm2m.pskTitle': 'बूटस्ट्रैप PSK (कमीशनिंग)',

  // LwM2M
  'm2m.generated': 'बनी हुई BS PSK (अभी कॉपी करें)',

  // LwM2M
  'm2m.identity': 'BS PSK पहचान',

  // LwM2M
  'm2m.identityPh': 'वेंडर की बूटस्ट्रैप पहचान',

  // LwM2M
  'm2m.identityHelp': 'DTLS PSK पहचान के रूप में जैसी की तैसी इस्तेमाल होती है',

  // LwM2M
  'm2m.keyHex': 'BS PSK कुंजी (hex)',

  // LwM2M
  'm2m.keyPh': 'hex, जैसे 64 अक्षर — मौजूदा रखने के लिए खाली छोड़ें',

  // LwM2M
  'm2m.keyHelp': 'केवल लिखने के लिए। खाली सहेजने पर पुरानी कुंजी बनी रहती है।',

  // LwM2M
  'm2m.commSaved': 'कमीशनिंग सहेजी गई',

  // LwM2M
  'm2m.pskDone': 'BS PSK बन गई — क्रम संख्या और कुंजी cloud-ui प्रोविज़निंग में डालें',

  // LwM2M
  'm2m.pskFailed': 'PSK सहेजी नहीं जा सकी',

  // LwM2M
  'm2m.needIdentity': 'बूटस्ट्रैप PSK पहचान लिखें',

  // LwM2M
  'm2m.notHex': 'PSK कुंजी hex होनी चाहिए (0-9, a-f)',

  // LwM2M
  'm2m.oddHex': 'PSK कुंजी की hex लंबाई सम होनी चाहिए',

  // LwM2M
  'm2m.customOn': 'कस्टम बूटस्ट्रैप PSK सहेजी गई — DTLS फिर बनाने के लिए क्लाइंट दोबारा शुरू हो रहा है',

  // LwM2M
  'm2m.customOff': 'कस्टम बूटस्ट्रैप PSK बंद की गई — क्लाइंट दोबारा शुरू हो रहा है (निकाली गई पहचान)',

  // Software
  'sw.switchHint': 'बदलने पर चुना हुआ बैंक अगले बूट के लिए तय होता है और डिवाइस रीबूट होता है। यदि नया बैंक {bootAttempts} प्रयासों के बाद भी ठीक से न चले, तो बूटलोडर अपने आप मौजूदा बैंक पर लौट आता है।',

  // Software
  'sw.switchWarn': 'डिवाइस तुरंत रीबूट होता है। यदि चुना हुआ बैंक ठीक से न चले तो वह अपने आप मौजूदा बैंक पर लौट आता है — पर दोनों हालत में डिवाइस कुछ देर ऑफ़लाइन रहेगा।',

  // Software
  'sw.opkgHint': 'डिवाइस पर <code>opkg install</code> चलाता है और प्रभावित डेमन दोबारा शुरू करता है। URL में <code>?sha256=</code> और <code>?version=</code> हो सकते हैं।',

  // Software
  'sw.drop': '<code>.ipk</code> / <code>.tar.gz</code> / <code>.raucb</code> यहाँ खींचकर छोड़ें, या चुनने के लिए क्लिक करें',

  // Software
  'sw.chunks': 'डिवाइस पर टुकड़ों में अपलोड होकर वहीं इंस्टॉल होता है: <code>.ipk</code>/<code>.tar.gz</code> <code>opkg</code> से, <code>.raucb</code> <code>rauc</code> से (A/B इमेज — RAUC वाली इमेज चाहिए)।',

  // Software
  'sw.installing': 'अपलोड हो गया — {name} इंस्टॉल हो रहा है…',

  // Software
  'sw.rebootInto': 'इस बैंक में रीबूट करें',
  'sw.versionLower': 'संस्करण {version}',
  'sw.runningBank': 'चालू बैंक',
  'sw.abImage': '(A/B इमेज)',
  'sw.banks': 'A/B बैंक',
  'sw.dualBank': '(दो बैंक वाली इमेज)',
  'sw.unconfirmed': 'पुष्टि नहीं',
  'sw.standby': 'तैयार',
  'sw.switch': 'बदलें और रीबूट करें',
  'sw.uploadingFile': '{name} अपलोड हो रहा है — {pct}%…',
  'sw.applying': 'लागू हो रहा है…',
  'sw.apply': 'लागू करें',
  'sw.idle': 'खाली',
  'sw.downloading': 'डाउनलोड हो रहा है',
  'sw.downloaded': 'डाउनलोड हो गया',
  'sw.updating': 'अपडेट हो रहा है',
  'sw.success': 'सफल',
  'sw.integrity': 'अखंडता त्रुटि',
  'sw.uri': 'URI त्रुटि',
  'sw.install': 'इंस्टॉल त्रुटि',
  'sw.skipped': 'छोड़ा गया',
  'sw.errorN': 'त्रुटि {n}',

  // Software
  'sw.title': 'सॉफ़्टवेयर अपडेट',

  // Software
  'sw.installedVersion': 'इंस्टॉल किया संस्करण',

  // Software
  'sw.package': 'पैकेज',

  // Software
  'sw.download': 'डाउनलोड',

  // Software
  'sw.downloadingDots': 'डाउनलोड हो रहा है…',

  // Software
  'sw.result': 'नतीजा',

  // Software
  'sw.bank': 'बैंक',

  // Software
  'sw.status': 'स्थिति',

  // Software
  'sw.current': 'मौजूदा',

  // Software
  'sw.switchTitle': 'बैंक बदलें और रीबूट करें?',

  // Software
  'sw.rebooting': 'रीबूट हो रहा है…',

  // Software
  'sw.applyTitle': 'पैकेज लागू करें (.ipk URL)',

  // Software
  'sw.packageUrl': 'पैकेज URL',

  // Software
  'sw.orDrop': 'या पैकेज यहाँ छोड़ें',

  // Software
  'sw.noAccess': 'सॉफ़्टवेयर अपडेट के लिए Admin एक्सेस चाहिए।',

  // Software
  'sw.switchRequested': 'बैंक बदलने का अनुरोध — डिवाइस रीबूट हो रहा है…',

  // Software
  'sw.switchFailed': 'बैंक बदला नहीं जा सका',

  // Software
  'sw.urlRequired': 'पैकेज URL ज़रूरी है',

  // Software
  'sw.started': 'अपडेट शुरू हुआ',

  // Software
  'sw.updateFailed': 'अपडेट विफल हुआ',

  // Software
  'sw.pick': '.ipk, .tar, .tar.gz, .tgz या .raucb फ़ाइल चुनें',

  // Software
  'sw.uploadFailed': 'अपलोड विफल हुआ',

  // Containers
  'ct.hint': 'इस डिवाइस के आर्किटेक्चर (linux/arm64) के लिए OCI/Docker रजिस्ट्री से ऊपर दिए नाम के नए कंटेनर में इमेज लाता है, फिर उसकी पंक्ति से <strong>चलाएँ</strong>। <strong>Host</strong> नेटवर्किंग डिवाइस का IP साझा करती है; <strong>Bridge</strong> हर कंटेनर को अपना IP देती है (<code>10.88.0.2</code>, <code>.3</code>, …)। क्रेडेंशियल केवल एक बार भेजे जाते हैं, वापस पढ़े नहीं जाते।',

  // Counts
  'count.container.one': '{n} कंटेनर',
  'count.container.many': '{n} कंटेनर',

  // Containers
  'ct.pullingPct': 'लाया जा रहा है {pct}%',
  'ct.pulling': 'लाया जा रहा है…',
  'ct.pull': 'लाएँ',
  'ct.limit': 'सीमा {n}',
  'ct.noLimit': 'कोई सीमा नहीं',
  'ct.override': '(बदलने के लिए)',
  'ct.regUser': 'रजिस्ट्री यूज़र',
  'ct.regPass': 'रजिस्ट्री पासवर्ड',
  'ct.orBlank': 'या खाली',
  'ct.noOutput': '(कंसोल का कोई आउटपुट नहीं)',

  // Containers
  'ct.fetching': '{name} के लॉग लाए जा रहे हैं…',

  // Containers
  'ct.refreshing': 'लॉग ताज़ा हो रहे हैं…',

  // Containers
  'ct.pullingAs': '{image} को {name} के रूप में लाया जा रहा है…',

  // Containers
  'ct.starting': '{name} शुरू हो रहा है…',

  // Containers
  'ct.stopFirst': '{name} रुक रहा है — रुकने पर फिर हटाएँ',

  // Containers
  'ct.stopping': '{name} रुक रहा है…',

  // Containers
  'ct.removing': '{name} हटाया जा रहा है…',

  // Containers
  'ct.actionFailed': '{action} विफल हुआ',

  // Containers
  'ct.image': 'इमेज',

  // Containers
  'ct.net': 'नेट',

  // Containers
  'ct.mem': 'मेमोरी',

  // Containers
  'ct.run': 'चलाएँ',

  // Containers
  'ct.stop': 'रोकें',

  // Containers
  'ct.empty': 'अभी कोई कंटेनर नहीं — बनाने के लिए नीचे से इमेज लाएँ।',

  // Containers
  'ct.add': 'कंटेनर जोड़ें',

  // Containers
  'ct.imageRef': 'इमेज का पता',

  // Containers
  'ct.network': 'नेटवर्क',

  // Containers
  'ct.host': 'Host (डिवाइस का साझा IP)',

  // Containers
  'ct.bridge': 'Bridge (अपना IP)',

  // Containers
  'ct.memLimit': 'मेमोरी सीमा',

  // Containers
  'ct.close': 'बंद करें',

  // Containers
  'ct.noAccess': 'कंटेनर प्रबंधन के लिए Admin एक्सेस चाहिए।',

  // Containers
  'ct.nameRequired': 'कंटेनर का नाम ज़रूरी है',

  // Containers
  'ct.refRequired': 'इमेज का पता ज़रूरी है',

  // Containers
  'ct.pullFailed': 'इमेज लाई नहीं जा सकी',

  // Routes
  'rt.routerState': 'राउटर की स्थिति',

  // Routes
  'rt.table': 'रूटिंग तालिका',

  // Routes
  'rt.ifaces': 'इंटरफ़ेस',

  // Logs
  'log.diag': 'जाँच जानकारी',

  // Containers
  'ct.entrypoint': 'एंट्रीपॉइंट',

  // Port forward
  'pf.client': '(LwM2M क्लाइंट)',
};
