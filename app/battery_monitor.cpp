#include "battery_monitor.hpp"

namespace battery {

void Monitor::reset(uint32_t mv, uint32_t now_ms) {
    *this = Monitor();
    if (mv != 0) {
        avg_q4_ = mv << 4;
        have_ = true;
        judge(now_ms);
    }
}

Level Monitor::update(uint32_t mv, uint32_t now_ms) {
    if (cutoff_) {
        return Level::Cutoff;
    }
    if (mv != 0) {
        if (!have_) {
            avg_q4_ = mv << 4;
            have_ = true;
        } else {
            const int32_t diff = static_cast<int32_t>(mv << 4) - static_cast<int32_t>(avg_q4_);
            avg_q4_ = static_cast<uint32_t>(static_cast<int32_t>(avg_q4_) + diff / 8);
        }
    }
    if (have_) {
        judge(now_ms);
    }
    return level();
}

void Monitor::judge(uint32_t now_ms) {
    const uint32_t avg = average_mv();
    if (avg < kLowMv) {
        low_ = true;
    } else if (avg >= kLowClearMv) {
        low_ = false;
    }

    if (avg >= kCutoffMv) {
        below_cutoff_ = false;
    } else if (!below_cutoff_) {
        below_cutoff_ = true;
        below_since_ms_ = now_ms;
    } else if (now_ms - below_since_ms_ >= kCutoffHoldMs) {
        cutoff_ = true;
    }
}

Level Monitor::level() const {
    if (cutoff_) {
        return Level::Cutoff;
    }
    return low_ ? Level::Low : Level::Ok;
}

}  // namespace battery
