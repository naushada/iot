# Consolidated IoT Gateway — Design Decision Record

**Status:** decisions taken, capture may start
**Date:** 2026-07-26
**Closes:** the 7 open items, 2 `[VERIFY]`s and 9 `[CALC]`s in [`hw-schematics-consolidated-gateway.md`](./hw-schematics-consolidated-gateway.md)
**BOM:** [`hw-bom-consolidated-gateway.csv`](./hw-bom-consolidated-gateway.csv) — updated to match every decision below

---

## 0. Decision summary

| # | Item | Decision | Cost delta |
|---|---|---|---|
| — | **SoM** | **Toradex Verdin AM62** | baseline |
| 1 | Load dump | **Design to ISO 7637-2 pulse 5b (suppressed).** Add LT4363-2 surge stopper clamping to 32 V. Unsuppressed 5a declared out of scope. | +$2.40 |
| 2 | CAN isolation | **Non-isolated TCAN1051HGV.** No ISO1042, no split ground. | $0 |
| 3 | WiFi VIO | **1.8 V — forced, not chosen.** SDIO 3.0 has no 3.3 V signalling mode. Module = u-blox MAYA-W2. | $0 |
| 4 | SoM 3.3 V budget | **Fit U4 unconditionally.** Do not depend on the SoM PMIC. | +$1.80 |
| 5 | SE050 / LP5024 addresses | **0x48 and 0x28 confirmed.** No collisions. Strap every address pin physically. | $0 |
| 6 | Light-pipe pitch | **2.54 mm, 10 positions, single moulded array.** | −$0.60 |
| 7 | All `[CALC]` values | **Computed below.** Three of the doc's placeholder values were wrong. | $0 |

Net BOM delta: **+$3.60**.

---

## Decision 0 — SoM: Toradex Verdin AM62

This gates everything else, so it goes first.

**Chosen: Verdin AM62.** Rejected: Variscite VAR-SOM-MX93, SMARC 2.1.

The deciding argument is the same one the doc already accepted for the modem: **one carrier, several modules, no respin.** The Verdin connector is a published standard with a pin-compatible family — Verdin AM62 today, Verdin iMX8M Plus if the product ever needs the NPU or a second GbE. That is exactly the Quectel-LCC-common-footprint logic applied to the SoM, and it is worth more than any spec difference between AM62 and i.MX 93.

Against the alternatives:

- **VAR-SOM-MX93** — technically fine, but Variscite's connector is a single-vendor pinout. A supply problem becomes a carrier respin.
- **SMARC 2.1** — genuinely multi-vendor and the better choice for a high-mix industrial box. Rejected here on size and cost: a 314-pin MXM edge connector and SMARC-class module pricing are wrong for a consolidated gateway whose brief is minimum component count.

AM62 satisfies the Sheet 3 requirements directly: native **MCAN** (Sheet 3 requires a native controller, no SPI part), RGMII, USB 2.0 OTG, SDIO. TI's 10-year longevity programme and mainline kernel support both hold.

> **Consequence for capture:** SDIO1 must land on a **1.8 V** Verdin bank — see Decision 3. Confirm the bank assignment against the Verdin pinout, per the standing rule that pin numbers come from the vendor.

---

## Decision 1 — Load dump: design to pulse 5b, add a surge stopper

### First, a correction to the source document

Sheet 1 states pulse 5a is *"up to 87 V on a 24 V system"*. **That is the 12 V figure.** ISO 7637-2 pulse 5a is:

| System | Us (unsuppressed 5a) | Ri | td |
|---|---|---|---|
| 12 V | 65–87 V | 0.5–4 Ω | 40–400 ms |
| **24 V** | **123–174 V** | 1–8 Ω | 40–400 ms |

So the real exposure is nearly **twice** what the doc assumed, and the doc's proposed fix — "raise the buck to a 100 V part" — would not survive it either.

### The decision

**Design to pulse 5b (centrally suppressed load dump, clamped ≤ 58 V) and to all the fast pulses (1, 2a, 3a, 3b). Declare unsuppressed 5a out of scope.**

