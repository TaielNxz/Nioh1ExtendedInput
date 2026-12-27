#pragma once

#include <windows.h>
#include <functional>
#include <string>

class Window {
public:
    using Start = std::function<bool(HWND)>;
    using Tick = std::function<void(HWND)>;
    using Stop = std::function<bool()>;

    int run(const wchar_t* title, Start start, Tick tick, Stop stop);
    void show(const std::wstring& text);

private:
    static LRESULT CALLBACK procedure(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
    bool requestStop() noexcept;

    HWND text_ = nullptr;
    bool messageLoopActive_ = false;
    bool callbackFailed_ = false;
    Tick tick_;
    Stop stop_;
    std::wstring previousText_;
};
