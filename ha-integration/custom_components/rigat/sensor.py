"""Sensors for Limen Rigat (active zone & remaining seconds)."""

from __future__ import annotations

from homeassistant.components.sensor import SensorEntity
from homeassistant.config_entries import ConfigEntry
from homeassistant.core import HomeAssistant
from homeassistant.helpers.entity_platform import AddEntitiesCallback
from homeassistant.helpers.update_coordinator import CoordinatorEntity

from .const import DOMAIN
from .coordinator import RigatCoordinator


async def async_setup_entry(
    hass: HomeAssistant, entry: ConfigEntry, async_add_entities: AddEntitiesCallback
) -> None:
    coordinator: RigatCoordinator = hass.data[DOMAIN][entry.entry_id]
    async_add_entities(
        [
            RigatActiveZoneSensor(coordinator),
            RigatZoneRemainingSensor(coordinator),
        ]
    )


class RigatActiveZoneSensor(CoordinatorEntity[RigatCoordinator], SensorEntity):
    _attr_name = "Active Zone"
    _attr_icon = "mdi:sprinkler"

    def __init__(self, coordinator: RigatCoordinator) -> None:
        super().__init__(coordinator)
        self._attr_unique_id = f"{coordinator.data.device_id}_active_zone"

    @property
    def native_value(self) -> str:
        idx = self.coordinator.data.active_zone
        return f"Zone {idx + 1}" if idx >= 0 else "idle"


class RigatZoneRemainingSensor(CoordinatorEntity[RigatCoordinator], SensorEntity):
    _attr_name = "Zone Remaining Time"
    _attr_native_unit_of_measurement = "s"
    _attr_icon = "mdi:timer-outline"

    def __init__(self, coordinator: RigatCoordinator) -> None:
        super().__init__(coordinator)
        self._attr_unique_id = f"{coordinator.data.device_id}_zone_remaining_s"

    @property
    def native_value(self) -> int:
        return self.coordinator.data.zone_remaining_s
