# Consolidated IoT Gateway — PCB Design Statement of Work

**Purpose:** hand this to a PCB design house or contract designer to get a quote and start work.
**Date:** 2026-07-26
**Inputs they need:** this file + [`hw-schematics-consolidated-gateway.md`](./hw-schematics-consolidated-gateway.md) + [`hw-design-decisions-consolidated-gateway.md`](./hw-design-decisions-consolidated-gateway.md) + [`hw-bom-consolidated-gateway.csv`](./hw-bom-consolidated-gateway.csv)

---

## 1. What this project is

A 6-layer automotive/industrial IoT gateway. ~158 components, ~65 designators assigned. Vehicle-powered (9–36 V), five RF chains, LTE Cat-4 modem, WiFi 6, GbE, CAN/OBD-II.

**The design intent is complete and the open items are closed.** What does not exist is schematic capture, footprints, placement, routing, or any fabrication output. That is the scope of this SOW.

## 2. Scope

| Phase | Deliverable | Notes |
|---|---|---|
| 1 | **Schematic capture** + ERC clean | KiCad 8 or Altium. Pin numbers pulled from the datasheets in §7. |
| 2 | **Netlist + footprint assignment** | Custom footprints required — see §5. |
| 3 | **Stackup + impedance sign-off with the fab** | Must be solved against the fab's real dielectric constants, not assumed. |
| 4 | **Placement** | Constraint-driven — see §4. |
| 5 | **Routing** + DRC clean | The long pole. |
| 6 | **Fabrication + assembly output** | Full list in §3. |
| 7 | **Design review pack** | Before fab-out. |

**Out of scope:** enclosure/mechanical design, EMC pre-compliance testing, firmware, RF matching-network tuning on hardware.

## 3. Required output package

Nothing is accepted as complete until all of this exists:

**Fabrication**
- Gerber RS-274X — copper ×6, soldermask ×2, paste ×2, silkscreen ×2
- NC drill, Excellon — plated and non-plated, separate files
- Board outline / routing layer
- Fab drawing with notes: material, finish (ENIG), copper weights, min trace/space, min drill, impedance table
- Stackup drawing with dielectric thicknesses and Er
- IPC-D-356 netlist for electrical test

**Assembly**
- Pick-and-place / centroid, both sides, with rotation convention stated
- Assembly drawing, both sides
- BOM with manufacturer P/N **and** distributor P/N per line (the CSV supplied has neither — see §6)
- Paste stencil data with any local aperture reductions called out

**Source**
- Native project files (`.kicad_pro`/`.kicad_sch`/`.kicad_pcb` or `.PrjPcb`), all custom libraries included
- ERC and DRC reports, clean or with every waiver justified in writing

## 4. Layout constraints — these are contractual, not advisory

Full detail in Sheet 11 of the schematic package. The ones that will fail the board if missed:

1. **2× 330 µF polymer within 10 mm of the modem VBAT pins**, wide low-impedance copper (≥ 2 mm or a plane pour). The modem pulls 2 A in 577 µs bursts; the computed droop is 251 mV against a 300 mV budget. This is the tightest margin on the board.
2. **Stackup is 6 layers, fixed:** L1 sig+RF / L2 solid GND / L3 sig / L4 power / L5 solid GND / L6 sig. Four layers is not acceptable.
3. **One solid ground plane, no moats or splits.** The isolated-CAN option was rejected specifically to preserve this.
4. **RF (5 chains: WiFi ×2, LTE main + div, GNSS): 50 Ω CPWG, on L1 only, no vias in the RF path**, ground-stitched every λ/20, straight and short to board-edge connectors.
5. **Vendor reference layouts for M1 and M2 are to be copied verbatim**, including every antenna keep-out.
6. **GNSS is the most sensitive receiver on the board (−160 dBm).** Keep buck switch nodes and inductors far from it. Do not place the modem next to the 5 V buck inductor.
7. **Impedance:** USB 2.0 HS 90 Ω diff (pair match ≤ 0.15 mm) · RGMII 50 Ω SE (group match ≤ 0.5 mm) · SDIO 50 Ω SE (CLK-to-data ≤ 1 mm) · CAN 120 Ω diff.
8. **Q2 (LT4363 pass FET) needs thermal copper** — it dissipates ~44 W for up to 400 ms during a load-dump event.
9. **Three heat sources — SoM, 5 V buck, modem — must be spread**, with via stitching into the inner ground planes.
10. **Test points on every rail**, plus CAN_H/CAN_L, plus the 0 Ω shunt in the 3.8 V modem feed.

