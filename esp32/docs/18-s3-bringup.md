# 18. Bring-up on the ESP32-S3

First run on a real ESP32-S3, 2026-12-29, firmware 0.2.0 from `main`
(`cdfe5fd3`), ESP-IDF 5.4.

## The board

| | |
|---|---|
| chip | ESP32-S3 (QFN56) rev v0.2, 240 MHz |
| flash | 16 MB, quad (the build still uses the 4 MB layout) |
| PSRAM | 8 MB octal (AP), started at 40 MHz; memory test passed |
| USB | CH343 serial bridge (`/dev/cu.usbmodem*` on macOS) |

This is an N16R8, so `sdkconfig.defaults.esp32s3` fits it unchanged.

## Steps

The board arrived with an Arduino firmware, so the whole flash was saved first.

```
esptool --port <port> flash-id
esptool --port <port> --baud 921600 read-flash 0x0 0x1000000 esp32/dist/backup/<name>.bin
esp32/build.sh esp32 esp32s3
esp32/flash.sh esp32s3 erase      # erases everything, then flashes "full"
```

Then: join the setup access point (name and password are on the serial
console), sign in at `http://192.168.4.1/` and save the home network.

The boot log of a start with a saved network and HTTPS on is in
[verification/s3-bringup/boot.log](verification/s3-bringup/boot.log), with
names, addresses and the password removed.

## Results

| Check | Result |
|---|---|
| Boot, PSRAM | ok; 8.67 MB free heap at start |
| Setup access point, UI | ok |
| Joins a saved 2.4 GHz network | ok |
| mDNS name, from macOS on the home network | ok |
| HTTPS (16), plain port redirects | ok |
| Image size | 1,523,664 bytes; 49,200 free in the 1.5 MB app partition (1,528,784 with the #611 fix) |

## HTTPS measurements

Taken from a Mac on the home network, with the board's signal at about
-84 dBm (weak). Router mode off.

| Open HTTPS sessions | Free heap, bytes |
|---|---|
| 0 (plain HTTP, before HTTPS was on) | 8,549,460 |
| 1 | 8,523,520 |
| 2 | 8,499,760 |
| 3 | 8,475,840 |
| 4 | 8,450,300 |
| 5 | 8,427,976 |
| 6 | 8,404,036 |
| 7 | 8,379,944 |
| 8 | 8,356,496 |

| Measure | Result |
|---|---|
| Heap per open session | about 24 KB |
| Lowest free heap seen | 8,340,196 bytes |
| Heap after all sessions closed | 8,520,784 bytes: returned |
| Full handshake | 0.49 to 0.61 s in 5 of 6; one took 4.2 s |
| Resumed handshake | 40 to 224 ms in 5 of 6; one took 0.9 s |
| `main.js` download (431 KB) | 3.1 s |

Not measured: the internal RAM low-water mark. `heap.free` and `heap.min`
include PSRAM.

**Failures.** 4 of 14 attempts to hold several sessions at once failed: two
connections closed by the device, one handshake timed out, one reply was not
JSON. Each session count succeeded in another attempt. The device log showed
nothing about them. The weak signal is a likely cause but was not tested.

## Found

- Chrome refused the HTTPS certificate with no way past: its extensions field
  was empty (#611). Fixed; the certificate now also carries the device's names
  (16). The measurements above were taken with the old certificate, by a client
  that did not check it.
- With no network saved or built in, the Wi-Fi driver logs `Haven't to connect
  to a suitable AP now!` about every 107 ms (#610). Not calling
  `esp_wifi_connect()` in that state did not stop it.
- The default access point name uses the access point's MAC address and the
  default host name the station's, so they differ by one.
- The UI reports "WiFi disconnected" until a network is saved: it means the
  uplink, not the access point the browser is on.