This is what the industry actually does and it is defensible: every vehicle built in the last two decades has centralised load-dump suppression at the alternator, and OEM component specs are written against 5b for that reason. Designing for unsuppressed 174 V means a 200 V front end — a bigger FET, a bigger inductor, a 200 V controller — for a fault mode that requires the vehicle's own alternator clamp to have already failed. That trade is not worth it for this product.

What that buys, concretely:

```
 J1 (9–36 V) ──[F1 3 A]──┬── C2 1 µF/100 V ──┐
                         │                    │
                    D1 SMCJ40CA          U16 LT4363-2  ──► Q2 (SOA-rated N-FET)
                    (fast pulses,        (slow surge,          │
                     clamps ≤ 64.5 V)     clamps to 32 V)      │
                         │                                     ▼
                        GND ─────────────────────────────► VIN_PROT (≤ 32 V always)
                                                               │
                                                        C1 100 µF/63 V
```

The two protection elements divide the work by **timescale**, which is the point:

- **D1 (SMCJ40CA)** handles the nanosecond–microsecond pulses (3a/3b, ESD). It clamps to 64.5 V, which is inside the LT4363's 100 V rating — so the TVS protects the surge stopper, not just the load.
- **U16 (LT4363-2)** handles the 40–400 ms pulse 5b by holding Q2 in linear mode and regulating VIN_PROT to 32 V.

Because VIN_PROT never exceeds 32 V, **the 36 V downstream parts stay**. U2 (LM73605-Q1) and U3 (LMR33630) are unchanged. That is the whole reason to spend $2 here rather than re-architecting the rails.

**Move C1 downstream of the clamp** (it only ever sees 32 V, so 63 V rating is a clean 2×); C2 stays upstream at 100 V.

> ⚠️ **The one thing that must be checked at capture: Q2's SOA.** During 5b the FET holds 58 − 32 = 26 V at 1.7 A ≈ **44 W for up to 400 ms ≈ 18 J**. Pick a 100 V D2PAK with a published 400 ms SOA curve covering 26 V / 1.7 A. This is not a datasheet-headline check — read the curve.

---

## Decision 2 — CAN: non-isolated TCAN1051HGV

**Do not fit ISO1042. No isolated supply, no split ground plane.**

The doc frames this correctly — the risk is a ground offset between the vehicle and the gateway — but the premise does not apply to this product. **This gateway is powered from the vehicle** (Sheet 1: 9–36 V vehicle supply). It shares the battery negative with every node on the CAN bus. There is no isolation barrier to defend because there are not two grounds.

The residual risk is harness IR drop: the gateway may tap power at the fuse box while the DLC grounds elsewhere, and starter or glow-plug current can put a few volts between those points. **CAN's ±12 V common-mode range covers this by design**, and the TCAN1051HGV adds 58 V bus-fault protection on top.

The cost of isolating anyway is not the $3:

- an isolated 5 V supply (transformer driver + transformer) — one more sheet, one more switcher near the RF section;
- and **a split ground plane**, which Sheet 11 rule 6 explicitly ties to this decision. That single change compromises the continuous reference plane that the WiFi, LTE, GNSS, USB HS, RGMII and SDIO all depend on. Trading a solid ground for isolation you do not need is a bad deal on a board this dense.

**Fit U9 (PESD1CAN) and the split 60 Ω/4.7 nF termination as drawn.** These are the parts that actually earn their place.

> **Revisit if and only if** the product is ever offered in a mains-powered or fixed-install variant that reads a vehicle bus. That is a different board.

---

## Decision 3 — WiFi VIO: 1.8 V, and it is not a choice

**Module: u-blox MAYA-W2 (NXP IW612). VIO = 1.8 V. VBAT/VDD = 3.3 V.**

The doc treats VIO as a per-module lookup. It is not — it follows from the interface:

> **SDIO 3.0's high-speed modes (SDR50, SDR104) are defined only at 1.8 V signalling.** There is no 3.3 V SDR104. Specifying "SDIO 3.0" on Sheet 5 already decided VIO, three sheets earlier.

