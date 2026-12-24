# 17. Reaching the device by name (mDNS)

The device answers multicast DNS, so `http://<name>.local/` opens the UI with no
setup on the computer or phone.

## The name

| `iot.hostname` | Name |
|---|---|
| empty (default) | `iot-<serial>.local`, such as `iot-esp32-devkit-01.local`; with no serial, `iot-<last 3 MAC bytes>.local` |
| `kitchen` | `kitchen.local` |

`iot.hostname` (engineer) is 1 to 63 of `a-z`, `0-9` and `-`, not starting or
ending with `-`. A change applies within a few seconds: the old name is
withdrawn and the new one announced. It does not change `iot.serial`, which is
what the cloud knows the device by.
An admin sets it on the LAN page, under Device Name.

**Two devices must not get the same name.** The device does not check whether a
name is taken, so both would answer.

## What is answered

- `A` for the name, with the address of the interface the asker is on.
- `AAAA`, and any other type, with a record saying only `A` exists, so the asker
  does not wait.
- `_http._tcp`, and `_https._tcp` when `http.secure` is on, with the configured
  ports.
- A plain DNS query (not from port 5353) with a plain reply to its sender.

## Where

`http.access` (03) applies. With `lan` and router mode on, only the access
point's clients are answered; from the home network the name does not resolve.

UDP 5353 cannot be dropped by a firewall rule.

## Checking it

The device log (the Logs page, and the serial console) shows each announcement
and each query answered, with the records sent; an identical repeat is left out,
and a line is cut at 200 characters.
Queries it has nothing for go to the console only.

```
mdns: announce on 10.20.0.1: A iot-x.local 10.20.0.1, ...
mdns: goodbye on 10.20.0.1: A iot-x.local 10.20.0.1, ...
mdns: 10.20.0.2 asked A iot-x.local; sent to all: A iot-x.local 10.20.0.1, ...
```

| In the line | Meaning |
|---|---|
| `announce` | the records, sent unasked at start and after a change |
| `goodbye` | the old records withdrawn: the name, a port or an address changed |
| `sent to all` | the usual multicast reply |
| `sent to it` | a plain DNS lookup, answered to the asker alone |

On the console only:

```
mdns: 10.20.0.2 asked PTR _ipp._tcp.local; nothing of ours
mdns: 192.168.1.5 asked A iot-x.local; not from a network we serve
```

The second is what `http.access` = `lan` gives an asker on the home network.

Because of the 200-character cut, a long line, such as an announcement or a
service reply, does not show every record.

## Code

`core/mdns` is the responder, adapted from naushada/esp-p2p-phone and tested on
the host; `ports/posix/mdns_server` is its socket, run from the web task on the
board. In the Linux emulation a name change needs a restart.
