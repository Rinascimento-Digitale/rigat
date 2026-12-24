# Rigat — System Architecture

## 1. Overview

Rigat is a local-first, open-hardware 6-zone 24V AC irrigation controller in the Limen family. It replaces cloud-locked or mechanical garden irrigation timers while reusing the existing 24V AC transformer, buried solenoid valves, master valve / pump relay, and rain sensor.

```text
                    +-------------------------------------------+
                    |           Rigat v1 (ESP32-C6)             |
                    |  Wi-Fi 6 only (btStop(), no BLE)          |
                    |  +-------------------------------------+  |
  Home Assistant <--+->| HTTP /api/v1/state & /api/v1/command|  |
  (mDNS _rigat._tcp)|  | + mDNS responder                    |  |
                    |  +-------------------------------------+  |
                    |  | IrrigationController (C++17)        |  |
  Self-Hosted /     |  | - Single-zone mutual exclusion      |  |
  Community Cloud <-+->| - Automatic Master Valve interlock  |  |
  (WSS TLS :443)    |  | - Hard 60-7200s per-zone shutoff    |  |
                    |  | - Rain sensor & rain-delay skip     |  |
                    |  | - Sequential multi-zone queue       |  |
                    |  +-------------------------------------+  |
                    |      || 3.0 mm Optoisolation Moat ||      |
                    |  7x MOC3063M + Z0109MN/BT136 + SMBJ36CA   |
                    |  1x LTV-814S Rain Sensor Input            |
                    +-------------------------------------------+
                         |       |         |              |
                      24V AC    COM       MV           Z1..Z6 + RAIN
                   Transformer  Common  Master/Pump   Buried Solenoids
```

## 2. Operating Modes

1. **Local-Only (Home Assistant / LAN):** No cloud URL configured. Rigat advertises `_rigat._tcp.local.` via mDNS and serves its REST JSON API on port 80.
2. **Autonomous Cloud:** Rigat establishes an outbound TLS WebSocket (`wss://.../ws/device?id=<id>&token=<token>`) to `rigat-cloud`, allowing remote control from any mobile browser without opening inbound router ports.
3. **Hybrid:** Both local HTTP/mDNS and outbound WSS operate simultaneously; state updates are pushed to the cloud whenever a zone starts, stops, or a rain event occurs, plus a periodic 15-second heartbeat.

## 3. Firmware Safety & State Machine (`lib/rigat_irrigation`)

The core irrigation engine is platform-independent C++17 so it can be thoroughly unit-tested natively (`pio test -e native`):

- **Single-Zone Mutual Exclusion:** Starting zone `k` immediately de-energizes any other active zone so at most **one** zone Triac is ever conducting. This prevents overloading a 0.75–1.0 A 24V AC wall transformer and maintains proper sprinkler head water pressure.
- **Automatic Master Valve / Pump Interlock:** Whenever any zone `0..5` is active, `master_valve_active` is automatically asserted (`MV_DRV = HIGH`). When all zones stop, `MV_DRV` drops immediately.
- **Hard Anti-Flooding Duration Clamp:** Every zone run duration is clamped to `[60, 7200]` seconds (default `900` s). Countdown runs locally in firmware using `millis()` — if Wi-Fi drops, Home Assistant crashes, or the cloud goes offline, the valve shuts off automatically when the timer expires.
- **Rain Sensor & Rain-Delay Skip:** When the optoisolated rain sensor input is active (`rain_detected = true`) or a rain-delay countdown (`rain_delay_remaining_s > 0`) is running, any active watering is aborted immediately and new start requests are blocked unless explicitly overridden with `force = true`.
- **Sequential Multi-Zone Program Queue:** `start_sequence(durations)` accepts up to 6 zone durations (in seconds; `0` skips a zone) and steps through them automatically back-to-back without external orchestration.

## 4. Local HTTP API

- `GET /api/v1/state` — Returns current JSON telemetry:
  ```json
  {
    "device_id": "rigat-a41c",
    "active_zone": 1,
    "zone_remaining_s": 540,
    "zones": [false, true, false, false, false, false],
    "master_valve_active": true,
    "rain_detected": false,
    "rain_delay_remaining_s": 0,
    "queued_zones": 2,
    "default_duration_s": 900,
    "total_runs": 12,
    "uptime_s": 86400
  }
  ```
- `POST /api/v1/command` — Accepts JSON commands:
  - `{"start_zone": 0, "duration_s": 600, "force": false}`
  - `{"stop_zone": 0}` or `{"stop_all": true}`
  - `{"start_sequence": [600, 900, 0, 600, 0, 0], "force": false}`
  - `{"rain_delay_s": 86400}` (0 clears rain delay)
  - `{"default_duration_s": 900}`