So **Sheet 5 is wrong where it shows `VIO ◄── P3V3`.** Corrections that follow:

| Sheet 5 item | Was | Is |
|---|---|---|
| M1 VIO | P3V3 | **P1V8** |
| SDIO CMD + D0..D3 pull-ups (10 kΩ) | to P3V3 | **to P1V8** |
| `WL_EN` / `BT_EN` levels | 3.3 V | **1.8 V** (VIO-referenced) |
| SoM SDIO1 bank | unassigned | **must be a 1.8 V Verdin bank** |
| M1 VBAT/VDD | P3V3 | **P3V3** (unchanged) |

Source **P1V8 from the Verdin module's 1.8 V output** — VIO draws only tens of mA, well inside what the SoM exports. No new regulator.

Module choice itself: MAYA-W2 over the alternates on lifecycle. u-blox publishes long-term availability and industrial temp; the AzureWave MT7921 part the doc lists as a cost-down has, as the doc itself notes, a consumer lifecycle — wrong for a product that ships OTA updates for years. SDIO also routes far more easily than PCIe on this stackup. Keep the Sona IF573 as the qualified second source.

**Keep both antennas** (J3/J4) — the doc's 2×2 STA-uplink reasoning is right and unaffected.

---

## Decision 4 — 3.3 V rail: fit U4 unconditionally

**Populate U4 (TPS62913). Do not connect any SoM PMIC 3.3 V output to P3V3.**

The doc leaves this conditional on a datasheet answer. Make it unconditional, for two reasons:

1. **Neither candidate SoM has 1.5 A of spare 3.3 V.** The PMIC is sized for the SoC core, DDR and eMMC; external budgets on these modules are in the low hundreds of mA. Designing the board to depend on headroom that probably is not there is a schedule risk paid in a respin.
2. **It decouples the board from the SoM.** U4 costs $1.80 with its inductor. Keeping the 3.3 V rail board-owned means a later SoM change cannot invalidate the power tree.

Explicitly **do not** provide a "0 Ω link to the SoM 3V3 instead" option. Two possible sources on one rail is how you get an unpopulated-option board that back-feeds a PMIC through a body diode.

TPS62913's low-noise/low-ripple spec is the right pick here — P3V3 feeds the WiFi module and the sensor analogue front ends.

### Consequence: the 5 V load drops, and U3 moves

Fitting U4 makes the 5 V budget worth recomputing, and doing so exposes a better topology.

**Move U3 (3.8 V modem buck) off P5V0 and onto VIN_PROT.** The doc cascades VIN → 5 V → 3.8 V. Feeding U3 directly from VIN_PROT is better on three counts:

- **Efficiency** — one conversion at ~90 % instead of two at ~88 % × ~90 % ≈ 79 %.
- **Isolation of the burst** — it takes the modem's 2 A / 577 µs transient off the 5 V rail entirely, so it can no longer modulate the SoM's supply. This is the real win.
- **Headroom** — at 5 V in / 3.8 V out the duty cycle is 76 %, and it climbs toward 95 % whenever P5V0 dips. From VIN_PROT it is 11–76 %, nowhere near the limit.

U3 is an LMR33630 — a **36 V** part. The doc's own component choice was already sized for direct-from-VIN operation; only the wiring lagged.

Resulting P5V0 load: SoM 0.7 A + U4 input 1.1 A + CAN 0.1 A = **1.9 A**. Keep the 5 A LM73605-Q1 anyway — the margin is cheap and the rail now has room for whatever gets added later.

---

## Decision 5 — I²C addresses: both confirmed

| Device | Address | Basis |
|---|---|---|
| U14 SE050 | **0x48** | NXP default. Confirmed. |
| U15 LP5024 | **0x28** | Base address with ADDR0 = ADDR1 = GND. The LP5024 spans 0x28–0x2B across its two strap pins; 0x28 is the both-low case. Confirmed. |

