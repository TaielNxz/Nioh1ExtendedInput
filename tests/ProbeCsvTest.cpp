#include "ProbeCsv.h"

#include <iostream>
#include <sstream>

namespace {
class FailingBuffer : public std::stringbuf {
public:
    bool failWrites = false;
    bool failFlush = false;

protected:
    std::streamsize xsputn(const char* text, std::streamsize count) override {
        return failWrites ? 0 : std::stringbuf::xsputn(text, count);
    }

    int sync() override { return failFlush ? -1 : std::stringbuf::sync(); }
};

bool check(bool condition, const char* message) {
    if (!condition) std::cerr << message << '\n';
    return condition;
}
}

int main() {
    const std::array<bool, 8> direct{true, false, true, false, false, false, true, false};
    const std::array<bool, 5> virtualKeys{false, true, false, true, false};
    std::ostringstream valid;
    bool passed = check(mouse_probe::writeHeader(valid), "Write the diagnostic header.");
    mouse_probe::writeSample(valid, 42, false, direct, virtualKeys, -120);
    mouse_probe::writeSample(valid, 43, true, direct, virtualKeys, 120);
    mouse_probe::writePause(valid, 44, "focus_lost");
    passed &= check(valid.str() ==
        "timestamp_ms,kind,di0,di1,di2,di3,di4,di5,di6,di7,vk_left,vk_right,vk_middle,vk_x1,vk_x2,wheel_z\n"
        "42,baseline,1,0,1,0,0,0,1,0,0,1,0,1,0,-120\n"
        "43,sample,1,0,1,0,0,0,1,0,0,1,0,1,0,120\n"
        "44,focus_lost,,,,,,,,,,,,,,\n", "Preserve the existing CSV format.");

    FailingBuffer headerBuffer;
    headerBuffer.failFlush = true;
    std::ostream headerLog(&headerBuffer);
    passed &= check(!mouse_probe::writeHeader(headerLog), "Reject a failed header flush.");

    FailingBuffer sampleBuffer;
    std::ostream sampleLog(&sampleBuffer);
    bool acquired = true;
    bool sampled = true;
    int releases = 0;
    const auto release = [&] { ++releases; };
    passed &= check(mouse_probe::checkLogging(sampleLog, acquired, sampled, release) &&
                    acquired && sampled && releases == 0, "Healthy logging preserves sampling.");
    sampleBuffer.failWrites = true;
    mouse_probe::writeSample(sampleLog, 44, true, direct, virtualKeys, 0);
    passed &= check(!mouse_probe::checkLogging(sampleLog, acquired, sampled, release) &&
                    !acquired && !sampled && releases == 1, "A failed sample stops and releases sampling.");
    passed &= check(!mouse_probe::checkLogging(sampleLog, acquired, sampled, release) && releases == 1,
                    "Further ticks must remain stopped without releasing twice.");

    FailingBuffer pauseBuffer;
    pauseBuffer.failFlush = true;
    std::ostream pauseLog(&pauseBuffer);
    mouse_probe::writePause(pauseLog, 45, "input_lost");
    passed &= check(!mouse_probe::checkLogging(pauseLog, acquired, sampled, release) &&
                    !acquired && !sampled && releases == 1, "A failed pause record must keep sampling stopped.");
    return passed ? 0 : 1;
}
