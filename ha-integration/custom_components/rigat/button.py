"""Stop-All emergency shutoff button for Limen Rigat."""

from __future__ import annotations

from homeassistant.components.button import ButtonEntity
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
    async_add_entities([RigatStopAllButton(coordinator)])


class RigatStopAllButton(CoordinatorEntity[RigatCoordinator], ButtonEntity):
    _attr_name = "Stop All Zones"
    _attr_icon = "mdi:stop-circle-outline"

    def __init__(self, coordinator: RigatCoordinator) -> None:
        super().__init__(coordinator)
        self._attr_unique_id = f"{coordinator.data.device_id}_stop_all"

    async def async_press(self) -> None:
        await self.coordinator.client.stop_all()
        await self.coordinator.async_request_refresh()
