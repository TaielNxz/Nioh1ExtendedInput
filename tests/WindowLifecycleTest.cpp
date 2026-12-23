#include "Window.h"

#include <iostream>

namespace {
bool runAndClose(Window& window) {
    int starts = 0;
    int stops = 0;
    const int result = window.run(L"Window lifecycle test",
        [&](HWND handle) {
            ++starts;
            return PostMessageW(handle, WM_CLOSE, 0, 0) != FALSE;
        },
        [](HWND) {},
        [&] { ++stops; return true; });
    return result == 0 && starts == 1 && stops == 1;
}

bool runWithRejectedQuit(Window& window) {
    HWND handle = nullptr;
    int stops = 0;
    bool retryPosted = false;
    const int result = window.run(L"Window quit retry test",
        [&](HWND created) {
            handle = created;
            PostQuitMessage(7);
            return true;
        },
        [](HWND) {},
        [&] {
            ++stops;
            if (stops == 1) {
                retryPosted = PostMessageW(handle, WM_CLOSE, 0, 0) != FALSE;
                return false;
            }
            return true;
        });
    return result == 0 && retryPosted && stops == 2;
}

bool runWithAcceptedQuit(Window& window) {
    int stops = 0;
    const int result = window.run(L"Window quit test",
        [](HWND) { PostQuitMessage(7); return true; },
        [](HWND) {},
        [&] { ++stops; return true; });
    MSG pending{};
    return result == 7 && stops == 1 && !PeekMessageW(&pending, nullptr, WM_QUIT, WM_QUIT, PM_NOREMOVE);
}
}

int main() {
    Window window;
    if (!runAndClose(window) || !runAndClose(window)) {
        std::cerr << "Window class must be available for consecutive runs.\n";
        return 1;
    }

    int stops = 0;
    const int rejected = window.run(L"Window startup failure test",
        [](HWND) { return false; },
        [](HWND) {},
        [&] { ++stops; return true; });
    if (rejected != 1 || stops != 1 || !runAndClose(window)) {
        std::cerr << "Failed startup must release the window and class for a later run.\n";
        return 1;
    }
    if (!runWithRejectedQuit(window) || !runWithAcceptedQuit(window) || !runAndClose(window)) {
        std::cerr << "Quit requests must respect stop refusal and release the window on acceptance.\n";
        return 1;
    }
    return 0;
}
