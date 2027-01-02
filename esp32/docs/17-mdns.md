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
An admin sets it on the LAN page, under Device Name. A page opened by the old
`.local` name then moves to the new one, where you sign in again.

**Two devices must not get the same name.** The device does not check whether a
name is taken, so both would answer.

## How it travels

There is no server. `224.0.0.251`, UDP port 5353, is a multicast group: the
device and whoever asks both send to it, every listener on the network gets the
packet, and each keeps its own short-lived copy. Routers do not forward it, so a
name resolves only on the device's own network.

## Who knows a name

`.local` is reserved for mDNS (RFC 6762): a Mac or phone asks the multicast
group for any name ending in it, and uses ordinary DNS for every other name.

Nothing holds a central table. The device runs a small mDNS responder: it has
joined the group and answers for its own name only, neither relaying nor storing
anyone else's records.

```
Mac  --> group:  who is kitchen.local?      (every listener hears it)
device --> :     kitchen.local is <address>  (only the owner answers)
Mac keeps the answer for the record's lifetime, then asks again when needed
```

So if the device is off, nobody answers for it. A listener learns a name by:

1. asking for it, as when `http://kitchen.local/` is typed;
2. hearing the announcement the device sends at start and after a change;
3. asking who offers `_http._tcp`, which finds a device whose name is unknown.

A goodbye (lifetime 0) tells listeners to forget a name the device is dropping.

Only name to address is supported. The device publishes no reverse record, so
asking for the name of its address gets no answer.

## Records

For a device named `kitchen`:

| Name | Type | Value | Lifetime |
|---|---|---|---|
| `kitchen.local` | A | the address on the asker's interface | 120 s |
| `kitchen.local` | NSEC | only an A record exists | 120 s |
| `_http._tcp.local` | PTR | `kitchen._http._tcp.local` | 4500 s |
| `kitchen._http._tcp.local` | SRV | the web port, on `kitchen.local` | 120 s |
| `kitchen._http._tcp.local` | TXT | `path=/` | 4500 s |

With `http.secure` on there are the same PTR, SRV and TXT for `_https._tcp`.
A plain DNS query gets lifetimes of at most 10 s. A goodbye has a lifetime of 0.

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
With `wan` it is the other way round, while there is an uplink.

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

To see the records in full, from a Mac or Linux machine on the same network:

```
dig +noall +answer +additional -p 5353 @224.0.0.251 kitchen.local A
dig +noall +answer +additional -p 5353 @224.0.0.251 _http._tcp.local PTR
dns-sd -B _http._tcp                      # macOS; Ctrl-C to stop
avahi-browse -rt _http._tcp               # Linux, with avahi-utils
sudo tcpdump -i en0 -n -vvv -s0 udp port 5353 and host <device-ip>
```

`dig` shows the shortened lifetime of a plain DNS query; `tcpdump` shows what is
sent to the group.

## Code

`core/mdns` is the responder, adapted from naushada/esp-p2p-phone and tested on
the host; `ports/posix/mdns_server` is its socket, run from the web task on the
board. In the Linux emulation a name change needs a restart.
