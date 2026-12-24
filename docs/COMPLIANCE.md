# Rigat — EU Compliance & Safety Checklist

This document summarizes the electrical safety, RF regulatory, and cybersecurity posture for Rigat v1 under EU directives and standards.

## 1. Electrical Safety — SELV 24V AC (EN 62368-1 / EN 60730-1)

- **Power source:** Rigat is powered exclusively by **24V AC SELV** from an external certified Class II / double-insulated irrigation transformer (IEC 61558-2-6) or 5V USB-C during bench setup. No hazardous mains voltage (120V/230V AC) enters the enclosure.
- **Overcurrent & transient protection:**
  - `F1` (`MF-MSMF110-2`) 1.1 A resettable PTC fuse limits sustained fault current if a buried solenoid coil shorts.
  - `SMBJ36CA` bidirectional TVS diodes on the 24V AC input and across every Triac output (`MV`, `Z1..Z6`) suppress inductive turn-off spikes and induced surge transients from buried garden cables.
- **Galvanic isolation:** All 7 Triac drivers (`MOC3063M`, 5 kVrms rated) and the rain sensor optocoupler (`LTV-814S`, 5 kVrms rated) maintain a 3.0 mm PCB clearance moat between the 3.3V logic domain and the 24V AC field wiring.
- **Fail-safe power-off / reset state:** Every Triac driver GPIO has a `10 kΩ` hardware pull-down resistor. During power loss, brownout, MCU reset, or firmware crash, all solenoids de-energize and spring-return **closed**.

## 2. Anti-Flooding Hardware & Firmware Interlocks

Water damage and wasted water are the primary operational risks for an irrigation controller. Rigat mitigates both in firmware and hardware:

1. **Hard Per-Zone Duration Clamp (`60–7200 s`):** No command (local HTTP, Home Assistant, or cloud) can open a valve indefinitely. Even if Wi-Fi drops immediately after a start command, the local MCU timer closes the valve automatically.
2. **Single-Zone Mutual Exclusion:** Firmware guarantees at most one zone Triac conducts at any instant, preventing transformer overload and thermal runaway.
3. **Master Valve Interlock:** When installed, the master valve isolates the main water manifold whenever no zone is actively watering.
4. **Rain Sensor Abort:** An active rain sensor immediately aborts running irrigation and blocks unattended starts.

## 3. Radio Equipment Directive (RED 2014/53/EU) & EN 18031-1 Cybersecurity

- **RF module:** Uses a pre-certified `ESP32-C6-MINI-1-N4` module (CE/FCC modular certification) with PCB antenna keepout preserved per Espressif hardware design guidelines.
- **Wi-Fi only:** Bluetooth / BLE is disabled in firmware (`btStop()`), eliminating unauthenticated BLE GATT attack surfaces.
- **RED Delegated Regulation (EU) 2022/30 / EN 18031-1 alignment:**
  - Outbound cloud transport uses TLS (`wss://` on port 443) with per-instance bearer token authentication (`RIGAT_TOKEN`); `rigat-cloud` refuses to start without a token unless `RIGAT_ALLOW_INSECURE_DEV=true` is explicitly set.
  - Onboarding SoftAP uses a per-device passphrase stored in NVS (never an open unencrypted AP).
  - Local LAN API is designed for trusted private home networks (Home Assistant) with no cloud dependency required.

## 4. EU Cyber Resilience Act (CRA) Readiness

- **Open-source transparency:** Full firmware, cloud, and hardware designs are auditable under Apache-2.0 and CERN-OHL-S v2.
- **Minimal dependencies:** Firmware relies only on Arduino ESP32 core, `ArduinoJson`, and `WebSockets`; cloud server relies only on Go standard library and `gorilla/websocket`.
- **Vulnerability reporting:** Security issues can be reported privately via GitHub Security Advisories on `Rinascimento-Digitale/rigat`.
