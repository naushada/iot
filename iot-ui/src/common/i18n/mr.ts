// Marathi. Not yet reviewed by a speaker.
import { Dictionary } from './en';

export const dictionary: Dictionary = {
  'lang.label': 'भाषा',
  'lang.size': 'अक्षरांचा आकार',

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
  'lan.moving': '{url} वर जात आहे; तेथे पुन्हा साइन इन करा',
  'lan.apNote': 'डिव्हाइसचे स्वतःचे नेटवर्क. क्लायंटना त्याच्या /24 मधून पत्ते मिळतात आणि ते अपलिंक वाटून घेतात. खाजगी नसलेला किंवा अपलिंकशी टक्कर होणारा पत्ता नाकारला जातो. हे बंद केल्यास त्याचे क्लायंट तुटतात.',
  'lan.offNote': '"सुरू" ची खूण काढून जतन केल्यास राउटर मोड बंद होतो: हे नेटवर्क नाहीसे होते. ज्या बिल्डमध्ये आधीपासून Wi-Fi नाही, त्यात 192.168.4.1 वरील सेटअप नेटवर्क iot-<mac> त्याची जागा घेते, तुमच्या पासवर्डसह, किंवा तुम्ही ठेवला नसल्यास तयार केलेल्या पासवर्डसह. येथील नाव, पासवर्ड आणि पत्ता पुन्हा सुरू करताना वापरण्यासाठी ठेवले जातात.',
  'lan.radioNote': 'हे नेटवर्क आणि अपलिंक एकाच रेडिओवर चालतात: कमी पॉवरमुळे राउटरशी जोडणीही कमकुवत होते. डिव्हाइस एखाद्या नेटवर्कशी जोडलेले असताना ॲक्सेस पॉइंट त्याच नेटवर्कचा चॅनेल वापरतो.',
  'lan.lockout1': 'वेब UI ॲक्सेस "फक्त ॲक्सेस पॉइंट" असल्यास हे पान फक्त ॲक्सेस पॉइंटच्या क्लायंटनाच उत्तर देईल. तुम्ही राउटरद्वारे जोडलेले असाल, तर जतन करताच ते उत्तर देणे थांबवेल.',
  'lan.lockoutKeep': 'तुमच्या नेटवर्कवरून वापर सुरू ठेवण्यासाठी रद्द करा आणि "दोन्ही (ॲक्सेस पॉइंट आणि WAN)" निवडा.',
  'lan.lockoutWan': 'वेब UI ॲक्सेस "फक्त WAN" असल्यास, डिव्हाइसला अपलिंक असेपर्यंत हे पान ॲक्सेस पॉइंटच्या क्लायंटना उत्तर देणार नाही. तुम्ही ॲक्सेस पॉइंटला जोडलेले असाल, तर जतन करताच ते उत्तर देणे थांबवेल.',
  'lan.lockoutWanKeep': 'ॲक्सेस पॉइंटवरून वापर सुरू ठेवण्यासाठी रद्द करा आणि "दोन्ही (ॲक्सेस पॉइंट आणि WAN)" निवडा.',
  'lan.lockoutWanTitle': 'हे पान ॲक्सेस पॉइंटसाठी बंद करायचे?',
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
  'lan.wanOnly': 'फक्त WAN',

  // LAN
  'lan.bothSides': 'दोन्ही (ॲक्सेस पॉइंट आणि WAN)',

  // LAN
  'lan.webAccessHelp': 'ॲक्सेस पॉइंट सुरू असताना या पानापर्यंत कोण पोहोचू शकतो. "फक्त WAN" मध्येही अपलिंक नसताना ॲक्सेस पॉइंटला उत्तर मिळते.',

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

  // Counts
  'count.client.one': '{n} क्लायंट',
  'count.client.many': '{n} क्लायंट',
  'count.context.one': '{n} कॉन्टेक्स्ट',
  'count.context.many': '{n} कॉन्टेक्स्ट',
  'count.message.one': '{n} संदेश',
  'count.message.many': '{n} संदेश',

  // Counts
  'count.rule.one': '{n} नियम',
  'count.rule.many': '{n} नियम',

  // Firewall
  'fw.addButton': 'नियम जोडा',
  'fw.router': 'राउटर {state}',
  'common.optional': 'ऐच्छिक',

  // Firewall
  'fw.badJson': 'नियमांचे JSON चुकीचे आहे — डिमनने आधीचे नियम ठेवले.',

  // Firewall
  'fw.addTitle': 'फायरवॉल नियम जोडा',

  // Firewall
  'fw.action': 'क्रिया',

  // Firewall
  'fw.dport': 'गंतव्य पोर्ट',

  // Firewall
  'fw.sport': 'स्रोत पोर्ट',

  // Firewall
  'fw.toIp': 'या IP वर फॉरवर्ड करा',

  // Firewall
  'fw.toPort': 'या पोर्टवर फॉरवर्ड करा',

  // Firewall
  'fw.to': 'फॉरवर्ड कोठे',

  // Firewall
  'common.delete': 'हटवा',

  // Firewall
  'fw.required': 'क्रिया आणि प्रोटोकॉल आवश्यक आहेत',

  // Firewall
  'fw.needIp': 'फॉरवर्डसाठी लक्ष्य IP आवश्यक आहे',

  // Firewall
  'fw.added': 'नियम जोडला',

  // Firewall
  'fw.deleted': 'नियम हटवला',

  // Counts
  'count.flow.one': '{n} फ्लो',
  'count.flow.many': '{n} फ्लो',

  // NAT
  'nat.note': 'डिव्हाइसच्या ॲक्सेस पॉइंटवरील क्लायंटच्या जोडण्या, ज्या अपलिंक पत्त्यावरून सामायिक होतात. ट्रॅफिक नसताना TCP फ्लो 30 मिनिटे आणि इतर 30 सेकंद ठेवले जातात.',

  // NAT
  'nat.client': 'क्लायंट',

  // NAT
  'nat.destination': 'गंतव्य',

  // NAT
  'nat.packets': 'पॅकेट',

  // NAT
  'nat.bytes': 'बाइट',

  // NAT
  'nat.idle': 'निष्क्रिय (s)',

  // NAT
  'nat.empty': 'क्लायंट जोडण्या नाहीत. राउटर सुरू असावा (सेवा) आणि एखादा क्लायंट त्याच्या ॲक्सेस पॉइंटशी जोडलेला असावा.',

  // Port forward
  'pf.saveDnat': 'DNAT जतन करा',
  'pf.savePorts': 'पोर्ट जतन करा',
  'pf.targetIp': 'लक्ष्य IP',
  'pf.portsHelp': 'स्वल्पविरामाने वेगळे करा, {ip}:{port} वर DNAT होतात',
  'pf.targetIpShort': 'लक्ष्य IP',

  // Port forward
  'pf.targetPort': 'लक्ष्य पोर्ट',

  // Port forward
  'pf.ports': 'फॉरवर्ड केलेले पोर्ट',

  // Port forward
  'pf.portList': 'पोर्ट सूची',

  // Port forward
  'pf.rulesApplied': 'लागू नियम',

  // Port forward
  'pf.lastApply': 'शेवटी लागू',

  // Port forward
  'pf.dnatSaved': 'DNAT जतन झाले',

  // Port forward
  'pf.dnatFailed': 'DNAT जतन करता आले नाही',

  // Port forward
  'pf.portsSaved': 'पोर्ट जतन झाले',

  // Port forward
  'pf.portsFailed': 'पोर्ट जतन करता आले नाही',

  // Counts
  'count.route.one': '{n} रूट',
  'count.route.many': '{n} रूट',

  // Counts
  'count.iface.one': '{n} इंटरफेस',
  'count.iface.many': '{n} इंटरफेस',

  // Routes
  'rt.defaultGw': 'डीफॉल्ट गेटवे',

  // Routes
  'rt.scope': 'व्याप्ती',

  // Routes
  'rt.source': 'स्रोत',

  // Routes
  'rt.metric': 'मेट्रिक',

  // Routes
  'rt.noRoutes': 'अजून रूट नाहीत — net-router सेवा ते दर काही सेकंदांनी ताजे करते.',

  // Routes
  'rt.name': 'नाव',

  // Routes
  'rt.noIfaces': 'अजून इंटरफेस नाहीत.',

  // GPS
  'gps.noFix': 'अजून GPS स्थान मिळालेले नाही — WP मॉड्यूलचे GNSS सुरू (cell.gps.enable) आणि मोकळे आकाश हवे. Fix:',

  // GPS
  'gps.fix': 'GPS फिक्स',

  // GPS
  'gps.position': 'स्थान',

  // GPS
  'gps.altitude': 'उंची',

  // GPS
  'gps.speed': 'वेग',

  // GPS
  'gps.course': 'दिशा',

  // GPS
  'gps.sats': 'उपग्रह',

  // Sensors
  'sensors.count': '{n} सेन्सर',

  // Sensors
  'sensors.none': 'अजून सेन्सर माहिती नाही — mangOH Yellow बोर्ड जोडून सेवा सुरू केल्यावर iot-sensord ती पाठवते.',

  // Sensors
  'sensors.sensor': 'सेन्सर',

  // Sensors
  'sensors.temp': 'तापमान',

  // Sensors
  'sensors.humidity': 'आर्द्रता',

  // Sensors
  'sensors.pressure': 'दाब',

  // Sensors
  'sensors.lux': 'प्रकाश तीव्रता',

  // Sensors
  'sensors.accel': 'ॲक्सेलेरोमीटर',

  // Sensors
  'sensors.gyro': 'जायरोस्कोप',

  // Vehicle
  'vehicle.count': '{n} सिग्नल',

  // Vehicle
  'vehicle.title': 'वाहन (OBD-II)',

  // Vehicle
  'vehicle.busLink': 'बस लिंक:',

  // Vehicle
  'vehicle.none': 'अजून वाहन माहिती नाही — CAN/OBD-II ॲडॉप्टर जोडून (can0 सुरू) सेवा सुरू केल्यावर iot-vehicled ती पाठवते.',

  // Vehicle
  'vehicle.noEcu': 'बस सुरू आहे, ECU कडून उत्तर नाही',

  // Vehicle
  'vehicle.down': 'बंद',

  // Vehicle
  'vehicle.rpm': 'इंजिन RPM',

  // Vehicle
  'vehicle.coolant': 'कूलंट तापमान',

  // Vehicle
  'vehicle.throttle': 'थ्रॉटल',

  // Vehicle
  'vehicle.load': 'इंजिन लोड',

  // Vehicle
  'vehicle.fuel': 'इंधन पातळी',

  // Vehicle
  'vehicle.iat': 'इनटेक हवेचे तापमान',

  // MQTT
  'mqtt.hint1': 'वाहन माहिती तुमच्या MQTT ब्रोकरकडे पाठवा. टॉपिक:',
  'mqtt.hint2': 'ब्रोकर होस्ट ठरेपर्यंत क्लायंट थांबून राहतो.',

  // MQTT
  'svc.mqtt': 'MQTT मिरर',

  // MQTT
  'mqtt.brokerHost': 'ब्रोकर होस्ट',

  // MQTT
  'mqtt.user': 'युजर नाव',

  // MQTT
  'mqtt.suffix': 'टॉपिकचा शेवटचा भाग',

  // MQTT
  'mqtt.mirror': 'वाहन माहिती ब्रोकरकडे पाठवा',

  // MQTT
  'mqtt.saved': 'MQTT सेटिंग जतन झाली',

  // Dynamic DNS
  'svc.ddns': 'डायनॅमिक DNS',

  // Dynamic DNS
  'ddns.hint': 'या डिव्हाइसचा बदलणारा सार्वजनिक IP एका सार्वजनिक होस्ट नावाशी जोडून ठेवा. डिमन HTTPS द्वारे IP शोधतो आणि तुमच्या प्रदात्याकडे रेकॉर्ड बदलतो. होस्ट नाव आणि क्रेडेन्शियलसह सुरू करेपर्यंत थांबून राहतो.',

  // Dynamic DNS
  'ddns.publicIp': 'सार्वजनिक IP',

  // Dynamic DNS
  'ddns.lastUpdate': 'शेवटचे अपडेट',

  // Dynamic DNS
  'ddns.lastError': 'शेवटची त्रुटी',

  // Dynamic DNS
  'ddns.provider': 'प्रदाता',

  // Dynamic DNS
  'ddns.generic': 'dyndns2 (सर्वसाधारण: No-IP / Dynu / deSEC …)',

  // Dynamic DNS
  'ddns.hostname': 'होस्ट नाव',

  // Dynamic DNS
  'ddns.interval': 'कालावधी (s)',

  // Dynamic DNS
  'ddns.ipSource': 'IP चा स्रोत',

  // Dynamic DNS
  'ddns.echo': 'echo (HTTPS द्वारे IP शोध)',

  // Dynamic DNS
  'ddns.auto': 'प्रदाता आपोआप ओळखेल',

  // Dynamic DNS
  'ddns.server': 'अपडेट सर्व्हर',

  // Dynamic DNS
  'ddns.token': 'टोकन',

  // Dynamic DNS
  'ddns.domains': 'डोमेन (लेबल)',

  // Dynamic DNS
  'ddns.zone': 'झोन ID',

  // Dynamic DNS
  'ddns.apiToken': 'API टोकन',

  // Dynamic DNS
  'ddns.hostedZone': 'होस्टेड झोन ID',

  // Dynamic DNS
  'ddns.accessKey': 'ॲक्सेस की ID',

  // Dynamic DNS
  'ddns.secretKey': 'गुप्त ॲक्सेस की',

  // Dynamic DNS
  'ddns.enable': 'डायनॅमिक DNS सुरू करा',

  // Dynamic DNS
  'ddns.saved': 'DDNS सेटिंग जतन झाली',

  // Services
  'svc.ds': 'डेटा स्टोअर',
  'svc.net_router': 'नेटवर्क राउटर',
  'svc.openvpn_client': 'OpenVPN क्लायंट',
  'svc.lwm2m_client': 'LwM2M क्लायंट',
  'svc.lwm2m_server': 'LwM2M सर्व्हर',
  'svc.wifi_client': 'Wi-Fi क्लायंट',
  'svc.cellular': 'सेल्युलर मॉडेम',
  'svc.sensors': 'सेन्सर (I²C)',
  'svc.vehicle': 'वाहन (OBD-II)',
  'svc.container': 'कंटेनर',
  'svc.smsctl': 'SMS नियंत्रण',
  'svc.httpd': 'वेब सर्व्हर',

  // Services
  'svc.hint1': 'ओळी आपोआप येतात — जो डिमन',
  'svc.hint2': 'पाठवतो तो येथे दिसतो. रीस्टार्ट: ज्या डिमनमध्ये सुरू-बंद सोय आहे त्यांना बंद करून 2 s नंतर सुरू केले जाते; बाकींना systemd पुन्हा सुरू करते. ds-server स्वतःला पुन्हा सुरू करू शकत नाही. "सुरू" खाली “—” म्हणजे डिमनमध्ये ही सोय नाही.',
  'svc.restarted': 'पुन्हा सुरू झाले',

  // Services
  'svc.restart': 'रीस्टार्ट',
  'svc.noGate': 'हा डिमन सुरू-बंद करता येत नाही — रीस्टार्ट करा',
  'svc.cpuHint': 'एका CPU कोरची टक्केवारी; अनेक कोरवर 100% पेक्षा जास्त असू शकते',
  'svc.coresHint': 'कंटेनरसाठी उपलब्ध कोर',

  // Shared
  'common.requestFailed': 'विनंती अयशस्वी झाली',

  // Services
  'svc.title': 'सेवा व्यवस्थापन',

  // Services
  'svc.service': 'सेवा',

  // Services
  'svc.memory': 'मेमरी',

  // Services
  'svc.threads': 'थ्रेड',

  // Services
  'svc.uptime': 'चालू कालावधी',

  // Users
  'users.adminEsp': 'आधीपासून असलेल्या admin चा पासवर्ड बदलण्यासाठी <code>admin</code> लिहा.',

  // Users
  'users.adminLinux': 'आधीपासून असलेला <code>admin</code> येथे तयार किंवा हटवता येत नाही.',

  // Counts
  'count.user.one': '{n} वापरकर्ता',
  'count.user.many': '{n} वापरकर्ते',

  // Users
  'users.hint': 'विद्यमान आयडी दिल्यास त्या वापरकर्त्याचा पासवर्ड आणि ॲक्सेस बदलतो.',
  'users.add': 'जोडा / बदला',
  'common.noDevice': 'डिव्हाइसकडून उत्तर आले नाही.',

  // Users
  'users.saved': 'वापरकर्ता {id} जतन झाला',

  // Users
  'users.deleted': 'वापरकर्ता {id} हटवला',

  // Users
  'users.access': 'ॲक्सेस',

  // Users
  'common.retry': 'पुन्हा प्रयत्न करा',

  // Users
  'users.builtin': 'आधीपासूनचा',

  // Users
  'users.noAccess': 'वापरकर्ते व्यवस्थापनासाठी Admin ॲक्सेस आवश्यक आहे.',

  // Users
  'users.required': 'आयडी आणि पासवर्ड आवश्यक आहेत',

  // Users
  'users.saveFailed': 'वापरकर्ता जतन करता आला नाही',

  // Users
  'users.deleteFailed': 'हटवता आले नाही',

  // Logs
  'log.setTo': '{level} वर सेट केले',

  // Logs
  'log.level': 'लॉग पातळी',

  // Logs
  'log.entries': '{n} नोंदी',

  // Logs
  'log.keySet': '{key} {level} वर सेट केले',

  // Logs
  'log.inherited': 'वारसाने मिळालेले',

  // Logs
  'log.all': 'सर्व डिमन',

  // Logs
  'log.globalHelp': 'सामान्य डीफॉल्ट — डिमनची स्वतंत्र पातळी ठरलेली नसताना',

  // Logs
  'log.counter': 'काउंटर',

  // Logs
  'log.noCounters': 'अजून काउंटर नाहीत.',

  // Logs
  'log.output': 'आउटपुट',

  // Logs
  'log.export': 'एक्स्पोर्ट',

  // Logs
  'log.auto': 'आपोआप',

  // Logs
  'log.empty': 'अजून लॉग नाहीत...',

  // Logs
  'log.setFailed': 'लॉग पातळी सेट करता आली नाही',

  // Advanced
  'adv.rebootHint': 'डिव्हाइस आता पुन्हा सुरू करा. ते परत येईपर्यंत सेवा थोडा वेळ बंद राहतात; कॉन्फिगरेशन आणि क्रेडेन्शियल कायम राहतात.',

  // Advanced
  'adv.factoryWarn': '⚠ हे <b>जतन केलेले सर्व कॉन्फिगरेशन, क्रेडेन्शियल आणि नेटवर्क सेटिंग पुसून टाकते</b>, डिव्हाइस पहिल्यांदा सुरू होतानाच्या डीफॉल्टवर आणते आणि रीबूट करते. डिव्हाइस बहुधा नेटवर्कवरून निघून जाईल आणि कन्सोलवरून पुन्हा सेट करावे लागेल. <b>हे परत घेता येत नाही.</b>',

  // Advanced
  'adv.transferWarn': '⚠ हे <b>डिव्हाइस नव्या मालकाकडे सोपवते</b>: सध्याच्या ग्राहकाचे क्रेडेन्शियल आणि VPN विश्वास पुसते, क्लाउडशी बांधणी विसरते आणि पुन्हा सुरू केले जाण्याची वाट पाहते. <b>नेटवर्क सेटिंग (WiFi / सेल्युलर) कायम राहतात</b> म्हणजे नवा मालक याच UI मधून ते सुरू करू शकेल — हे फॅक्टरी रीसेट नाही. डिव्हाइस तुमच्या ताफ्यातून बाहेर पडते.',

  // Advanced
  'adv.needAdmin': 'या कृतींसाठी Admin ॲक्सेस आवश्यक आहे.',

  // Advanced
  'adv.typePre': 'खात्रीसाठी',
  'adv.typePost': 'टाइप करा:',
  'adv.understand': 'डिव्हाइस लगेच रीबूट होईल हे मला समजले आहे.',
  'adv.rebootButton': 'डिव्हाइस रीबूट करा',
  'adv.transferButton': 'डिव्हाइस हस्तांतरित करा',
  'adv.failed': 'अयशस्वी',

  // Advanced
  'adv.rebooting': 'रीबूटची विनंती पाठवली — डिव्हाइस पुन्हा सुरू होत आहे…',

  // Advanced
  'adv.rebootSent': 'विनंती पाठवली; डिव्हाइस आधीच रीबूट होत असेल.',

  // Advanced
  'adv.resetting': 'फॅक्टरी रीसेटची विनंती — डीफॉल्टवर आणून रीबूट होत आहे…',

  // Advanced
  'adv.resetSent': 'विनंती पाठवली; डिव्हाइस आधीच रीसेट होत असेल.',

  // Advanced
  'adv.transferring': 'हस्तांतरणाची विनंती — मालकाचे क्रेडेन्शियल पुसले जात आहेत; डिव्हाइस पुन्हा सुरू केले जाण्याची वाट पाहील.',

  // Advanced
  'adv.transferFailed': 'त्रुटी: हस्तांतरणाची विनंती अयशस्वी झाली.',

  // Firmware
  'fw2.choose': '<code>iot-esp32s3-&lt;version&gt;.tar</code> पॅकेज निवडा. नवे फर्मवेअर पुन्हा सुरू झाल्यावर चालते. 10 मिनिटांत त्याने एकही पान दिले नाही तर डिव्हाइस याच फर्मवेअरवर परत येते, म्हणून हे पान उघडे ठेवा.',

  // Firmware
  'fw2.updateBy': '{source} द्वारे अपडेट: {stage}',
  'fw2.received': '{total} पैकी {done} KB मिळाले',
  'fw2.written': '{n} KB फ्लॅशमध्ये लिहिले',
  'fw2.rolledBackAt': 'मागे घेतले ({when} रोजी इन्स्टॉल झाले होते)',

  // Firmware
  'fw2.update': 'अपडेट',

  // Firmware
  'fw2.needHttps': 'अपलोडसाठी HTTPS आवश्यक आहे.',

  // Firmware
  'fw2.adminOnly': 'फक्त admin अपडेट करू शकतो.',

  // Firmware
  'fw2.install': 'इन्स्टॉल करा',

  // Firmware
  'fw2.version': 'आवृत्ती',

  // Firmware
  'fw2.board': 'बोर्ड',

  // Firmware
  'fw2.runningSlot': 'चालू स्लॉट',

  // Firmware
  'fw2.otherSlot': 'दुसरा स्लॉट',

  // Firmware
  'fw2.empty': 'रिकामे',

  // Firmware
  'fw2.pending': 'अजून पुष्टी नाही',

  // Firmware
  'fw2.confirmed': 'पुष्टी झाली',

  // Firmware
  'fw2.rolledBack': 'मागे घेतले',

  // Firmware
  'fw2.uploading': 'अपलोड होत आहे…',

  // Firmware
  'fw2.installed': 'इन्स्टॉल झाले. डिव्हाइस पुन्हा सुरू होत आहे…',

  // Firmware
  'fw2.notBack': 'डिव्हाइस परत आले नाही. 10 मिनिटांत हे पान पुन्हा उघडा, नाहीतर ते जुन्या फर्मवेअरवर परत जाईल.',

  // System
  'sys.firmware': 'फर्मवेअर',
  'sys.web': 'वेब UI',
  'sys.system': 'सेटिंग आणि सिस्टम',
  'sys.free': 'वाटप न केलेले',
  'sys.flash': 'फ्लॅश',
  'sys.count': '{n} पार्टिशन',
  'sys.area': 'सिस्टम क्षेत्र',
  'sys.notKnown': 'माहीत नाही',
  'sys.running': 'चालू',
  'sys.previous': 'मागील',
  'sys.firmwareIn': 'फर्मवेअर {version} ({state})',
  'sys.webRunning': 'वेब UI (चालू)',
  'sys.webSpare': 'वेब UI (अतिरिक्त)',

  // System
  'sys.partitions': 'फ्लॅश पार्टिशन',

  // System
  'sys.used': 'वापरलेली जागा',

  // System
  'sys.partition': 'पार्टिशन',

  // System
  'sys.contents': 'मजकूर',

  // System
  'sys.size': 'आकार',

  // System
  'sys.usedCol': 'वापरलेले',

  // System
  'sys.usage': 'वापर',

  // System
  'sys.empty': 'रिकामा फर्मवेअर स्लॉट',

  // System
  'sys.nvs': 'Wi-Fi आणि सिस्टम डेटा',

  // System
  'sys.phy': 'रेडिओ कॅलिब्रेशन',

  // System
  'sys.otadata': 'कोणता फर्मवेअर स्लॉट बूट होतो',

  // System
  'sys.config': 'सेटिंग (दोन्ही स्लॉटसाठी सामायिक)',

  // Terminal
  'shell.hint': 'या डिव्हाइसचा शेल — <code>iot-httpd</code> सेवा वापरकर्ता म्हणून चालतो, <strong>root म्हणून नाही</strong> (म्हणून <code>ping</code>, पॅकेज इन्स्टॉल आणि <code>/etc</code> मध्ये लिहिण्याचा अधिकार नाही). फक्त Admin साठी; निष्क्रिय राहिल्यास किंवा पान सोडल्यास सत्र संपते.',

  // Terminal
  'shell.closed': 'बंद',
  'shell.connecting': 'जोडत आहे…',

  // Terminal
  'shell.new': 'नवीन सत्र',

  // HTTP
  'http.info': 'डिव्हाइसचे वेब UI / REST API <code>http.*</code> स्कीमावरून <code>iot-httpd</code> चालवतो. TLS पाथ आणि Auth ~2s मध्ये लागू होतात; <code>http.workers</code> साठी पुन्हा सुरू करावे लागते. <strong>Listen IP / Port / Scheme फक्त वाचण्यासाठी आहेत</strong> — डिव्हाइस कंटेनर ठरलेला पोर्ट उघडतो (आणि क्लाउड त्याच्या VPN प्रॉक्सीतून त्यावरच पोहोचतो); ते बदलल्यास UI पर्यंत पोहोच बंद होईल.',

  // HTTP
  'http.shellWarn': 'या डिव्हाइसवर रिमोट <strong>शेल</strong> — <code>iot-httpd</code> सेवा वापरकर्ता म्हणून चालतो (<strong>root नाही</strong>), तरीही तो रिमोट शेल आहे आणि येथील हल्ल्याचा सर्वात मोठा मार्ग आहे. फक्त Admin, निष्क्रिय राहिल्यास बंद. गरज नसल्यास बंद ठेवा. प्रत्येक उघडा टर्मिनल एक HTTP वर्कर धरून ठेवतो, म्हणून सुरू करण्यापूर्वी वर्कर थ्रेड ≥ 2 ठेवा (आणि पुन्हा सुरू करा).',

  // HTTP
  'http.tlsHint': '(https साठी आवश्यक)',
  'http.ca': 'CA बंडल (PEM)',
  'http.caHint': '(ऐच्छिक — mTLS सुरू करते)',
  'http.shell': 'रिमोट शेल',
  'http.shellPage': '(टर्मिनल पान)',

  // HTTP
  'http.authState': 'Auth {state}',

  // HTTP
  'http.shellState': 'रिमोट शेल {state}',

  // HTTP
  'http.on': 'सुरू',
  'http.off': 'बंद',

  // HTTP
  'http.title': 'HTTP सर्व्हर कॉन्फिगरेशन',

  // HTTP
  'http.listen': 'ऐकण्याचा पत्ता',

  // HTTP
  'http.portHelp': 'डिव्हाइसवर कंटेनर हे ठरवतो.',

  // HTTP
  'http.scheme': 'स्कीम',

  // HTTP
  'http.workers': 'वर्कर थ्रेड',

  // HTTP
  'http.workersHelp': '0 = त्याच थ्रेडमध्ये. बदलासाठी पुन्हा सुरू करावे लागेल.',

  // HTTP
  'http.cert': 'सर्टिफिकेट (PEM)',

  // HTTP
  'http.key': 'खाजगी की (PEM)',

  // HTTP
  'http.auth': 'प्रमाणीकरण सुरू करा',

  // HTTP
  'http.authHelp': 'बंद असल्यास सर्व /api/v1/* मार्ग सार्वजनिक असतात',

  // HTTP
  'http.enableShell': 'रिमोट शेल (टर्मिनल) सुरू करा',

  // HTTP
  'http.toggleFailed': 'बदलता आले नाही',

  // HTTP
  'http.saved': 'HTTP कॉन्फिगरेशन जतन झाले',

  // LwM2M
  'm2m.pushed': 'ही मूल्ये सुरू करताना बूटस्ट्रॅप सर्व्हर पाठवतो आणि ती फक्त वाचता येतात. बूटस्ट्रॅप सर्व्हर आणि PSK <strong>सुरक्षा</strong> टॅबवर सेट करा.',
  'm2m.securityTitle': 'LwM2M सुरक्षा (बूटस्ट्रॅप)',
  'm2m.serverTitle': 'LwM2M सर्व्हर (डिव्हाइस व्यवस्थापन)',
  'm2m.generating': 'तयार होत आहे…',
  'm2m.generate': 'BS PSK तयार करा',
  'm2m.saveCustom': 'कस्टम BS PSK जतन करा',

  // LwM2M
  'm2m.pskText': 'बूटस्ट्रॅप हँडशेकसाठी 32-बाइटची सामायिक की तयार करा, मग <strong>अनुक्रमांक</strong> आणि तयार झालेली की cloud-ui च्या प्रोव्हिजनिंग पानावर भरा. की जतन होते पण वाचता येत नाही, आणि येथे फक्त एकदाच दिसते.',

  // LwM2M
  'm2m.pskDev': 'BS PSK तयार करून जतन करण्यासाठी कमिशनिंग मोड (<code>iot.dev.mode</code>) सुरू करा.',

  // LwM2M
  'm2m.overrideHelp': 'बंद → ओळख sha256(endpoint) पासून बनते (डीफॉल्ट). सुरू → खाली दिलेली व्हेंडरची ओळख आणि की वापरली जाते. DM कॉन्फिगरेशन बदलत नाही.',

  // LwM2M
  'm2m.overrideNote': 'जतन केल्यावर सध्याचे बूटस्ट्रॅप DTLS सत्र बंद होते आणि क्लायंट या क्रेडेन्शियलने आपोआप नवीन सत्र तयार करतो.',

  // LwM2M
  'm2m.useCustom': 'कस्टम बूटस्ट्रॅप PSK वापरा (त्रयस्थ व्हेंडर)',

  // LwM2M
  'm2m.dmUri': 'DM सर्व्हर URI',

  // LwM2M
  'm2m.binding': 'बाइंडिंग मोड',

  // LwM2M
  'm2m.lifetime': 'कालावधी (s)',

  // LwM2M
  'm2m.serial': 'अनुक्रमांक',

  // LwM2M
  'm2m.serialPh': 'डिव्हाइसचा अनुक्रमांक लिहा',

  // LwM2M
  'm2m.serialSet': 'आधीच ठरलेला — फक्त वाचण्यासाठी. endpoint आणि BS PSK ओळख म्हणून वापरला जातो.',

  // LwM2M
  'm2m.serialPrinted': 'डिव्हाइसवर छापलेला आहे. endpoint आणि BS PSK ओळख म्हणून वापरला जातो.',

  // LwM2M
  'm2m.serialNeedDev': 'अनुक्रमांक भरण्यासाठी कमिशनिंग मोड (iot.dev.mode) सुरू करा',

  // LwM2M
  'm2m.bsUri': 'बूटस्ट्रॅप सर्व्हर URI',

  // LwM2M
  'm2m.bsFrom': 'डिव्हाइस कोठून बूटस्ट्रॅप होते',

  // LwM2M
  'm2m.bsNeedDev': 'बूटस्ट्रॅप URI भरण्यासाठी कमिशनिंग मोड सुरू करा',

  // LwM2M
  'm2m.pskTitle': 'बूटस्ट्रॅप PSK (कमिशनिंग)',

  // LwM2M
  'm2m.generated': 'तयार झालेली BS PSK (आता कॉपी करा)',

  // LwM2M
  'm2m.identity': 'BS PSK ओळख',

  // LwM2M
  'm2m.identityPh': 'व्हेंडरची बूटस्ट्रॅप ओळख',

  // LwM2M
  'm2m.identityHelp': 'DTLS PSK ओळख म्हणून जशीच्या तशी वापरली जाते',

  // LwM2M
  'm2m.keyHex': 'BS PSK की (hex)',

  // LwM2M
  'm2m.keyPh': 'hex, उदा. 64 अक्षरे — सध्याची ठेवण्यासाठी रिकामे सोडा',

  // LwM2M
  'm2m.keyHelp': 'फक्त लिहिण्यासाठी. रिकामे जतन केल्यास जुनी की कायम राहते.',

  // LwM2M
  'm2m.commSaved': 'कमिशनिंग जतन झाले',

  // LwM2M
  'm2m.pskDone': 'BS PSK तयार झाली — अनुक्रमांक आणि की cloud-ui प्रोव्हिजनिंगमध्ये भरा',

  // LwM2M
  'm2m.pskFailed': 'PSK जतन करता आली नाही',

  // LwM2M
  'm2m.needIdentity': 'बूटस्ट्रॅप PSK ओळख लिहा',

  // LwM2M
  'm2m.notHex': 'PSK की hex असावी (0-9, a-f)',

  // LwM2M
  'm2m.oddHex': 'PSK की ची hex लांबी सम असावी',

  // LwM2M
  'm2m.customOn': 'कस्टम बूटस्ट्रॅप PSK जतन झाली — DTLS पुन्हा स्थापित करण्यासाठी क्लायंट पुन्हा सुरू होत आहे',

  // LwM2M
  'm2m.customOff': 'कस्टम बूटस्ट्रॅप PSK बंद केली — क्लायंट पुन्हा सुरू होत आहे (काढलेली ओळख)',

  // Software
  'sw.switchHint': 'बदलल्यावर निवडलेली बँक पुढील बूटसाठी ठरते आणि डिव्हाइस रीबूट होते. {bootAttempts} प्रयत्नांनंतरही नवी बँक नीट सुरू झाली नाही, तर बूटलोडर आपोआप सध्याच्या बँकेवर परत येतो.',

  // Software
  'sw.switchWarn': 'डिव्हाइस लगेच रीबूट होते. निवडलेली बँक नीट सुरू झाली नाही तर ते आपोआप सध्याच्या बँकेवर परत येते — पण दोन्ही बाबतीत डिव्हाइस थोडा वेळ ऑफलाइन राहील.',

  // Software
  'sw.opkgHint': 'डिव्हाइसवर <code>opkg install</code> चालवते आणि बाधित डिमन पुन्हा सुरू करते. URL मध्ये <code>?sha256=</code> आणि <code>?version=</code> असू शकतात.',

  // Software
  'sw.drop': '<code>.ipk</code> / <code>.tar.gz</code> / <code>.raucb</code> येथे ओढून सोडा, किंवा निवडण्यासाठी क्लिक करा',

  // Software
  'sw.chunks': 'डिव्हाइसवर तुकड्यांमध्ये अपलोड होऊन तेथेच इन्स्टॉल होते: <code>.ipk</code>/<code>.tar.gz</code> <code>opkg</code> ने, <code>.raucb</code> <code>rauc</code> ने (A/B इमेज — RAUC असलेली इमेज आवश्यक).',

  // Software
  'sw.installing': 'अपलोड झाले — {name} इन्स्टॉल होत आहे…',

  // Software
  'sw.rebootInto': 'या बँकेत रीबूट करा',
  'sw.versionLower': 'आवृत्ती {version}',
  'sw.runningBank': 'चालू बँक',
  'sw.abImage': '(A/B इमेज)',
  'sw.banks': 'A/B बँका',
  'sw.dualBank': '(दोन बँकांची इमेज)',
  'sw.unconfirmed': 'पुष्टी नाही',
  'sw.standby': 'तयार',
  'sw.switch': 'बदला आणि रीबूट करा',
  'sw.uploadingFile': '{name} अपलोड होत आहे — {pct}%…',
  'sw.applying': 'लागू होत आहे…',
  'sw.apply': 'लागू करा',
  'sw.idle': 'निष्क्रिय',
  'sw.downloading': 'डाउनलोड होत आहे',
  'sw.downloaded': 'डाउनलोड झाले',
  'sw.updating': 'अपडेट होत आहे',
  'sw.success': 'यशस्वी',
  'sw.integrity': 'अखंडता त्रुटी',
  'sw.uri': 'URI त्रुटी',
  'sw.install': 'इन्स्टॉल त्रुटी',
  'sw.skipped': 'वगळले',
  'sw.errorN': 'त्रुटी {n}',

  // Software
  'sw.title': 'सॉफ्टवेअर अपडेट',

  // Software
  'sw.installedVersion': 'इन्स्टॉल केलेली आवृत्ती',

  // Software
  'sw.package': 'पॅकेज',

  // Software
  'sw.download': 'डाउनलोड',

  // Software
  'sw.downloadingDots': 'डाउनलोड होत आहे…',

  // Software
  'sw.result': 'निकाल',

  // Software
  'sw.bank': 'बँक',

  // Software
  'sw.status': 'स्थिती',

  // Software
  'sw.current': 'सध्याची',

  // Software
  'sw.switchTitle': 'बँक बदलून रीबूट करायचे?',

  // Software
  'sw.rebooting': 'रीबूट होत आहे…',

  // Software
  'sw.applyTitle': 'पॅकेज लागू करा (.ipk URL)',

  // Software
  'sw.packageUrl': 'पॅकेज URL',

  // Software
  'sw.orDrop': 'किंवा पॅकेज येथे सोडा',

  // Software
  'sw.noAccess': 'सॉफ्टवेअर अपडेटसाठी Admin ॲक्सेस आवश्यक आहे.',

  // Software
  'sw.switchRequested': 'बँक बदलण्याची विनंती — डिव्हाइस रीबूट होत आहे…',

  // Software
  'sw.switchFailed': 'बँक बदलता आली नाही',

  // Software
  'sw.urlRequired': 'पॅकेज URL आवश्यक आहे',

  // Software
  'sw.started': 'अपडेट सुरू झाले',

  // Software
  'sw.updateFailed': 'अपडेट अयशस्वी झाले',

  // Software
  'sw.pick': '.ipk, .tar, .tar.gz, .tgz किंवा .raucb फाइल निवडा',

  // Software
  'sw.uploadFailed': 'अपलोड अयशस्वी झाले',

  // Containers
  'ct.hint': 'या डिव्हाइसच्या आर्किटेक्चरसाठी (linux/arm64) OCI/Docker रजिस्ट्रीतून वर दिलेल्या नावाच्या नव्या कंटेनरमध्ये इमेज आणते, मग त्याच्या ओळीतून <strong>चालवा</strong>. <strong>Host</strong> नेटवर्किंग डिव्हाइसचा IP वापरते; <strong>Bridge</strong> प्रत्येक कंटेनरला स्वतःचा IP देते (<code>10.88.0.2</code>, <code>.3</code>, …). क्रेडेन्शियल फक्त एकदा पाठवले जातात, परत वाचले जात नाहीत.',

  // Counts
  'count.container.one': '{n} कंटेनर',
  'count.container.many': '{n} कंटेनर',

  // Containers
  'ct.pullingPct': 'आणत आहे {pct}%',
  'ct.pulling': 'आणत आहे…',
  'ct.pull': 'आणा',
  'ct.limit': 'मर्यादा {n}',
  'ct.noLimit': 'मर्यादा नाही',
  'ct.override': '(बदलण्यासाठी)',
  'ct.regUser': 'रजिस्ट्री युजर',
  'ct.regPass': 'रजिस्ट्री पासवर्ड',
  'ct.orBlank': 'किंवा रिकामे',
  'ct.noOutput': '(कन्सोल आउटपुट नाही)',

  // Containers
  'ct.fetching': '{name} चे लॉग आणत आहे…',

  // Containers
  'ct.refreshing': 'लॉग ताजे होत आहेत…',

  // Containers
  'ct.pullingAs': '{image} {name} म्हणून आणत आहे…',

  // Containers
  'ct.starting': '{name} सुरू होत आहे…',

  // Containers
  'ct.stopFirst': '{name} थांबत आहे — थांबल्यावर पुन्हा काढा',

  // Containers
  'ct.stopping': '{name} थांबत आहे…',

  // Containers
  'ct.removing': '{name} काढत आहे…',

  // Containers
  'ct.actionFailed': '{action} अयशस्वी झाले',

  // Containers
  'ct.image': 'इमेज',

  // Containers
  'ct.net': 'नेट',

  // Containers
  'ct.mem': 'मेमरी',

  // Containers
  'ct.run': 'चालवा',

  // Containers
  'ct.stop': 'थांबवा',

  // Containers
  'ct.empty': 'अजून कंटेनर नाहीत — तयार करण्यासाठी खालून इमेज आणा.',

  // Containers
  'ct.add': 'कंटेनर जोडा',

  // Containers
  'ct.imageRef': 'इमेजचा पत्ता',

  // Containers
  'ct.network': 'नेटवर्क',

  // Containers
  'ct.host': 'Host (डिव्हाइसचा सामायिक IP)',

  // Containers
  'ct.bridge': 'Bridge (स्वतःचा IP)',

  // Containers
  'ct.memLimit': 'मेमरी मर्यादा',

  // Containers
  'ct.close': 'बंद करा',

  // Containers
  'ct.noAccess': 'कंटेनर व्यवस्थापनासाठी Admin ॲक्सेस आवश्यक आहे.',

  // Containers
  'ct.nameRequired': 'कंटेनरचे नाव आवश्यक आहे',

  // Containers
  'ct.refRequired': 'इमेजचा पत्ता आवश्यक आहे',

  // Containers
  'ct.pullFailed': 'इमेज आणता आली नाही',

  // Routes
  'rt.routerState': 'राउटरची स्थिती',

  // Routes
  'rt.table': 'राउटिंग तक्ता',

  // Routes
  'rt.ifaces': 'इंटरफेस',

  // Logs
  'log.diag': 'निदान माहिती',

  // Containers
  'ct.entrypoint': 'एंट्रीपॉइंट',

  // Port forward
  'pf.client': '(LwM2M क्लायंट)',
};
