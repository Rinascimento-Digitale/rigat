# Rigat v1 — Prototype Bill of Materials

This BOM covers a benchtop prototype or a drop-in field retrofit using an off-the-shelf ESP32-C6 development board and a solderless/perfboard Triac & optoisolation stage before ordering the integrated `72 × 44 mm` JLCPCB assembly (`BOM_JLCPCB_V1.csv`).

## Core Electronics (Bench Prototype)

| Qty | Component | Purpose | Typical Cost (EUR) |
|---:|---|---|---:|
| 1 | `ESP32-C6-DevKitC-1` (N4, Wi-Fi 6, BLE disabled in firmware) | Main MCU, local HTTP/mDNS API, WSS cloud uplink | 8.50 |
| 1 | `MB6S` (600V 0.5A bridge rectifier) + `100 µF 50V` bulk cap | Rectifies existing 24V AC transformer (~34V DC peak) | 0.60 |
| 1 | `TPS560430` 36V-input buck breakout (3.3V out) | Powers ESP32-C6 directly from the 24V AC transformer | 2.50 |
| 7 | `MOC3063M` zero-crossing optotriac driver (DIP-6 / SMD-6) | Galvanic isolation + zero-cross switching for `MV` and `Z1..Z6` | 4.20 |
| 7 | `Z0109MN` (SOT-223, 1A 600V) or `BT136-600E` (TO-220, 4A 600V) Triac | Switches 24V AC solenoid coils (~0.25–0.40 A holding, ~0.7 A inrush) | 3.50 |
| 7 | `SMBJ36CA` bidirectional TVS diode (36V standoff) | Clamps inductive kickback from buried solenoid coils | 1.40 |
| 1 | `LTV-814S` AC/DC bidirectional optocoupler | Optoisolated rain sensor input (`RAIN` dry-contact / 24V AC loop) | 0.40 |
| 1 | `MF-MSMF110` 1.1A resettable PTC polyfuse | Overcurrent protection for 24V AC input / solenoid bus | 0.35 |
| 1 | 3.5 mm pluggable screw terminal blocks (12 positions total) | `24VAC (2P)`, `COM`, `MV`, `Z1..Z6`, `RAIN (2P)` | 2.80 |
| 1 | Passive kit (`330 Ω`, `360 Ω`, `2.2 kΩ`, `10 kΩ` resistors, `100 nF` caps) | Optotriac LED current limit, gate resistors, pull-ups | 1.00 |

**Estimated bench prototype cost:** ~25 EUR (reusing your existing 24V AC Rain Bird / Hunter / Toro wall transformer).

## Bench Testing Without Solenoids

1. Power the ESP32-C6 via USB-C (5V).
2. Connect 24V AC LED indicators (or 24V AC miniature bulbs) between `COM` and `Z1..Z6` / `MV` to verify zero-crossing Triac switching and mutual exclusion.
3. Short the `RAIN` terminal pair to verify immediate active-zone shutoff and start blocking.