Full bus map — **0x76, 0x68, 0x44, 0x52, 0x48, 0x28 — no collisions.**

The real finding is not the two addresses, it is that **four of the six devices have selectable addresses** and the doc does not say how they are strapped:

| Device | Address pin | Strap to | Alternate if wrong |
|---|---|---|---|
| U10 BME680/688 | SDO | **GND** | 0x77 |
| U11 BMI160/270 | SDO | **GND** | 0x69 |
| U12 OPT3001 | ADDR | **GND** | 0x45 / 0x46 / 0x47 |
| U15 LP5024 | ADDR0, ADDR1 | **GND, GND** | 0x29 / 0x2A / 0x2B |
| U13 RV-3028-C7 | — | fixed | — |
| U14 SE050 | — | fixed | — |

**Every one of those pins gets a physical 0 Ω to GND.** Not a net-tie, not an internal pull-down — a resistor, so the address can be moved on the bench. This is the same rule Sheet 3 already applies to the SoC boot straps.

---

## Decision 6 — Light pipes: 2.54 mm, 10 positions, one moulded array

### First, a count correction

Sheet 9 is headed *"11 LEDs, 14 channels"*. The channel count is right; **the LED count is 10**:

| LED | Channels |
|---|---|
| LED1 SYS (RGB) | OUT0/1/2 |
| LED2 ETH, LED3 WIFI, LED4 CELL | OUT3, OUT4, OUT5 |
| LED5 CLOUD (RGB) | OUT6/7/8 |
| LED6 AP | OUT9 |
| LED7–LED10 signal bar | OUT10–13 |
| **10 LEDs** | **14 channels** |

