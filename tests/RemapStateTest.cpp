#include "RemapState.h"

#include <iostream>
#include <initializer_list>
#include <vector>

namespace {
struct Fixture {
    RemapState state;
    std::vector<bool> events;
    bool accept = true;

    bool update(bool active, bool sourceDown, bool targetDown = false) {
        return state.update(active, sourceDown, targetDown, [this](bool down) {
            if (!accept) return false;
            events.push_back(down);
            return true;
        });
    }

    bool expect(std::initializer_list<bool> expected, const char* name) const {
        if (events == std::vector<bool>(expected)) return true;
        std::cerr << name << ": unexpected key transitions\n";
        return false;
    }
};
}

int main() {
    bool passed = true;

    Fixture press;
    press.update(true, false);
    press.update(true, true);
    press.update(true, true, true);
    press.update(true, false, true);
    press.update(true, false);
    press.update(true, true);
    press.update(true, false, true);
    passed &= press.expect({true, false, true, false}, "press, hold, release, repeat");

    Fixture focus;
    focus.update(false, true);
    focus.update(true, true);
    focus.update(true, false);
    focus.update(true, true);
    focus.update(false, true);
    focus.update(false, true);
    focus.update(true, true);
    focus.update(true, false);
    focus.update(true, true);
    focus.update(true, false);
    passed &= focus.expect({true, false, true, false}, "focus or device loss and rearm");

    Fixture targetAlreadyDown;
    targetAlreadyDown.update(true, false, true);
    targetAlreadyDown.update(true, true, true);
    targetAlreadyDown.update(true, true, false);
    targetAlreadyDown.update(true, false);
    passed &= targetAlreadyDown.expect({}, "target already held");

    Fixture failure;
    failure.update(true, false);
    failure.accept = false;
    passed &= !failure.update(true, true);
    failure.accept = true;
    failure.update(false, false);
    passed &= failure.expect({}, "failed press owns no key");
    failure.update(true, false);
    failure.update(true, true);
    failure.accept = false;
    passed &= !failure.update(false, false);
    failure.accept = true;
    passed &= failure.update(false, false);
    passed &= failure.expect({true, false}, "failed release keeps ownership for retry");

    return passed ? 0 : 1;
}
