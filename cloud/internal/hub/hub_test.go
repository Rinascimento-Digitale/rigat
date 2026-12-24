package hub

import (
	"encoding/json"
	"errors"
	"testing"
)

func TestHubLifecycleAndCommand(t *testing.T) {
	h := New()

	var received []byte
	h.Register("rigat-1234", func(payload []byte) error {
		received = append([]byte(nil), payload...)
		return nil
	})

	h.UpdateState(DeviceState{
		DeviceID:          "rigat-1234",
		ActiveZone:        2,
		ZoneRemainingS:    540,
		Zones:             [6]bool{false, false, true, false, false, false},
		MasterValveActive: true,
		RainDetected:      false,
		DefaultDurationS:  900,
		TotalRuns:         5,
	})

	list := h.List()
	if len(list) != 1 {
		t.Fatalf("expected 1 device, got %d", len(list))
	}
	if !list[0].Online || list[0].ActiveZone != 2 || !list[0].MasterValveActive || list[0].TotalRuns != 5 {
		t.Fatalf("unexpected device state: %+v", list[0])
	}

	if err := h.SendCommand("rigat-1234", map[string]any{"start_zone": 1, "duration_s": 600}); err != nil {
		t.Fatalf("SendCommand failed: %v", err)
	}

	var decoded map[string]any
	if err := json.Unmarshal(received, &decoded); err != nil {
		t.Fatalf("invalid json sent to device: %v", err)
	}
	if decoded["start_zone"] != float64(1) || decoded["duration_s"] != float64(600) {
		t.Fatalf("unexpected command payload: %+v", decoded)
	}

	h.Unregister("rigat-1234")
	err := h.SendCommand("rigat-1234", map[string]any{"stop_all": true})
	if !errors.Is(err, ErrDeviceOffline) {
		t.Fatalf("expected ErrDeviceOffline, got %v", err)
	}
}
