#pragma once

#include <cstdint>

namespace battery {

enum class Level : uint8_t {
    Ok,
    Low,     // low-battery LED on
    Cutoff,  // shut down now; stays set once reached
};

// Low-battery and cutoff decisions from periodic pack readings. Pure logic, so it can be tested
// off-target: feed it (millivolts, now_ms) every kSampleMs.
//
// The pack sags under load (speaker, bright LEDs) and recovers at rest, so single readings are
// never acted on:
//   - Readings are averaged (exponential average over about 8 samples, ~4 s).
//   - Low turns on below kLowMv and off again only above kLowClearMv, so the LED doesn't flicker
//     around the threshold.
//   - Cutoff needs the average below kCutoffMv for kCutoffHoldMs without a break.
class Monitor {
public:
    static constexpr uint32_t kSampleMs = 500;
    static constexpr uint32_t kLowMv = 4400;       // 1.10 V per cell
    static constexpr uint32_t kLowClearMv = 4500;  // 1.125 V per cell
    static constexpr uint32_t kCutoffMv = 4000;    // 1.00 V per cell
    static constexpr uint32_t kCutoffHoldMs = 5000;

    // Starts over from one reading (0: no reading yet; the first update() seeds the average).
    void reset(uint32_t mv, uint32_t now_ms);
    // Adds a reading. 0 means the ADC read failed and is ignored.
    Level update(uint32_t mv, uint32_t now_ms);

    Level level() const;
    // Averaged pack voltage (0 before the first reading).
    uint32_t average_mv() const { return avg_q4_ >> 4; }

private:
    void judge(uint32_t now_ms);

    uint32_t avg_q4_ = 0;  // millivolts, 4 fractional bits
    bool have_ = false;
    bool low_ = false;
    bool cutoff_ = false;
    bool below_cutoff_ = false;
    uint32_t below_since_ms_ = 0;
};

}  // namespace battery
