"""Unit tests for the Rigat Home Assistant local API client."""

from __future__ import annotations

import asyncio
import importlib.util
import sys
from pathlib import Path
from typing import Any

_API_PATH = Path(__file__).resolve().parents[1] / "custom_components" / "rigat" / "api.py"
_SPEC = importlib.util.spec_from_file_location("rigat_api", _API_PATH)
assert _SPEC and _SPEC.loader
_MOD = importlib.util.module_from_spec(_SPEC)
sys.modules["rigat_api"] = _MOD
_SPEC.loader.exec_module(_MOD)
RigatState = _MOD.RigatState
RigatClient = _MOD.RigatClient


class _FakeResponse:
    def __init__(self, payload: dict[str, Any]) -> None:
        self._payload = payload

    def raise_for_status(self) -> None:
        return None

    async def json(self) -> dict[str, Any]:
        return self._payload

    async def __aenter__(self) -> _FakeResponse:
        return self

    async def __aexit__(self, *args: Any) -> None:
        return None


class _FakeSession:
    def __init__(self, payload: dict[str, Any]) -> None:
        self._payload = payload
        self.requests: list[tuple[str, str, dict[str, Any] | None]] = []

    def get(self, url: str, **kwargs: Any) -> _FakeResponse:
        self.requests.append(("GET", url, None))
        return _FakeResponse(self._payload)

    def post(self, url: str, json: dict[str, Any] | None = None, **kwargs: Any) -> _FakeResponse:
        self.requests.append(("POST", url, json))
        return _FakeResponse(self._payload)


def test_rigat_state_parsing() -> None:
    raw = {
        "device_id": "rigat-b31f",
        "active_zone": 2,
        "zone_remaining_s": 540,
        "zones": [False, False, True, False, False, False],
        "master_valve_active": True,
        "rain_detected": False,
        "rain_delay_remaining_s": 0,
        "queued_zones": 1,
        "default_duration_s": 900,
        "total_runs": 7,
        "uptime_s": 4200,
    }
    st = RigatState.from_dict(raw)
    assert st.device_id == "rigat-b31f"
    assert st.active_zone == 2
    assert st.zone_remaining_s == 540
    assert st.zones == [False, False, True, False, False, False]
    assert st.master_valve_active is True
    assert st.rain_detected is False
    assert st.queued_zones == 1
    assert st.total_runs == 7


def test_rigat_client_commands() -> None:
    sample = {
        "device_id": "rigat-b31f",
        "active_zone": 0,
        "zone_remaining_s": 600,
        "zones": [True, False, False, False, False, False],
        "master_valve_active": True,
        "rain_detected": False,
        "rain_delay_remaining_s": 0,
        "queued_zones": 0,
        "default_duration_s": 900,
        "total_runs": 1,
        "uptime_s": 60,
    }
    session = _FakeSession(sample)
    client = RigatClient("192.168.1.88", session, port=80)

    st = asyncio.run(client.get_state())
    assert st.active_zone == 0
    assert session.requests[0] == ("GET", "http://192.168.1.88:80/api/v1/state", None)

    asyncio.run(client.start_zone(0, duration_s=600))
    assert session.requests[1] == (
        "POST",
        "http://192.168.1.88:80/api/v1/command",
        {"start_zone": 0, "duration_s": 600},
    )

    asyncio.run(client.stop_zone(0))
    assert session.requests[2] == (
        "POST",
        "http://192.168.1.88:80/api/v1/command",
        {"stop_zone": 0},
    )

    asyncio.run(client.stop_all())
    assert session.requests[3] == (
        "POST",
        "http://192.168.1.88:80/api/v1/command",
        {"stop_all": True},
    )

    asyncio.run(client.start_sequence([300, 600, 0, 0, 0, 0], force=True))
    assert session.requests[4] == (
        "POST",
        "http://192.168.1.88:80/api/v1/command",
        {"start_sequence": [300, 600, 0, 0, 0, 0], "force": True},
    )
