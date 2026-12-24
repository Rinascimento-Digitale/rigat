# Rigat v1 — Schematic & Pinout Reference

## 1. ESP32-C6-MINI-1-N4 GPIO Assignment

| GPIO | Net Name | Direction | Function |
|---|---|---|---|
| `GPIO2` | `ZONE1_DRV` | Output (active HIGH, 10k pull-down) | Zone 1 `MOC3063M` LED anode via `330 Ω` |
| `GPIO3` | `ZONE2_DRV` | Output (active HIGH, 10k pull-down) | Zone 2 `MOC3063M` LED anode via `330 Ω` |
| `GPIO4` | `ZONE3_DRV` | Output (active HIGH, 10k pull-down) | Zone 3 `MOC3063M` LED anode via `330 Ω` |
| `GPIO5` | `ZONE4_DRV` | Output (active HIGH, 10k pull-down) | Zone 4 `MOC3063M` LED anode via `330 Ω` |
| `GPIO6` | `ZONE5_DRV` | Output (active HIGH, 10k pull-down) | Zone 5 `MOC3063M` LED anode via `330 Ω` |
| `GPIO7` | `ZONE6_DRV` | Output (active HIGH, 10k pull-down) | Zone 6 `MOC3063M` LED anode via `330 Ω` |
| `GPIO10` | `MV_DRV` | Output (active HIGH, 10k pull-down) | Master Valve / Pump Start `MOC3063M` LED anode via `330 Ω` |
| `GPIO11` | `RAIN_SENSE_N` | Input (`INPUT_PULLUP`, active LOW) | `LTV-814S` phototransistor collector (`LOW` = rain detected) |
| `GPIO8` | `STATUS_LED` | Output (active HIGH) | Green status LED via `330 Ω` |
| `GPIO9` | `BOOT_BTN` | Input (`INPUT_PULLUP`) | Factory reset / manual stop / USB download strapping |
| `GPIO12/13` | `USB_D- / USB_D+` | Native USB | USB-C flashing and serial console |

## 2. Removable 3.5 mm Screw Terminal Block (`J2` + `J3`)

| Pin | Label | Function |
|---|---|---|
| 1 | `24VAC_A` | 24V AC transformer input (Hot / Switched Bus via F1 PTC) |
| 2 | `24VAC_B` | 24V AC transformer input (Return / tied to `COM`) |
| 3 | `COM` | Common return wire to all buried solenoid valves |
| 4 | `MV` | Master Valve or Pump Start Relay output (switched 24V AC) |
| 5 | `Z1` | Zone 1 solenoid output (switched 24V AC) |
| 6 | `Z2` | Zone 2 solenoid output (switched 24V AC) |
| 7 | `Z3` | Zone 3 solenoid output (switched 24V AC) |
| 8 | `Z4` | Zone 4 solenoid output (switched 24V AC) |
| 9 | `Z5` | Zone 5 solenoid output (switched 24V AC) |
| 10 | `Z6` | Zone 6 solenoid output (switched 24V AC) |
| 11 | `RAIN_A` | Rain sensor input terminal A (24V AC sense feed via `2.2 kΩ`) |
| 12 | `RAIN_B` | Rain sensor input terminal B (return to `LTV-814S` LED) |

## 3. Per-Channel Zero-Crossing Triac Circuit (`MV`, `Z1..Z6`)

```text
3.3V Logic Side                        ||   24V AC Solenoid Side
                                       ||
GPIOx ──[330R]──►(LED A)  MOC3063M     ||   24VAC_A ──┬──────────────► MT2 (Z0109MN / BT136)
                    │     (Zero-Cross) ||             │                     │
GND   ────────────(LED K)  Optotriac   ||          [360R]                  (G)◄──┐
                                       ||             │                     │    │
                                       ||         (Pin 6)───[Triac]───(Pin 4)────┤
                                       ||                                        │
                                       ||                                   [330R]
                                       ||                                        │
                                       ||   Zone Out (Zx/MV) ◄── MT1 ────────────┘
                                       ||             │
                                       ||        [SMBJ36CA] (across MT1–MT2)
```

## 4. Power Supply Path

```text
24VAC_A/B ──[F1 1.1A PTC]──[SMBJ36CA]──► MB6S Bridge ──► +33VDC (100uF/50V) ──► D3(SS34) ──┐
                                                                                           ├──► TPS560430 (3.3V Buck) ──► +3V3
USB-C 5V  ────────────────────────────────────────────────────────────────────► D2(SS34) ──┘
```

## 5. Rain Sensor Optoisolation

```text
24VAC_A ──[2.2k 0.5W]──► RAIN_A (Terminal) ──► [External Rain Sensor] ──► RAIN_B ──► LTV-814S LED ──► 24VAC_B
                                                                                          │ (Opto)
+3V3 ──[10k]──► GPIO11 (RAIN_SENSE_N) ◄────────────────────────────────────────────── Collector / Emitter ──► GND
```
