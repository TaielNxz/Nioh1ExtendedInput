#include "MouseInput.h"

#include <iostream>
#include <limits>

namespace {
bool check(bool condition, const char* message) {
    if (!condition) std::cerr << message << '\n';
    return condition;
}
}

int main() {
    using namespace mouse;
    bool passed = true;
    MouseButtons current{};
    MouseButtons previous{};

    for (const auto selector : {XButton1, XButton2}) {
        const auto index = selector == XButton1 ? 3u : 4u;
        const auto other = selector == XButton1 ? XButton2 : XButton1;
        const auto* definition = findExtension(selector);
        passed &= check(definition && definition->buttonIndex == index &&
            definition->label == (selector == XButton1 ? "Mouse X1" : "Mouse X2"),
            "Side-button selector must have a distinct label and physical index.");

        for (unsigned before = 0; before < 2; ++before) {
            for (unsigned after = 0; after < 2; ++after) {
                previous.fill(0);
                current.fill(0);
                previous[index] = before ? 0x80 : 0;
                current[index] = after ? 0x80 : 0;
                const auto state = extensionState(selector, current, previous);
                passed &= check(state && state->down == (after != 0) &&
                    state->pressed == (!before && after) &&
                    state->released == (before && !after),
                    "State, press and release must match the physical transition.");
                const auto otherState = extensionState(other, current, previous);
                passed &= check(otherState && !otherState->down &&
                    !otherState->pressed && !otherState->released,
                    "Side buttons must remain independent.");
            }
        }
        previous.fill(0);
        current.fill(0);
        current[index] = 0x01;
        const auto lowBit = extensionState(selector, current, previous);
        passed &= check(lowBit && !lowBit->down && !lowBit->pressed,
            "Only the DirectInput button high bit indicates a pressed button.");
    }

    current.fill(0);
    previous.fill(0);
    current[3] = 0x80;
    current[4] = 0x80;
    previous[3] = 0x80;
    const auto x1 = extensionState(XButton1, current, previous);
    const auto x2 = extensionState(XButton2, current, previous);
    passed &= check(x1 && x1->down && !x1->pressed && x2 && x2->down && x2->pressed,
        "One side button can start while the other is already held.");

    for (std::uint32_t original = 0; original < OriginalSelectorCount; ++original) {
        passed &= check(!findExtension(original) &&
            !extensionState(original, current, previous),
            "The original selectors must remain the responsibility of the game.");
    }
    for (const auto invalid : {SelectorCount, std::numeric_limits<std::uint32_t>::max()}) {
        passed &= check(!findExtension(invalid) && !extensionState(invalid, current, previous),
            "Unsupported selectors must be rejected.");
    }

    SelectorConsumption consumption;
    for (std::uint32_t selector = 0; selector < SelectorCount; ++selector)
        passed &= check(consumption.available(selector), "Every supported selector starts available.");
    passed &= check(consumption.consume(XButton1) && !consumption.available(XButton1) &&
        consumption.available(XButton2), "Consuming one side button must not consume the other.");
    for (std::uint32_t selector = 0; selector < OriginalSelectorCount; ++selector) {
        passed &= check(consumption.available(selector) && consumption.consume(selector) &&
            !consumption.available(selector), "All original selectors must retain independent consumption state.");
    }
    passed &= check(consumption.consume(XButton2) && !consumption.available(XButton2),
        "Both new selectors must be safely consumable.");
    passed &= check(!consumption.available(SelectorCount) && !consumption.consume(SelectorCount) &&
        !consumption.available(std::numeric_limits<std::uint32_t>::max()) &&
        !consumption.consume(std::numeric_limits<std::uint32_t>::max()),
        "Invalid or unassigned selectors must never access consumption storage.");
    const SelectorConsumption nextPass;
    passed &= check(nextPass.available(XButton1) && nextPass.available(XButton2),
        "A new arbitration pass must start with both side buttons available.");
    return passed ? 0 : 1;
}
