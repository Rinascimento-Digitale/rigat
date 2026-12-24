#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>

namespace rigat {

constexpr size_t kNumZones = 6;
constexpr uint32_t kMinDurationS = 60;
constexpr uint32_t kMaxDurationS = 7200;
constexpr uint32_t kDefaultDurationS = 900;
constexpr uint32_t kMaxRainDelayS = 604800;  // 7 days

struct IrrigationState {
    int8_t active_zone = -1;
    uint32_t zone_remaining_s = 0;
    std::array<bool, kNumZones> zones{};
    bool master_valve_active = false;
    bool rain_detected = false;
    uint32_t rain_delay_remaining_s = 0;
    uint32_t queued_zones = 0;
    uint32_t default_duration_s = kDefaultDurationS;
    uint32_t total_runs = 0;
};

struct HardwareOutputs {
    std::array<bool, kNumZones> zone_drv{};
    bool master_valve_drv = false;
};

class IrrigationController {
  public:
    IrrigationController() = default;

    static uint32_t clamp_duration_s(uint32_t duration_s, uint32_t fallback_s = kDefaultDurationS);

    void set_default_duration_s(uint32_t duration_s);
    void set_rain_delay_s(uint32_t delay_s, uint32_t now_ms);

    bool start_zone(uint8_t zone, uint32_t duration_s, uint32_t now_ms, bool force = false);
    bool start_sequence(const std::array<uint32_t, kNumZones>& durations_s, uint32_t now_ms, bool force = false);

    void stop_zone(uint8_t zone);
    void stop_all();

    // Advance timers and process rain sensor input. Returns true when significant state changes occur.
    bool tick(uint32_t now_ms, bool raw_rain_detected);

    const IrrigationState& state() const { return state_; }
    HardwareOutputs outputs() const;

  private:
    struct QueuedRun {
        uint8_t zone;
        uint32_t duration_s;
    };

    void activate_zone_internal(uint8_t zone, uint32_t clamped_s, uint32_t now_ms, bool force);
    void clear_active_zone();
    bool is_rain_blocked() const;

    IrrigationState state_{};
    std::deque<QueuedRun> queue_{};
    uint32_t zone_start_ms_ = 0;
    uint32_t zone_duration_ms_ = 0;
    bool force_active_ = false;
    uint32_t rain_delay_start_ms_ = 0;
    uint32_t rain_delay_total_s_ = 0;
};

}  // namespace rigat
