#pragma once

#include <array>
#include <cstdint>
#include <ostream>

namespace mouse_probe {
inline bool writeHeader(std::ostream& log) {
    log << "timestamp_ms,kind,di0,di1,di2,di3,di4,di5,di6,di7,"
           "vk_left,vk_right,vk_middle,vk_x1,vk_x2,wheel_z\n" << std::flush;
    return static_cast<bool>(log);
}

inline void writePause(std::ostream& log, std::uint64_t timestamp, const char* reason) {
    log << timestamp << ',' << reason << ",,,,,,,,,,,,,,\n" << std::flush;
}

inline void writeSample(std::ostream& log, std::uint64_t timestamp, bool sampled,
                        const std::array<bool, 8>& direct, const std::array<bool, 5>& virtualKeys,
                        std::int32_t wheel) {
    log << timestamp << ',' << (sampled ? "sample" : "baseline");
    for (bool button : direct) log << ',' << button;
    for (bool button : virtualKeys) log << ',' << button;
    log << ',' << wheel << '\n' << std::flush;
}

template <typename ReleaseDevice>
bool checkLogging(const std::ostream& log, bool& acquired, bool& sampled, ReleaseDevice release) {
    if (log) return true;
    if (acquired) release();
    acquired = false;
    sampled = false;
    return false;
}
}
