#include "irrigation_controller.h"

#include <algorithm>

namespace rigat {

uint32_t IrrigationController::clamp_duration_s(uint32_t duration_s, uint32_t fallback_s) {
    uint32_t target = (duration_s == 0U) ? fallback_s : duration_s;
    if (target < kMinDurationS) {
        return kMinDurationS;
    }
    if (target > kMaxDurationS) {
        return kMaxDurationS;
    }
    return target;
}

void IrrigationController::set_default_duration_s(uint32_t duration_s) {
    state_.default_duration_s = clamp_duration_s(duration_s, kDefaultDurationS);
}

void IrrigationController::set_rain_delay_s(uint32_t delay_s, uint32_t now_ms) {
    if (delay_s > kMaxRainDelayS) {
        delay_s = kMaxRainDelayS;
    }
    rain_delay_start_ms_ = now_ms;
    rain_delay_total_s_ = delay_s;
    state_.rain_delay_remaining_s = delay_s;

    if (delay_s > 0U && state_.active_zone >= 0 && !force_active_) {
        stop_all();
    }
}

bool IrrigationController::is_rain_blocked() const {
    return state_.rain_detected || (state_.rain_delay_remaining_s > 0U);
}

void IrrigationController::clear_active_zone() {
    state_.zones.fill(false);
    state_.active_zone = -1;
    state_.zone_remaining_s = 0;
    state_.master_valve_active = false;
    zone_duration_ms_ = 0;
    force_active_ = false;
}

void IrrigationController::activate_zone_internal(uint8_t zone, uint32_t clamped_s, uint32_t now_ms, bool force) {
    // Enforce strict single-zone mutual exclusion
    state_.zones.fill(false);
    state_.zones[zone] = true;
    state_.active_zone = static_cast<int8_t>(zone);
    state_.master_valve_active = true;
    state_.zone_remaining_s = clamped_s;
    state_.total_runs++;

    zone_start_ms_ = now_ms;
    zone_duration_ms_ = clamped_s * 1000U;
    force_active_ = force;
}

bool IrrigationController::start_zone(uint8_t zone, uint32_t duration_s, uint32_t now_ms, bool force) {
    if (zone >= kNumZones) {
        return false;
    }
    if (!force && is_rain_blocked()) {
        return false;
    }
    queue_.clear();
    state_.queued_zones = 0;

    const uint32_t clamped = clamp_duration_s(duration_s, state_.default_duration_s);
    activate_zone_internal(zone, clamped, now_ms, force);
    return true;
}

bool IrrigationController::start_sequence(const std::array<uint32_t, kNumZones>& durations_s,
                                          uint32_t now_ms,
                                          bool force) {
    if (!force && is_rain_blocked()) {
        return false;
    }

    std::deque<QueuedRun> next_queue;
    for (uint8_t i = 0; i < kNumZones; ++i) {
        if (durations_s[i] > 0U) {
            next_queue.push_back(QueuedRun{i, clamp_duration_s(durations_s[i], state_.default_duration_s)});
        }
    }
    if (next_queue.empty()) {
        return false;
    }

    QueuedRun first = next_queue.front();
    next_queue.pop_front();
    queue_ = std::move(next_queue);
    state_.queued_zones = static_cast<uint32_t>(queue_.size());

    activate_zone_internal(first.zone, first.duration_s, now_ms, force);
    return true;
}

void IrrigationController::stop_zone(uint8_t zone) {
    if (zone >= kNumZones) {
        return;
    }
    // Remove matching zone from pending queue if present
    queue_.erase(
        std::remove_if(queue_.begin(), queue_.end(), [zone](const QueuedRun& item) { return item.zone == zone; }),
        queue_.end());
    state_.queued_zones = static_cast<uint32_t>(queue_.size());

    if (state_.active_zone == static_cast<int8_t>(zone)) {
        clear_active_zone();
    }
}

void IrrigationController::stop_all() {
    queue_.clear();
    state_.queued_zones = 0;
    clear_active_zone();
}

bool IrrigationController::tick(uint32_t now_ms, bool raw_rain_detected) {
    bool changed = false;

    if (raw_rain_detected != state_.rain_detected) {
        state_.rain_detected = raw_rain_detected;
        changed = true;
    }

    if (rain_delay_total_s_ > 0U) {
        const uint32_t elapsed_s = (now_ms - rain_delay_start_ms_) / 1000U;
        if (elapsed_s >= rain_delay_total_s_) {
            rain_delay_total_s_ = 0;
            state_.rain_delay_remaining_s = 0;
            changed = true;
        } else {
            state_.rain_delay_remaining_s = rain_delay_total_s_ - elapsed_s;
        }
    }

    if (is_rain_blocked() && state_.active_zone >= 0 && !force_active_) {
        stop_all();
        return true;
    }

    if (state_.active_zone >= 0) {
        const uint32_t elapsed_ms = now_ms - zone_start_ms_;
        if (elapsed_ms >= zone_duration_ms_) {
            if (!queue_.empty() && (force_active_ || !is_rain_blocked())) {
                QueuedRun next = queue_.front();
                queue_.pop_front();
                state_.queued_zones = static_cast<uint32_t>(queue_.size());
                activate_zone_internal(next.zone, next.duration_s, now_ms, force_active_);
                changed = true;
            } else {
                stop_all();
                changed = true;
            }
        } else {
            const uint32_t rem_ms = zone_duration_ms_ - elapsed_ms;
            state_.zone_remaining_s = (rem_ms + 999U) / 1000U;
        }
    }

    return changed;
}

HardwareOutputs IrrigationController::outputs() const {
    HardwareOutputs out;
    out.zone_drv = state_.zones;
    out.master_valve_drv = state_.master_valve_active;
    return out;
}

}  // namespace rigat