## 5. Custom footprints required

No standard library covers these. Budget time for them:

| Part | Footprint | Source |
|---|---|---|
| Verdin AM62 | **X1** Hirose DF40C-140 | Toradex carrier design guide |
| Quectel EG25-G | **M2** LCC **common** footprint (EC2x/EG2x) | Quectel reference design — must be the common pattern so EC25-E/AF and EG915U drop in with no respin |
| u-blox MAYA-W2 | **M1** LGA | u-blox system integration manual |
| eSIM MFF2 | **U17** | JEDEC MO-xxx |
| LT4363-2 | **U16** MSOP-12 | standard, verify thermal pad |
| Tag-Connect TC2050-IDC-NL | **J12** | Tag-Connect drawing — footprint only, no connector |
| Light-pipe array | 10-position, 2.54 mm pitch | mechanical drawing needed before LED placement is fixed |

## 6. Known gaps the designer must close

Be upfront about these when quoting — they are real work:

1. **49 of 114 BOM rows have no designator.** These are bulk and decoupling passives. The numbering scheme is defined in the decision record §"Designator scheme" — existing 1–2 digit designators are grandfathered, new parts take 3-digit sheet-block numbers.
2. **No MPNs or distributor part numbers anywhere in the BOM.** Deliberately omitted rather than guessed. Sourcing is part of this SOW.
3. **No mechanical inputs at all** — board outline, mounting holes, connector edge positions, enclosure. **This blocks Phase 4 and must be resolved first.**
4. **Four items still open** in the BOM: U16 programming network, U4 inductor + FB divider (`[CALC]`), and U6 TS3A27518E (`[VERIFY]` — confirm Ron and bandwidth against a 5 MHz SIM clock and 1.8 V/3.0 V class levels).
5. **Q2's SOA curve must be verified** at 26 V / 1.7 A / 400 ms before the part is committed. A headline voltage rating is not sufficient.

## 7. Datasheets and pinouts to obtain before capture

Capture cannot start without these. **Every pin number comes from this list, never from the design documents** — that rule is stated in the schematic package and it holds.

| # | Document | Part | Note |
|---|---|---|---|
| 1 | Verdin carrier board design guide + pinout | X1 / SoM | **Confirm the SDIO1 bank is 1.8 V** — see decision record §3 |
| 2 | Quectel EG25-G hardware design + LCC common footprint | M2 | |
| 3 | u-blox MAYA-W2 system integration manual | M1 | May need registration |
| 4 | TI DP83867IR | U5 | Strap table for RGMII internal-delay mode |
| 5 | TI LM73605-Q1 | U2 | Confirm Vref and the **RT frequency table** |
| 6 | TI LMR33630 | U3 | Confirm Vref |
| 7 | TI TPS62913 | U4 | Inductor + divider values |
| 8 | ADI LT4363-2 | U16 | Timer and clamp-set network |
| 9 | TI LM74700-Q1 | U1 | |
| 10 | TI TCAN1051HGV | U8 | |
| 11 | TI TS3A27518E | U6 | The open `[VERIFY]` |
| 12 | NXP SE050 | U14 | Datasheet is partly under NDA |
| 13 | TI LP5024 | U15 | ADDR strap table |
| 14 | Bosch BME680/688, BMI160/270 · TI OPT3001 · Micro Crystal RV-3028-C7 | U10–U13 | Address strap pins |
| 15 | Nexperia IP4234CZ6 · PESD1CAN · TI TPD4S014 | U7, U9, D40 | |
| 16 | Chosen Q2 N-FET | Q2 | **SOA curve specifically** |

## 8. Indicative schedule

For an experienced designer working this class of board:

| Phase | Duration |
|---|---|
| Datasheet gathering + custom footprints | 1 week |
| Schematic capture + ERC | 1–2 weeks |
| Mechanical resolution (**blocking**) | parallel, must finish before placement |
| Placement | 1 week |
| Routing + DRC | 3–4 weeks |
| Review + fab output | 1 week |
| **Total** | **7–9 weeks** to first fab-out |

Treat any quote substantially under this as a signal that the RF and impedance constraints in §4 have not been read.

## 9. Acceptance

Sign-off requires, at minimum:

- ERC clean, DRC clean, every waiver justified in writing
- Impedance table agreed **with the chosen fab** against their actual stackup
- A design review covering §4 items 1–6 specifically
- Fabrication package opened and checked in an independent Gerber viewer before release
