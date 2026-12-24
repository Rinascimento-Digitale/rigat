"""Local HTTP API client for Limen Rigat 6-zone 24V AC irrigation controllers."""

from __future__ import annotations

from dataclasses import dataclass
from typing import Any

import aiohttp


@dataclass(slots=True)
class RigatState:
    device_id: str
    active_zone: int
    zone_remaining_s: int
    zones: list[bool]
    master_valve_active: bool
    rain_detected: bool
    rain_delay_remaining_s: int
    queued_zones: int
    default_duration_s: int
    total_runs: int
    uptime_s: int

    @classmethod
    def from_dict(cls, data: dict[str, Any]) -> RigatState:
        raw_zones = data.get("zones")
        if isinstance(raw_zones, list) and len(raw_zones) == 6:
            zones = [bool(z) for z in raw_zones]
        else:
            zones = [False] * 6
        return cls(
            device_id=str(data.get("device_id", "rigat")),
            active_zone=int(data.get("active_zone", -1)),
            zone_remaining_s=int(data.get("zone_remaining_s", 0)),
            zones=zones,
            master_valve_active=bool(data.get("master_valve_active", False)),
            rain_detected=bool(data.get("rain_detected", False)),
            rain_delay_remaining_s=int(data.get("rain_delay_remaining_s", 0)),
            queued_zones=int(data.get("queued_zones", 0)),
            default_duration_s=int(data.get("default_duration_s", 900)),
            total_runs=int(data.get("total_runs", 0)),
            uptime_s=int(data.get("uptime_s", 0)),
        )


class RigatClient:
    """Async HTTP client talking directly to a Rigat device on the local LAN."""

    def __init__(self, host: str, session: aiohttp.ClientSession, port: int = 80) -> None:
        self._base_url = f"http://{host}:{port}"
        self._session = session

    async def get_state(self) -> RigatState:
        async with self._session.get(
            f"{self._base_url}/api/v1/state",
            timeout=aiohttp.ClientTimeout(total=5),
        ) as resp:
            resp.raise_for_status()
            payload = await resp.json()
            return RigatState.from_dict(payload)

    async def send_command(self, command: dict[str, Any]) -> RigatState:
        async with self._session.post(
            f"{self._base_url}/api/v1/command",
            json=command,
            timeout=aiohttp.ClientTimeout(total=5),
        ) as resp:
            resp.raise_for_status()
            payload = await resp.json()
            return RigatState.from_dict(payload)

    async def start_zone(
        self, zone: int, duration_s: int | None = None, force: bool = False
    ) -> RigatState:
        cmd: dict[str, Any] = {"start_zone": zone}
        if duration_s is not None:
            cmd["duration_s"] = duration_s
        if force:
            cmd["force"] = True
        return await self.send_command(cmd)

    async def stop_zone(self, zone: int) -> RigatState:
        return await self.send_command({"stop_zone": zone})

    async def stop_all(self) -> RigatState:
        return await self.send_command({"stop_all": True})

    async def start_sequence(self, durations_s: list[int], force: bool = False) -> RigatState:
        cmd: dict[str, Any] = {"start_sequence": durations_s}
        if force:
            cmd["force"] = True
        return await self.send_command(cmd)

    async def set_rain_delay(self, delay_s: int) -> RigatState:
        return await self.send_command({"rain_delay_s": delay_s})
