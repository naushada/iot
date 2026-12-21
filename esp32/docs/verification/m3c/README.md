# M3c evidence: ESP32 DevKit bootstraps and registers over DTLS-PSK

Recorded 2026-12-21. Device: ESP32-D0WD-V3 DevKit (4 MB), firmware built from
this tree with `esp32/build.sh esp32 esp32`, on Wi-Fi at 192.168.1.11. Cloud:
`esp32/test/cloud/board.sh start 192.168.1.10` (the same server binaries as
production, in podman on a Mac). The board was rebooted with the capture
already running, so the whole bootstrap and registration are in the file.

## Files

| File | What |
|---|---|
| `m3c-boot.pcap` | tcpdump of UDP 5683 and 5684 on the cloud side (`-i any`). Source address `10.88.0.153` is the cloud container; the board is `192.168.1.11`. |
| `decode.sh` | Decrypts it with the two keys below, writes the two `decoded-*.txt`. |
| `decoded-bootstrap.txt` | Bootstrap session (5684), decrypted. |
| `decoded-dm.txt` | Device-management session (5683), decrypted. |
| `device-log.txt` | The device's own Logs page for the same boot. |
| `bs-server.log`, `dm-server.log` | The two cloud servers' logs. |

## Keys (TEST VALUES ONLY; fixed in `board.sh`, never used on a real device)

| Session | Port | PSK identity | PSK (hex, 16 bytes) | Cipher |
|---|---|---|---|---|
| Bootstrap | UDP 5684 | `e38ea42a8ddd0cebc03a2de8b728132a` (`sha256(serial)` truncated) | `000102030405060708090a0b0c0d0e0f` | `TLS_PSK_WITH_AES_128_CCM_8` |
| Device management | UDP 5683 | `espESP32-DEVKIT-01@cloud.local` | `f0e0d0c0b0a090807060504030201000` | same |

The DM key reaches the device inside the bootstrap session (written to the
security object, `/0/1`), so the bootstrap key alone opens only the first half.

## Reading it in Wireshark

Preferences, Protocols, DTLS: set **Pre-Shared Key** (`dtls.psk`) to one key
at a time. Wireshark takes one key, so the bootstrap and DM sessions need two
passes. Then Analyze, Decode As: UDP port 5683 as DTLS (5684 is DTLS already),
and DTLS port 5683 as CoAP. From the command line, `./decode.sh` does the same.

## What the capture shows

Bootstrap (5684): HelloVerifyRequest cookie, ClientHello, ServerHello with
`TLS_PSK_WITH_AES_128_CCM_8`, Finished both ways; then
`POST /bs?ep=ESP32-DEVKIT-01` (2.04), the server writes `/0/0`, `/0/1`,
`/1/101` (the DM account and lifetime), the device acknowledges each (2.04) and
answers `POST /bs` (Bootstrap-Finish); close notify.

DM (5683): a second handshake with the DM key (about 12 ms after the first
session closed), then `POST /rd?ep=ESP32-DEVKIT-01&lt=300&lwm2m=1.1&b=U`,
answered `2.01 Created`. About 7 s later the server reads the device:
`/3/0/3` (firmware version) and `/4/0/4` return `2.05`; `/3/0/0`, `/6/*` and
`/33000/*` return `4.04`, because the ESP32 build has not implemented those
objects yet. At 20 s the device sends an empty CON (keep-alive) and the server
resets it, as the protocol expects.

## Observations to act on

- The very first bootstrap attempt after a boot fails ("no DTLS session with
  the bootstrap server") and the retry a few seconds later works, every boot.
  It is not the missing Wi-Fi address: the client is now held back until the
  interface is connected and it still happens. This capture has no packet from
  the board before the second attempt, so the first one never reached the cloud
  (suspect the first UDP packets through the podman port forward, or the first
  ARP). Open item; harmless today because of the retry.
- Several server-to-device packets appear twice (the server retransmits before
  the device's ACK arrives over Wi-Fi). Harmless; the device answers once.
