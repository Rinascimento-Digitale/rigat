# Rigat — 24V AC Garden Solenoid Wiring Guide

This guide explains how to drop Rigat into an existing **Rain Bird**, **Hunter**, or **Toro** residential 24V AC irrigation setup.

> **Safety First:** Unplug the existing 24V AC wall transformer from the mains outlet before disconnecting or stripping any wires. Never connect 120V/230V AC mains directly to Rigat — Rigat is designed exclusively for **24V AC SELV** from a Class II irrigation transformer.

## 1. Identifying Your Existing Wires

Before removing your old controller, take a clear photo of its terminal strip and label each wire:

| Old Controller Terminal | Rigat Terminal | Typical Wire Color | Description |
|---|---|---|---|
| `24VAC`, `AC1 / AC2`, `~ / ~` | `24VAC_A`, `24VAC_B` | Red / Black or 2-wire cord | Secondary output of your 24V AC wall transformer (polarity does not matter) |
| `C`, `COM` | `COM` | White (often thicker) | Common return wire daisy-chained to one lead of every buried solenoid valve |
| `M`, `MV`, `P/MV` | `MV` | Orange or Black | Master valve solenoid or 24V AC pump-start relay coil (optional) |
| `1`, `2`, `3`, `4`, `5`, `6` | `Z1` .. `Z6` | Multicolor (Red, Green, Blue, Yellow, Brown, Purple) | Individual zone solenoid hot wires |
| `SENS`, `RAIN`, `RS` | `RAIN_A`, `RAIN_B` | 2-conductor cable | External rain sensor (e.g., Rain Bird RSD-BEx, Hunter Mini-Clik) |

## 2. Wiring Diagram

```text
  [24V AC Wall Transformer]
     │                 │
     ▼                 ▼
  24VAC_A           24VAC_B ──(internal tie)──► COM ──┬──► Solenoid Z1 (Lead 1)
                                                      ├──► Solenoid Z2 (Lead 1)
                                                      ├──► ...
                                                      ├──► Solenoid Z6 (Lead 1)
                                                      └──► Master Valve (Lead 1)

  Z1 (Triac Out) ────────────────────────────────────────► Solenoid Z1 (Lead 2)
  Z2 (Triac Out) ────────────────────────────────────────► Solenoid Z2 (Lead 2)
  ...
  Z6 (Triac Out) ────────────────────────────────────────► Solenoid Z6 (Lead 2)
  MV (Triac Out) ────────────────────────────────────────► Master Valve (Lead 2)

  RAIN_A ──► [Rain Sensor Switch] ──► RAIN_B
```

## 3. Brand Compatibility Notes

### Rain Bird (e.g., 100-DV, 100-HV, 100-PGA)
- Standard 24V AC 50/60 Hz coils: ~0.30 A inrush, ~0.19 A holding.
- Wire one solenoid lead to `COM` and the other to `Z1..Z6`.

### Hunter (e.g., PGV-100G, PGV-101G, ICV)
- Standard 24V AC 50/60 Hz coils: ~0.35 A inrush, ~0.19 A holding.
- Fully compatible with Rigat's `MOC3063M` + `Z0109MN` zero-crossing Triac outputs.

### Toro (e.g., EZ-Flo Plus, 250/260 Series)
- Standard 24V AC 50/60 Hz coils: ~0.34 A inrush, ~0.20 A holding.
- Note: Toro also makes **9V DC latching** solenoids for battery-powered timers — those are **not** compatible with 24V AC controllers. Verify your solenoid is rated `24V AC`.

### Master Valve & Pump Start Relays
- If your system has a master valve (`MV`) or a 24V AC pump-start relay (`P/MV`, e.g., Hunter PSR-22 / Rain Bird PSR110220), connect its coil to `MV` and `COM`.
- Rigat automatically energizes `MV` whenever any zone `Z1..Z6` is active.
- For high-inrush pump-start relays (> 0.6 A holding), populate the optional `BT136-600E` TO-220 Triac on the `MV` channel.

## 4. Rain Sensor Wiring

- Connect your rain sensor's two leads to `RAIN_A` and `RAIN_B`.
- When the rain sensor closes its wet-state contact (or interrupts the loop according to sensor type), `LTV-814S` pulls `GPIO11` (`RAIN_SENSE_N`) low, immediately stopping active irrigation and blocking scheduled starts until dry.
- If you do not have a physical rain sensor, leave `RAIN_A` and `RAIN_B` unconnected.

## 5. First Power-Up Checklist

1. Double-check that no bare copper strands bridge adjacent 3.5 mm screw terminals.
2. Plug in the 24V AC transformer; the green `STATUS` LED should blink briefly at boot.
3. All valves must remain **closed** at power-on (guaranteed by 10 kΩ hardware pull-downs on all Triac driver GPIOs).
4. Connect to the `rigat-xxxx` setup AP (or verify mDNS discovery `_rigat._tcp.local.` in Home Assistant) and test each zone for 60 seconds.
