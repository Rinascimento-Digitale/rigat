# Rigat

**Open-hardware, local-first 6-zone 24V AC Wi-Fi irrigation controller.**

Part of the **Limen** home-retrofit family under Rinascimento Digitale, **Rigat** (*rigo* · irrigates) drops directly into existing **Rain Bird**, **Hunter**, or **Toro** garden irrigation setups—reusing your existing 24V AC wall transformer and buried 24V AC solenoid valves—with zero-crossing optoisolated Triac outputs, automatic master-valve / pump-start support, an optoisolated rain sensor input, and hardware/firmware anti-flooding interlocks.

Each Rigat board works in **three modes** out of the box:
1. **Local / Home Assistant** — Zero cloud, zero MQTT broker required. Discovered automatically via mDNS (`_rigat._tcp.local.`).
2. **Autonomous Open-Source Cloud** — Connects directly over TLS (port 443) to your own self-hosted `docker compose` instance or a community Rigat Cloud. Ideal for gardens without a local server.
3. **Hybrid** — Instant local LAN control for Home Assistant + remote cloud access at the same time.

> **Electrical & Anti-Flooding Safety Notice:** Rigat operates exclusively on **24V AC SELV** from a Class II / double-insulated irrigation transformer (never wire directly to 120V/230V AC mains). All seven Triac outputs (`MV` + `Z1..Z6`) and the `RAIN` sensor input are optoisolated from the Wi-Fi MCU. Firmware enforces **single-zone mutual exclusion** (at most one zone energized at a time) and a **hard per-zone duration clamp (`60–7200 s`)** so a Wi-Fi or Home Assistant outage can never leave a valve stuck open.

> **Disclaimer:** Rigat is an independent open-hardware project and is not affiliated with, endorsed by, or manufactured by Rain Bird, Hunter Industries, The Toro Company, Orbit, or any other irrigation manufacturer. Brand names are used solely to indicate compatibility with standard 24V AC solenoid valves.

## Repository Layout

- [`hardware/`](hardware/) — Prototype BOM, 6-zone + master-valve ESP32-C6 PCB v1 specifications (`72 × 44 mm`), schematic notes, JLCPCB BOM, and watertight 3D-printable enclosure (`76 × 48 × 20 mm`).
- [`firmware/`](firmware/) — Modular C++17 firmware (`IrrigationController` with single-zone mutual exclusion, automatic master valve interlock, hard duration shutoff, rain sensor / rain-delay skip, sequential multi-zone runner, and native Unity unit tests).
- [`cloud/`](cloud/) — Lightweight, self-hostable open-source cloud server (Go 1.24) + embedded mobile-first irrigation PWA + `docker-compose.yml`.
- [`ha-integration/`](ha-integration/) — Local Home Assistant custom integration with mDNS auto-discovery (`switch` for 6 zones, `binary_sensor` for rain sensor & master valve, `sensor` for active zone & remaining seconds, `button` for Stop All).
- [`docs/`](docs/) — System architecture, real-world Rain Bird / Hunter / Toro 24V AC solenoid wiring guide (`WIRING_GUIDE.md`), and EU CE / RED EN 18031-1 / CRA / SELV safety compliance checklist.

## Quickstart

### 1. Run the Open-Source Cloud locally
```bash
cd cloud
RIGAT_ALLOW_INSECURE_DEV=true go run ./cmd/rigat-cloud
# Open http://localhost:8080
```
Or with Docker:
```bash
cd cloud
docker compose up -d
```

### 2. Run Firmware Unit Tests (no hardware required)
```bash
cd firmware
pio test -e native
```

### 3. Wire an Existing 24V AC Garden Setup
See [`hardware/PROTOTYPE_BOM.md`](hardware/PROTOTYPE_BOM.md) and [`docs/WIRING_GUIDE.md`](docs/WIRING_GUIDE.md).

## License

- Software (`firmware/`, `cloud/`, `ha-integration/`): **Apache-2.0**
- Hardware (`hardware/`): **CERN-OHL-S v2** (Strongly Reciprocal Open Hardware License)
