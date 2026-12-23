#include "Window.h"

#include <initializer_list>
#include <iostream>

namespace {
bool failNextMessage = false;

BOOL failingGetMessage(MSG* message, HWND window, UINT first, UINT last) {
    if (failNextMessage) {
        failNextMessage = false;
        SetLastError(ERROR_INVALID_WINDOW_HANDLE);
        return -1;
    }
    return GetMessageW(message, window, first, last);
}
}

// Substitute only the Win32 message retrieval call in this test executable.
// The test exercises the real Window implementation through its public interface.
#define GetMessageW failingGetMessage
#include "Window.cpp"
#undef GetMessageW

int main() {
    Window window;
    for (const bool allowStop : {false, true}) {
        HWND handle = nullptr;
        int stops = 0;
        failNextMessage = true;
        const int failed = window.run(L"Window message failure test",
            [&](HWND created) { handle = created; return true; },
            [](HWND) {},
            [&] { ++stops; return allowStop; });
        MSG pending{};
        if (failed != 1 || stops != 1 || IsWindow(handle) ||
            PeekMessageW(&pending, nullptr, WM_QUIT, WM_QUIT, PM_NOREMOVE)) {
            std::cerr << "Fatal failure must call cleanup once, destroy the window, return 1, and leave no quit message.\n";
            return 1;
        }

        int laterStops = 0;
        const int later = window.run(L"Window message recovery test",
            [](HWND created) { return PostMessageW(created, WM_CLOSE, 0, 0) != FALSE; },
            [](HWND) {},
            [&] { ++laterStops; return true; });
        if (later != 0 || laterStops != 1) {
            std::cerr << "The same Window must remain reusable after a fatal message failure.\n";
            return 1;
        }
    }
    return 0;
}