(I repeated the doc's "11" in the first BOM pass. It is 10. The BOM is corrected.)

### The decision

**10 positions on a 2.54 mm pitch, as a single moulded light-pipe array.** Front edge, ordered SYS · ETH · WIFI · CELL · CLOUD · AP · then the 4-segment signal bar, with a wider gap before the bar so it reads as a group.

2.54 mm is the doc's own proposal and it works: it clears a 0603 side-fire footprint plus pipe wall, and it is a standard pitch for off-the-shelf arrays. A **single array part instead of 10 individual pipes** removes 9 BOM lines and, more usefully, 9 independent alignment tolerances — the pipes are then located by one feature against one board edge. That is a real yield argument at assembly, not just a BOM saving.

This unblocks LED placement. Mechanical still owns the enclosure aperture, but the pitch is now fixed and layout can proceed.

---

## Decision 7 — Every `[CALC]` value

Values below are computed, with the working shown so they can be re-run when a datasheet revision moves a reference voltage. **Three of the doc's placeholders were wrong.**

### 7.1 F1 fuse — 3 A slow-blow ✅ unchanged

Worst case is 15 W at the 9 V minimum = 1.67 A. 3 A gives 1.8× margin and rides inrush into C1. Confirmed as drawn.

### 7.2 U2 enable divider — UVLO 8.5 V

LM73605-Q1 precision-enable threshold ≈ 1.26 V rising.

```
R_top = R_bot × (V_UVLO / V_EN − 1) = 10 k × (8.5 / 1.26 − 1) = 57.5 kΩ
```

**R_top = 57.6 kΩ 1 %, R_bot = 10 kΩ 1 %** → UVLO rising 8.52 V, falling ≈ 7.8 V.

### 7.3 U2 switching frequency — 400 kHz ✅, but not for the stated reason

The doc calls 400 kHz a ripple-vs-efficiency trade. **It is actually forced by minimum on-time**, and that is worth recording because it blocks the obvious "optimisation":

Automotive practice pushes switchers to 2.1–2.2 MHz to keep the fundamental above the AM band (530–1710 kHz). Here that fails:

```
t_on(min required) = Vout / (Vin_max × f_sw) = 5 / (36 × 2.2 MHz) = 63 ns
LM73605-Q1 minimum on-time ≈ 90 ns   →   pulse skipping at high line
```

At 400 kHz, t_on = 347 ns — comfortable. **400 kHz confirmed.** Because the fundamental and its low harmonics now sit in the AM band, compensate with **spread-spectrum enabled** and a **shielded** L1, and budget for CISPR 25 conducted-emissions filtering on the input.

`R_T ≈ 261 kΩ 1 %` — take the exact value from the datasheet's RT table rather than the curve-fit equation.

### 7.4 U2 feedback divider — 5.0 V

Reference 1.0 V. `R_top = 10 k × (5.0 − 1.0)/1.0 = 40 kΩ` → **40.2 kΩ 1 % / 10 kΩ 1 %**, Vout = 5.02 V.

### 7.5 L1 — ❌ **4.7 µH is wrong. Use 10 µH.**

```
L = Vout × (Vin_max − Vout) / (Vin_max × f_sw × ΔI_L)
```

At 4.7 µH the ripple is `5 × 31 / (36 × 400 k × 4.7 µ)` = **2.29 A p-p** — 120 % of the 1.9 A load. The current waveform goes discontinuous every cycle and peak current hits 3.05 A.

Targeting 30 % ripple on a 3.6 A capability: **L1 = 10 µH**, ΔI = 1.08 A, I_peak = 2.54 A.

**L1 = 10 µH, Isat ≥ 5 A, DCR ≤ 30 mΩ, shielded.** (The doc's "Isat ≥ 8 A" was over-spec compensating for an under-spec'd inductance — the two errors partly cancelled, which is why it looked plausible.)

### 7.6 U3 feedback divider — 3.8 V

Reference 1.0 V. `R_top = 10 k × (3.8 − 1.0)/1.0 = 28 kΩ` → **28.0 kΩ 1 % / 10 kΩ 1 %**, Vout = 3.80 V.

### 7.7 L2 — ❌ **2.2 µH is wrong. Use 10 µH** (and it changes again with Decision 4)

Now running from VIN_PROT (≤ 32 V) rather than 5 V, at 40 % ripple on the 2 A burst:

```
L = 3.8 × (32 − 3.8) / (32 × 400 k × 0.8) = 10.5 µH
```

**L2 = 10 µH, Isat ≥ 4.5 A, shielded.** Minimum on-time at high line = 3.8/(32 × 400 k) = 297 ns — fine.

### 7.8 C10 — ❌ **470 µF does not meet the 300 mV budget. Use 2× 330 µF.**

This is the sheet the doc itself calls the one that kills first-spin boards, so it is worth doing the arithmetic rather than trusting the round number.

The burst is 2 A for 577 µs. The regulator supplies the average and its loop catches up in ~100 µs, so the capacitor must cover roughly **1.5 A for 100 µs**, and the ESR drop rides on top of the full 2 A:

| Option | Capacitive droop | ESR drop | Total | Budget 300 mV |
|---|---|---|---|---|
| 470 µF, ESR 25 mΩ | 1.5 × 100 µ / 470 µ = 319 mV | 2 × 25 m = 50 mV | **369 mV** | ❌ over |
| **2× 330 µF, ESR 12 mΩ** | 1.5 × 100 µ / 660 µ = **227 mV** | 2 × 12 m = **24 mV** | **251 mV** | ✅ |

**C10 = 2× 330 µF polymer, ESR ≤ 25 mΩ each**, paralleled at the module VBAT pins. Cost +$0.30. Paralleling halves the ESR as well as raising the capacitance, which is why it beats a single 680 µF part.

C11 (100 µF ceramic) and the C12/C13/C14 HF group stay. The 10 mm placement rule stands and is now doubly load-bearing.

### 7.9 Y1 load capacitors — 18 pF ✅, once the crystal is pinned

18 pF is only correct for a specific crystal, and the doc does not specify one:

```
C_ext = 2 × (C_L − C_stray),  C_stray ≈ 3 pF (pad + pin)
C_L = 12 pF  →  C_ext = 18 pF      C_L = 8 pF  →  C_ext = 10 pF
```

**Specify the crystal as 25 MHz, C_L = 12 pF, ±50 ppm, ESR ≤ 50 Ω** — then the drawn 18 pF is right. **Load caps 18 pF C0G 0402.** Verify negative-resistance margin and drive level at bring-up.

### 7.10 I²C pull-ups — ❌ **4.7 kΩ is too weak. Use 2.2 kΩ.**

Seven nodes at ~10 pF plus trace gives **C_bus ≈ 100 pF**. Fast-mode allows 300 ns rise time:

```
t_r = 0.8473 × R × C   →   R_max = 300 ns / (0.8473 × 100 pF) = 3.54 kΩ
R_min = (3.3 − 0.4) / 3 mA = 967 Ω        (VOL at the 3 mA sink spec)
```

The window is **1.0 kΩ – 3.5 kΩ**, and 4.7 kΩ sits outside it: rise time would be 398 ns and the bus would violate Fast-mode timing.

**2.2 kΩ** → t_r = 186 ns ✓, sink 1.3 mA ✓. Comfortable margin at both ends, and headroom if C_bus measures higher than estimated.

**Measure the actual rise time on a scope at bring-up** — C_bus is the one input here that is a genuine estimate.

---

## Corrections to the source document

Five substantive errors, listed so they get fixed at the source:

| # | Sheet | Error | Correct |
|---|---|---|---|
| 1 | 1 | Pulse 5a "up to 87 V on a 24 V system" | 87 V is the **12 V** figure; 24 V is **123–174 V** |
| 2 | 5 | WiFi `VIO ◄── P3V3` | **1.8 V** — SDIO 3.0 has no 3.3 V signalling mode |
| 3 | 9 | "11 LEDs" | **10 LEDs**, 14 channels |
| 4 | 2.1 | L1 = 4.7 µH | **10 µH** (4.7 µH gives 120 % ripple) |
| 5 | 8 | I²C pull-ups 4.7 kΩ | **2.2 kΩ** (4.7 kΩ violates Fast-mode rise time) |

Plus one topology change: **U3 feeds from VIN_PROT, not P5V0** (Decision 4).

---

## Designator scheme for capture

The doc names 57 parts and leaves 48 un-designated. Existing designators are **grandfathered unchanged** — all are 1–2 digit, so new parts take **3-digit sheet-block numbers** with no possibility of collision:

```
R101… C101… D101…   sheet 1        R601… C601…   sheet 6
R201… C201… L201…   sheet 2        R701… C701…   sheet 7
…                                  …
```

Named parts that were missing a designator are now assigned:

| Part | Designator |
|---|---|
| VIN connector | **J1** |
| SoM connector (Verdin DF40C-140) | **X1** |
| LT4363-2 surge stopper *(new)* | **U16** |
| LT4363 pass FET *(new)* | **Q2** |
| PWRKEY open-drain N-FET | **Q3** |
| eSIM MFF2 | **U17** |
| PHY RBIAS 11 kΩ 1 % | **R1** |
| Modem VBAT HF group (was C12 ×3) | **C12, C13, C14** |

---

## What is still not decided, and must not be guessed

Capture can start. These stay open because they are genuinely downstream:

1. **Pin numbers.** Unchanged rule — every one comes from the current datasheet or the Verdin pinout at capture time.
2. **Q2's SOA curve** against 26 V / 1.7 A / 400 ms (Decision 1). A datasheet headline rating is not sufficient.
3. **Buck loop compensation** for U2, U3, U4 — needs the real output capacitor bank.
4. **VBAT droop under the 2 A burst** — Decision 7.8 computes 251 mV against a 300 mV budget. That margin is thin enough that it must be **measured on the first board**, not assumed.
5. **I²C bus capacitance** — 100 pF is an estimate; confirm the rise time on a scope.
6. **RF matching** for all five antenna paths.
7. **Mechanical** — outline, mounting, connector edge, enclosure. Light-pipe *pitch* is now fixed (Decision 6); the aperture stack is not.
8. **CISPR 25** conducted-emissions filtering on the input, driven by the 400 kHz choice (Decision 7.3).
