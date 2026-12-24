"""Zone switches (Zones 1..6) for Limen Rigat."""

from __future__ import annotations

from homeassistant.components.switch import SwitchEntity
from homeassistant.config_entries import ConfigEntry
from homeassistant.core import HomeAssistant
from homeassistant.helpers.entity_platform import AddEntitiesCallback
from homeassistant.helpers.update_coordinator import CoordinatorEntity

from .const import DOMAIN, NUM_ZONES
from .coordinator import RigatCoordinator


async def async_setup_entry(
    hass: HomeAssistant, entry: ConfigEntry, async_add_entities: AddEntitiesCallback
) -> None:
    coordinator: RigatCoordinator = hass.data[DOMAIN][entry.entry_id]
    async_add_entities([RigatZoneSwitch(coordinator, idx) for idx in range(NUM_ZONES)])


class RigatZoneSwitch(CoordinatorEntity[RigatCoordinator], SwitchEntity):
    _attr_icon = "mdi:sprinkler-variant"

    def __init__(self, coordinator: RigatCoordinator, zone_index: int) -> None:
        super().__init__(coordinator)
        self._zone_index = zone_index
        self._attr_name = f"Zone {zone_index + 1}"
        self._attr_unique_id = f"{coordinator.data.device_id}_zone_{zone_index + 1}"

    @property
    def is_on(self) -> bool:
        zones = self.coordinator.data.zones
        return self._zone_index < len(zones) and zones[self._zone_index]

    async def async_turn_on(self, **kwargs) -> None:
        await self.coordinator.client.start_zone(self._zone_index)
        await self.coordinator.async_request_refresh()

    async def async_turn_off(self, **kwargs) -> None:
        await self.coordinator.client.stop_zone(self._zone_index)
        await self.coordinator.async_request_refresh()
