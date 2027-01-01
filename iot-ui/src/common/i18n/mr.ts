// Marathi. Draft, not yet reviewed by a speaker: see languages.ts.
import { Dictionary } from './en';

export const dictionary: Dictionary = {
  'lang.label': 'भाषा',

  'login.subtitle': 'LwM2M डिव्हाइस व्यवस्थापन',
  'login.userId': 'युजर आयडी',
  'login.password': 'पासवर्ड',
  'login.signIn': 'साइन इन करा',
  'login.signingIn': 'साइन इन होत आहे…',
  'login.missing': 'आयडी आणि पासवर्ड आवश्यक आहेत',
  'login.failed': 'लॉगिन होऊ शकले नाही',
  'login.unreachable': 'जोडणी होऊ शकली नाही — iot-httpd चालू आहे का?',

  'nav.dashboard': 'डॅशबोर्ड',
  'nav.vpn': 'VPN',
  'nav.http': 'HTTP',
  'nav.wan': 'WAN',
  'nav.lan': 'LAN',
  'nav.sensors': 'सेन्सर',
  'nav.vehicle': 'वाहन',
  'nav.mqtt': 'MQTT',
  'nav.ddns': 'DDNS',
  'nav.routing': 'राउटिंग',
  'nav.lwm2m': 'LwM2M',
  'nav.services': 'सेवा',
  'nav.logs': 'लॉग',
  'nav.users': 'वापरकर्ते',
  'nav.software': 'सॉफ्टवेअर',
  'nav.system': 'सिस्टम',
  'nav.containers': 'कंटेनर',
  'nav.shell': 'टर्मिनल',
  'nav.advanced': 'प्रगत',
  'nav.drag': 'क्रम बदलण्यासाठी ओढा',
  'nav.resetOrder': 'क्रम रीसेट करा',
  'nav.resetOrderHint': 'मेनूचा क्रम पूर्ववत करा',
  'nav.light': 'लाइट',
  'nav.dark': 'डार्क',
  'nav.theme': 'थीम बदला',
  'nav.debug': 'डीबग',
  'nav.debugOff': 'डीबग बंद करा',
  'nav.debugHint': 'प्रत्येक फील्डखाली डेटा-स्टोअर की (key) दाखवा',
  'nav.signOut': 'साइन आउट',
  'nav.serialHint': 'अनुक्रमांक',
  'nav.releaseHint': 'चालू रिलीज',

  'top.live': 'लाइव्ह',
  'top.services': '{n} सेवा',
  'top.uptime': '{time} पासून चालू',
  'top.refresh': 'रिफ्रेश करा',

  // Shared
  'common.save': 'जतन करा',
  'common.saving': 'जतन होत आहे…',
  'common.saveFailed': 'जतन करता आले नाही',
  'common.loading': 'लोड होत आहे…',
  'common.property': 'गुणधर्म',
  'common.value': 'मूल्य',
  'common.properties': '{n} गुणधर्म',
  'common.unknown': 'अज्ञात',
  'common.none': 'काहीही नाही',

  // Dashboard
  'dash.title': 'जोडणीची स्थिती',
  'dash.vpnClient': 'OpenVPN क्लायंट',
  'dash.uptime': 'चालू कालावधी {time}',
  'dash.domain': 'डोमेन {name}',
  'dash.lease': 'लीज {n} s',
  'dash.activeWan': 'सक्रिय WAN इंटरफेस',
  'dash.lwm2m': 'LwM2M जोडणी',
  'state.connected': 'जोडलेले',
  'state.disconnected': 'जोडलेले नाही',
  'state.connecting': 'जोडत आहे',
  'lwm2m.bootstrapping': 'बूटस्ट्रॅप: जोडत आहे',
  'lwm2m.bootstrapped': 'बूटस्ट्रॅप: जोडलेले',
  'lwm2m.dmConnecting': 'डिव्हाइस व्यवस्थापन: जोडत आहे',
  'lwm2m.dmConnected': 'डिव्हाइस व्यवस्थापन: जोडलेले',
  'lwm2m.registered': 'LwM2M जोडलेले',
  'lwm2m.failed': 'जोडणी अयशस्वी',

  // Sub-menus
  'tab.reboot': 'रीबूट',
  'tab.factory': 'फॅक्टरी रीसेट',
  'tab.transfer': 'हस्तांतरण',
  'tab.server': 'सर्व्हर',
  'tab.security': 'सुरक्षा',
  'tab.routes': 'रूट',
  'tab.ports': 'पोर्ट फॉरवर्ड',
  'tab.dnat': 'DNAT लक्ष्य',
  'tab.nat': 'NAT',
  'tab.rules': 'फायरवॉल नियम',
  'tab.sensors': 'सेन्सर',
  'tab.gps': 'स्थान (GPS)',
  'tab.allServices': 'सर्व सेवा',
  'tab.configuration': 'कॉन्फिगरेशन',
  'tab.status': 'स्थिती',
  'tab.wifiConfig': 'WiFi कॉन्फिगरेशन',
  'tab.scan': 'स्कॅनचे निकाल',
  'tab.priority': 'प्राधान्य',
  'tab.cellConfig': 'सेल्युलर कॉन्फिगरेशन',
  'tab.cellStatus': 'सेल्युलर स्थिती',

  // VPN
  'vpn.statusTitle': 'VPN जोडणीची स्थिती',
  'vpn.state': 'स्थिती',
  'vpn.ip': 'मिळालेला IP',
  'vpn.gateway': 'गेटवे',
  'vpn.netmask': 'नेटमास्क',
  'vpn.exitCode': 'एक्झिट कोड',
  'vpn.gateReason': 'थांबण्याचे कारण',
  'vpn.boundIface': 'जोडलेला इंटरफेस',
  'vpn.configTitle': 'OpenVPN क्लायंट कॉन्फिगरेशन',
  'vpn.remoteHost': 'रिमोट होस्ट',
  'vpn.port': 'पोर्ट',
  'vpn.protocol': 'प्रोटोकॉल',
  'vpn.cipher': 'सायफर',
  'vpn.deviceType': 'डिव्हाइसचा प्रकार',
  'vpn.mgmtPort': 'व्यवस्थापन पोर्ट',
  'vpn.certPath': 'क्लायंट सर्टिफिकेटचा पाथ',
  'vpn.keyPath': 'खाजगी कीचा पाथ',
  'vpn.caPath': 'CA सर्टिफिकेटचा पाथ',
  'vpn.saved': 'VPN कॉन्फिगरेशन जतन झाले',

  // Wi-Fi
  'wifi.title': 'WiFi कॉन्फिगरेशन',

  // Wi-Fi
  'wifi.iface': 'इंटरफेस',

  // Wi-Fi
  'wifi.wpaPath': 'wpa_supplicant चा पाथ',

  // Wi-Fi
  'wifi.ctrlDir': 'कंट्रोल डिरेक्टरी',

  // Wi-Fi
  'wifi.dhcp': 'DHCP क्लायंट',

  // Wi-Fi
  'wifi.scanInterval': 'स्कॅनचा कालावधी (s)',

  // Wi-Fi
  'wifi.maxResults': 'कमाल स्कॅन निकाल',

  // Wi-Fi
  'wifi.savedNetworks': 'जतन केलेली नेटवर्क',

  // Wi-Fi
  'wifi.priority': 'प्राधान्य',

  // Wi-Fi
  'wifi.keyMgmt': 'की व्यवस्थापन',

  // Wi-Fi
  'common.actions': 'कृती',

  // Wi-Fi
  'wifi.notShown': 'दाखवले जात नाही',

  // Wi-Fi
  'wifi.lastResort': 'शेवटचा पर्याय',

  // Wi-Fi
  'wifi.builtin': 'फर्मवेअरमध्ये अंतर्भूत',

  // Wi-Fi
  'wifi.connected': 'जोडलेले',

  // Wi-Fi
  'wifi.open': 'खुले',

  // Wi-Fi
  'common.remove': 'काढा',

  // Wi-Fi
  'wifi.addNetwork': '+ नेटवर्क जोडा',

  // Wi-Fi
  'wifi.savedCount': '{n} जतन केलेली',

  // Wi-Fi
  'wifi.saved': 'WiFi कॉन्फिगरेशन जतन झाले',

  // Wi-Fi scan
  'scan.scanning': 'स्कॅन होत आहे…',
  'scan.now': 'आता स्कॅन करा',
  'scan.connectedTo': '{ssid} शी जोडलेले',
  'scan.triggered': 'स्कॅन सुरू झाले (विनंती #{n})',
  'common.error': 'त्रुटी: {err}',
  'scan.hidden': '(लपवलेले)',
  'scan.found': '{n} नेटवर्क सापडली',

  // Wi-Fi scan
  'scan.title': 'WiFi स्कॅनचे निकाल',

  // Wi-Fi scan
  'scan.signal': 'सिग्नल',

  // Wi-Fi scan
  'scan.flags': 'फ्लॅग',

  // Wi-Fi scan
  'scan.empty': 'अजून निकाल नाहीत — स्कॅनसाठी "आता स्कॅन करा" दाबा.',

  // Wi-Fi scan
  'scan.failed': 'स्कॅनची विनंती अयशस्वी झाली',

  // Interface priority
  'prio.title': 'इंटरफेस प्राधान्य',

  // Interface priority
  'prio.desc': 'स्वल्पविरामाने वेगळी केलेली प्राधान्य सूची — सर्वाधिक प्राधान्याचा OPER-UP इंटरफेस सक्रिय WAN मार्ग होतो.',

  // Interface priority
  'prio.list': 'प्राधान्य सूची',

  // Interface priority
  'prio.eth': 'Ethernet इंटरफेस',

  // Interface priority
  'prio.wifi': 'WiFi इंटरफेस',

  // Interface priority
  'prio.cell': 'सेल्युलर इंटरफेस',

  // Interface priority
  'common.pollInterval': 'पोल कालावधी (s)',

  // Interface priority
  'prio.active': 'सक्रिय इंटरफेस',

  // Interface priority
  'prio.saved': 'इंटरफेस प्राधान्य जतन झाले',

  // Cellular settings
  'cellcfg.title': 'सेल्युलर कॉन्फिगरेशन',

  // Cellular settings
  'cellcfg.hint1': 'cellular-client सेवा हे सुरू होताना वाचते (लागू करण्यासाठी ती पुन्हा सुरू करा). AT पोर्ट याने ओळखा:',

  // Cellular settings
  'cellcfg.hint2': '; GPS TTY फक्त Quectel मॉडेमवर रिकामे ठेवा (Sierra WP NMEA पोर्ट वापरते).',

  // Cellular settings
  'cellcfg.apnHelp': 'डेटा कॉन्टेक्स्टसाठी ऑपरेटर/SIM चा APN.',

  // Cellular settings
  'cellcfg.atTty': 'मॉडेम AT TTY',

  // Cellular settings
  'cellcfg.atHelp': 'AT कंट्रोल पोर्ट.',

  // Cellular settings
  'cellcfg.gpsTty': 'GPS NMEA TTY',

  // Cellular settings
  'cellcfg.gpsHelp': 'रिकामे = AT द्वारे GPS (फक्त Quectel).',

  // Cellular settings
  'cellcfg.pollHelp': 'स्थिती किती वेळाने वाचावी.',

  // Cellular settings
  'cellcfg.rat': 'रेडिओ तंत्रज्ञान',

  // Cellular settings
  'cellcfg.unchanged': 'आहे तसेच ठेवा',

  // Cellular settings
  'cellcfg.auto': 'स्वयंचलित',

  // Cellular settings
  'cellcfg.gsm': 'फक्त GSM (2G)',

  // Cellular settings
  'cellcfg.umts': 'फक्त UMTS (3G)',

  // Cellular settings
  'cellcfg.lte': 'फक्त LTE',

  // Cellular settings
  'cellcfg.ratHelp': 'AT!SELRAT द्वारे लागू होते (Sierra). फक्त 2G मिळत असल्यास GSM निवडा.',

  // Cellular settings
  'cellcfg.enableGps': 'GPS सुरू करा',

  // Cellular settings
  'cellcfg.receiveSms': 'SMS स्वीकारा',

  // Cellular settings
  'cellcfg.cid': 'डेटा कॉन्टेक्स्ट (cid)',

  // Cellular settings
  'cellcfg.cidHelp': 'कोणता PDP कॉन्टेक्स्ट सेट करावा — स्थिती पानावरील डेटा कॉन्टेक्स्ट पाहा.',

  // Cellular settings
  'smsctl.title': 'SMS द्वारे डिव्हाइस नियंत्रण',

  // Cellular settings
  'smsctl.gate1': 'SMS नियंत्रणासाठी असे मॉडेम हवे जे ओळखले गेले आहे',

  // Cellular settings
  'smsctl.and': 'आणि',

  // Cellular settings
  'smsctl.gate2': 'नेटवर्कवर नोंदणीकृत असेल — डिव्हाइसला आदेश SMS ने मिळतात. मॉडेमची सध्याची स्थिती:',

  // Cellular settings
  'smsctl.gate3': '. ही फील्ड तेव्हा उघडतात जेव्हा स्थिती होईल',

  // Cellular settings
  'smsctl.hint1': 'ऑपरेटर SMS पाठवून हे डिव्हाइस नियंत्रित करू शकतो — डिव्हाइसकडे कोणताही IP मार्ग नसताना हाच शेवटचा मार्ग आहे. आदेश डिव्हाइसच्या लॉगिनने तपासले जातात:',

  // Cellular settings
  'smsctl.then': ', नंतर',

  // Cellular settings
  'smsctl.plain': 'पासवर्ड कॅरिअरच्या नेटवर्कवर एन्क्रिप्शनशिवाय जातो',

  // Cellular settings
  'smsctl.hint2': '— यासाठी वेगळे Admin खाते ठेवा, आणि परवानगी दिलेल्या क्रमांकांची सूची करा म्हणजे अनोळखी प्रेषकांकडे उत्तर न देता दुर्लक्ष होईल.',

  // Cellular settings
  'smsctl.label': 'SMS नियंत्रण',

  // Cellular settings
  'smsctl.accept': 'IOT आदेश स्वीकारा',

  // Cellular settings
  'smsctl.numbers': 'परवानगी असलेले क्रमांक',

  // Cellular settings
  'smsctl.numbersHelp': 'स्वल्पविरामाने वेगळे करा. रिकामे = कोणताही प्रेषक लॉगिनचा प्रयत्न करू शकतो.',

  // Cellular settings
  'smsctl.ttl': 'सत्राचा कालावधी (s)',

  // Cellular settings
  'smsctl.ttlHelp': 'लॉगिन किती वेळ वैध राहील.',

  // Cellular settings
  'smsctl.lockout': 'इतक्या वेळानंतर रोखा',

  // Cellular settings
  'smsctl.lockoutHelp': 'रोखण्यापूर्वी प्रति क्रमांक अयशस्वी लॉगिन.',

  // Cellular settings
  'cellcfg.saved': 'जतन झाले — SMS नियंत्रण लगेच लागू होते; cell.* साठी cellular-client पुन्हा सुरू करावा लागेल (किंवा मॉड्यूल रीस्टार्ट करा)',

  // Cellular settings
  'cell.absent': 'अनुपस्थित',

  // Cellular status
  'cell.restarting': 'पुन्हा सुरू होत आहे…',
  'cell.restart': 'मॉड्यूल रीस्टार्ट करा',
  'cell.clearing': 'पुसले जात आहे…',
  'common.clear': 'पुसा',
  'cell.sending': 'पाठवत आहे…',
  'cell.send': 'पाठवा',
  'cell.contexts': 'कॉन्टेक्स्ट: {n}',
  'cell.messages': 'संदेश: {n}',
  'cell.sendStatus': 'स्थिती: {status}',
  'cell.undefined': '(निश्चित नाही)',

  // Cellular status
  'cell.profilesHint2': 'हे डिव्हाइस सेट करत असलेला कॉन्टेक्स्ट दाखवते',
  'cell.profilesHint3': 'आणि ज्यातून IP व DNS वाचते.',

  // Cellular status
  'cell.title': 'सेल्युलर मॉडेम',

  // Cellular status
  'cell.noData': 'अजून सेल्युलर माहिती नाही — WP मॉडेम जोडून सुरू केल्यावर cellular-client सेवा ती पाठवते.',

  // Cellular status
  'cell.offline': 'मॉडेम आढळले नाही — ते बंद किंवा काढलेले असू शकते. खालील मूल्ये शेवटची वाचलेली आहेत.',

  // Cellular status
  'cell.profiles': 'डेटा कॉन्टेक्स्ट (PDP प्रोफाइल)',

  // Cellular status
  'cell.profilesHint1': 'मॉडेममधील सर्व कॉन्टेक्स्ट. आपण सेट केलेल्याशिवायही मॉड्यूलमध्ये असतात — eSIM आपली प्रोफाइलही येथेच ठेवते — म्हणून',

  // Cellular status
  'cell.ours': 'आपला',

  // Cellular status
  'cell.pdpType': 'PDP प्रकार',

  // Cellular status
  'cell.noContexts': 'अजून एकही डेटा कॉन्टेक्स्ट वाचलेला नाही.',

  // Cellular status
  'cell.oursTag': 'आपला',

  // Cellular status
  'cell.received': 'आलेले SMS',

  // Cellular status
  'common.time': 'वेळ',

  // Cellular status
  'cell.sender': 'प्रेषक',

  // Cellular status
  'cell.message': 'संदेश',

  // Cellular status
  'cell.noSms': 'अजून एकही SMS आलेला नाही.',

  // Cellular status
  'cell.sendTitle': 'SMS पाठवा',

  // Cellular status
  'cell.moHint': 'मॉडेमद्वारे पाठवले जाते (AT+CMGS). पोहोचणे SIM च्या SMS प्लॅनवर अवलंबून आहे.',

  // Cellular status
  'cell.restartRequested': 'मॉड्यूल रीस्टार्टची विनंती पाठवली — स्थितीवर लक्ष ठेवा',

  // Cellular status
  'cell.restartFailed': 'रीस्टार्टची विनंती अयशस्वी झाली',

  // Cellular status
  'cell.queued': 'SMS रांगेत आहे — खाली स्थिती पाहा',

  // Cellular status
  'cell.sendFailed': 'पाठवता आले नाही',

  // Cellular status
  'cell.cleared': 'SMS इतिहास पुसला',

  // Cellular status
  'cell.clearFailed': 'पुसता आले नाही',

  // Cellular status
  'cell.operator': 'ऑपरेटर',

  // Cellular status
  'cell.tech': 'तंत्रज्ञान',

  // Cellular status
  'cell.reg': 'नोंदणी',

  // Cellular status
  'cell.regCs': 'नोंदणी (CS / SMS)',

  // Cellular status
  'cell.regPs': 'नोंदणी (PS / डेटा)',

  // Cellular status
  'cell.regLte': 'नोंदणी (LTE)',

  // Cellular status
  'cell.capability': 'क्षमता',

  // Cellular status
  'cell.ip': 'IP पत्ता',

  // Cellular status
  'cell.model': 'मॉडेल',

  // Cellular status
  'cell.fw': 'फर्मवेअर',

  // Cellular status
  'cell.reject': 'नाकारण्याचे कारण',

  // Cellular status
  'cell.smsCount': 'आलेले SMS',

  // Cellular status
  'cell.smsStorage': 'SIM वरील SMS साठवण',

  // LAN
  'lan.nameNote': 'डिव्हाइसचा पत्ता माहीत नसतानाही हे पान नावाने उघडा:',
  'lan.hostHelp': 'a-z, 0-9 आणि -, कमाल 63; रिकामे: {name}',
  'lan.lockoutOpen': 'पुढे काम करण्यासाठी ॲक्सेस पॉइंटशी जोडा आणि उघडा',
  'lan.maximum': 'कमाल',
  'lan.up': 'चालू',
  'lan.off': 'बंद',
  'lan.clientCount': 'क्लायंट: {n}',
  'lan.moving': '{url} वर जात आहे; तेथे पुन्हा साइन इन करा',
  'lan.apNote': 'डिव्हाइसचे स्वतःचे नेटवर्क. क्लायंटना त्याच्या /24 मधून पत्ते मिळतात आणि ते अपलिंक वाटून घेतात. खाजगी नसलेला किंवा अपलिंकशी टक्कर होणारा पत्ता नाकारला जातो. हे बंद केल्यास त्याचे क्लायंट तुटतात.',
  'lan.offNote': '"सुरू" ची खूण काढून जतन केल्यास राउटर मोड बंद होतो: हे नेटवर्क नाहीसे होते. ज्या बिल्डमध्ये आधीपासून Wi-Fi नाही, त्यात 192.168.4.1 वरील सेटअप नेटवर्क iot-<mac> त्याची जागा घेते, तुमच्या पासवर्डसह, किंवा तुम्ही ठेवला नसल्यास तयार केलेल्या पासवर्डसह. येथील नाव, पासवर्ड आणि पत्ता पुन्हा सुरू करताना वापरण्यासाठी ठेवले जातात.',
  'lan.radioNote': 'हे नेटवर्क आणि अपलिंक एकाच रेडिओवर चालतात: कमी पॉवरमुळे राउटरशी जोडणीही कमकुवत होते. डिव्हाइस एखाद्या नेटवर्कशी जोडलेले असताना ॲक्सेस पॉइंट त्याच नेटवर्कचा चॅनेल वापरतो.',
  'lan.lockout1': 'वेब UI ॲक्सेस "फक्त ॲक्सेस पॉइंट" असल्यास हे पान फक्त ॲक्सेस पॉइंटच्या क्लायंटनाच उत्तर देईल. तुम्ही राउटरद्वारे जोडलेले असाल, तर जतन करताच ते उत्तर देणे थांबवेल.',
  'lan.lockoutKeep': 'तुमच्या नेटवर्कवरून वापर सुरू ठेवण्यासाठी रद्द करा आणि "दोन्ही बाजू" निवडा.',
  'lan.reset1': 'नाव पुन्हा iot-<mac> होईल आणि तुमचा पासवर्ड काढला जाईल, म्हणून डिव्हाइसने तयार केलेला पासवर्ड पुन्हा लागू होईल. तो फक्त डिव्हाइस सुरू होताना USB सीरियल कन्सोलवर दिसतो. सेटअप नेटवर्कही तोच वापरते.',
  'lan.reset2': 'ॲक्सेस पॉइंटवरील सर्वजण, तुम्ही त्यावर असाल तर तुम्हीही, तुटतील. राउटर मोड आणि पत्ता बदलत नाहीत.',

  // LAN
  'lan.title': 'LAN',

  // LAN
  'lan.deviceName': 'डिव्हाइसचे नाव',

  // LAN
  'lan.hostName': 'होस्टचे नाव',

  // LAN
  'lan.saveName': 'नाव जतन करा',

  // LAN
  'lan.ap': 'ॲक्सेस पॉइंट',

  // LAN
  'lan.enabled': 'सुरू',

  // LAN
  'lan.ssid': 'नाव (SSID)',

  // LAN
  'lan.password': 'पासवर्ड',

  // LAN
  'lan.unchanged': 'पूर्वीसारखेच',

  // LAN
  'lan.pskHelp': '8–63 अक्षरे; रिकामे: पूर्वीसारखेच. सेटअप नेटवर्क iot-<mac> लाही हेच संरक्षण देते',

  // LAN
  'lan.emptyMac': 'रिकामे: iot-<mac>',

  // LAN
  'lan.address': 'पत्ता',

  // LAN
  'lan.addressHelp': 'डिव्हाइसचा पत्ता; उरलेले /24 क्लायंट वापरतात',

  // LAN
  'lan.webAccess': 'वेब UI ॲक्सेस',

  // LAN
  'lan.apOnly': 'फक्त ॲक्सेस पॉइंट',

  // LAN
  'lan.bothSides': 'दोन्ही बाजू',

  // LAN
  'lan.webAccessHelp': 'ॲक्सेस पॉइंट सुरू असताना या पानापर्यंत कोण पोहोचू शकतो',

  // LAN
  'lan.resetDefaults': 'डीफॉल्टवर परत आणा',

  // LAN
  'lan.radio': 'रेडिओ',

  // LAN
  'lan.country': 'देश',

  // LAN
  'lan.countryHelp': 'कायदेशीर चॅनेल आणि पॉवर मर्यादा ठरवते',

  // LAN
  'lan.txPower': 'ट्रान्समिट पॉवर',

  // LAN
  'lan.channel': 'चॅनेल',

  // LAN
  'lan.channelHelp': 'बदलानंतर क्लायंट पुन्हा जोडतात',

  // LAN
  'lan.saveRadio': 'रेडिओ जतन करा',

  // LAN
  'lan.lockoutTitle': 'हे पान तुमच्या नेटवर्कसाठी बंद करायचे?',

  // LAN
  'common.cancel': 'रद्द करा',

  // LAN
  'lan.saveAnyway': 'तरीही जतन करा',

  // LAN
  'lan.resetTitle': 'ॲक्सेस पॉइंट रीसेट करायचा?',

  // LAN
  'common.reset': 'रीसेट करा',

  // LAN
  'lan.networks': 'नेटवर्क',

  // LAN
  'lan.securityCol': 'सुरक्षा',

  // LAN
  'lan.clients': 'क्लायंट',

  // LAN
  'lan.oneNetwork': '1 नेटवर्क',

  // LAN
  'lan.connected': 'जोडलेले क्लायंट',

  // LAN
  'lan.noClients': 'ॲक्सेस पॉइंटशी एकही क्लायंट जोडलेला नाही.',

  // LAN
  'lan.nameSaved': 'डिव्हाइसचे नाव जतन झाले',

  // LAN
  'lan.resetFailed': 'रीसेट अयशस्वी झाले',

  // LAN
  'lan.resetDone': 'ॲक्सेस पॉइंट डीफॉल्टवर आणला',

  // LAN
  'lan.noAnswer': 'उत्तर नाही. तुम्ही या नेटवर्कवर असाल तर ते बदलले असू शकते; पुन्हा जोडा.',

  // LAN
  'lan.radioSaved': 'रेडिओ सेटिंग जतन झाली',

  // LAN
  'lan.saved': 'LAN कॉन्फिगरेशन जतन झाले',

  // LAN
  'lan.countryNotSet': 'निश्चित नाही (सर्वत्र सुरक्षित)',
};
