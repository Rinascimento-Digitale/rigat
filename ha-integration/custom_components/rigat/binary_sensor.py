"""Binary sensors for Limen Rigat (rain sensor & master valve)."""

from __future__ import annotations

from homeassistant.components.binary_sensor import (
    BinarySensorDeviceClass,
    BinarySensorEntity,
)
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
    async_add_entities([RigatRainSensor(coordinator), RigatMasterValveSensor(coordinator)])


class RigatRainSensor(CoordinatorEntity[RigatCoordinator], BinarySensorEntity):
    _attr_device_class = BinarySensorDeviceClass.MOISTURE
    _attr_name = "Rain Sensor"
    _attr_icon = "mdi:weather-rainy"

    def __init__(self, coordinator: RigatCoordinator) -> None:
        super().__init__(coordinator)
        self._attr_unique_id = f"{coordinator.data.device_id}_rain_detected"

    @property
    def is_on(self) -> bool:
        return self.coordinator.data.rain_detected


class RigatMasterValveSensor(CoordinatorEntity[RigatCoordinator], BinarySensorEntity):
    _attr_device_class = BinarySensorDeviceClass.RUNNING
    _attr_name = "Master Valve"
    _attr_icon = "mdi:valve"

    def __init__(self, coordinator: RigatCoordinator) -> None:
        super().__init__(coordinator)
        self._attr_unique_id = f"{coordinator.data.device_id}_master_valve"

    @property
    def is_on(self) -> bool:
        return self.coordinator.data.master_valve_active
