#include "Window.h"

#include <initializer_list>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {
bool failNextMessage = false;
int textAttempts = 0;

BOOL failingSetWindowText(HWND window, const wchar_t* text) {
    if (++textAttempts == 1) {
        SetLastError(ERROR_INVALID_WINDOW_HANDLE);
        return FALSE;
    }
    return SetWindowTextW(window, text);
}

BOOL failingGetMessage(MSG* message, HWND window, UINT first, UINT last) {
    if (failNextMessage) {
        failNextMessage = false;
        SetLastError(ERROR_INVALID_WINDOW_HANDLE);
        return -1;
    }
    return GetMessageW(message, window, first, last);
}
}

// Exercise the real Window through its public interface with controlled Win32 failures.
#define GetMessageW failingGetMessage
#define SetWindowTextW failingSetWindowText
#include "Window.cpp"
#undef SetWindowTextW
#undef GetMessageW

int testCallbackFailures() {
    Window window;
    HWND handle{};
    int stops = 0;
    try {
        const int startFailure = window.run(L"Window start exception test",
            [&](HWND created) -> bool {
                handle = created;
                throw std::runtime_error("start failed");
            },
            [](HWND) {},
            [&] { ++stops; return true; });
        if (startFailure != 1 || stops != 1 || IsWindow(handle)) {
            std::cerr << "A startup exception must clean up and return failure.\n";
            return 1;
        }
    } catch (...) {
        std::cerr << "A startup exception escaped the window.\n";
        return 1;
    }

    stops = 0;
    int ticks = 0;
    const int tickFailure = window.run(L"Window callback exception test",
        [&](HWND created) { handle = created; return true; },
        [&](HWND) {
            ++ticks;
            throw std::runtime_error("tick failed");
        },
        [&] {
            if (++stops == 1) {
                PostMessageW(handle, WM_CLOSE, 0, 0);
                throw std::runtime_error("stop failed");
            }
            return true;
        });
    MSG pending{};
    if (tickFailure != 1 || ticks != 1 || stops != 2 || IsWindow(handle) ||
        PeekMessageW(&pending, nullptr, WM_QUIT, WM_QUIT, PM_NOREMOVE)) {
        std::cerr << "A timer exception must stop polling and let failed cleanup be retried.\n";
        return 1;
    }
    return 0;
}

int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "callbacks") return testCallbackFailures();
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
    bool textShown = false;
    const int shown = window.run(L"Window text recovery test",
        [&](HWND created) {
            window.show(L"Retry this text");
            window.show(L"Retry this text");
            window.show(L"Retry this text");
            wchar_t text[32]{};
            const HWND edit = FindWindowExW(created, nullptr, L"EDIT", nullptr);
            textShown = GetWindowTextW(edit, text, 32) > 0 && std::wstring(text) == L"Retry this text";
            return PostMessageW(created, WM_CLOSE, 0, 0) != FALSE;
        },
        [](HWND) {},
        [] { return true; });
    if (shown != 0 || !textShown || textAttempts != 2) {
        std::cerr << "The same text must retry after failure and skip updates after success.\n";
        return 1;
    }
    return 0;
}
