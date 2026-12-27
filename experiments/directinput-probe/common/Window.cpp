#include "Window.h"

#include <algorithm>
#include <utility>

namespace {
constexpr wchar_t ClassName[] = L"Nioh1ExtendedInputWindow";
constexpr UINT_PTR TimerId = 1;
constexpr UINT PollMilliseconds = 10;

class WindowClassRegistration {
public:
    explicit WindowClassRegistration(HINSTANCE instance) noexcept : instance_(instance) {}
    ~WindowClassRegistration() { UnregisterClassW(ClassName, instance_); }

    WindowClassRegistration(const WindowClassRegistration&) = delete;
    WindowClassRegistration& operator=(const WindowClassRegistration&) = delete;

private:
    HINSTANCE instance_;
};
}

int Window::run(const wchar_t* title, Start start, Tick tick, Stop stop) {
    tick_ = std::move(tick);
    stop_ = std::move(stop);
    previousText_.clear();
    callbackFailed_ = false;
    const HINSTANCE instance = GetModuleHandleW(nullptr);
    WNDCLASSW type{};
    type.lpfnWndProc = procedure;
    type.hInstance = instance;
    type.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    type.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    type.lpszClassName = ClassName;
    if (!RegisterClassW(&type)) return 1;
    const WindowClassRegistration registration(instance);

    HWND window = CreateWindowExW(0, ClassName, title, WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 680, 400, nullptr, nullptr, instance, this);
    if (!window) return 1;

    text_ = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE |
        WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
        10, 10, 630, 330, window, nullptr, instance, nullptr);
    if (!text_) {
        DestroyWindow(window);
        return 1;
    }
    SendMessageW(text_, WM_SETFONT, reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
    RECT area{};
    GetClientRect(window, &area);
    MoveWindow(text_, 10, 10, area.right - 20, area.bottom - 20, TRUE);

    ShowWindow(window, SW_SHOW);
    bool started = false;
    try {
        started = start(window);
    } catch (...) {
        OutputDebugStringW(L"Input experiment: startup callback failed.\n");
    }
    if (!started || !SetTimer(window, TimerId, PollMilliseconds, nullptr)) {
        requestStop();
        DestroyWindow(window);
        return 1;
    }

    messageLoopActive_ = true;
    for (;;) {
        MSG message{};
        const BOOL result = GetMessageW(&message, nullptr, 0, 0);
        if (result > 0) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
            continue;
        }

        // A quit request for a live window is subject to the same stop veto as WM_CLOSE.
        if (result == 0 && text_ && !requestStop()) continue;

        messageLoopActive_ = false;
        if (text_) {
            // A message-loop failure is terminal; attempt cleanup and report the failure.
            if (result < 0) requestStop();
            DestroyWindow(window);
        }
        return result < 0 || callbackFailed_ ? 1 : static_cast<int>(message.wParam);
    }
}

void Window::show(const std::wstring& text) {
    if (previousText_ != text && SetWindowTextW(text_, text.c_str()))
        previousText_ = text;
}

bool Window::requestStop() noexcept {
    try {
        return stop_();
    } catch (...) {
        callbackFailed_ = true;
        OutputDebugStringW(L"Input experiment: shutdown callback failed.\n");
        return false;
    }
}

LRESULT CALLBACK Window::procedure(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (message == WM_NCCREATE) {
        const auto* creation = reinterpret_cast<CREATESTRUCTW*>(lparam);
        SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(creation->lpCreateParams));
    }
    auto* self = reinterpret_cast<Window*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    if (self) {
        switch (message) {
        case WM_SIZE:
            if (self->text_) {
                MoveWindow(self->text_, 10, 10, std::max(0, static_cast<int>(LOWORD(lparam)) - 20),
                    std::max(0, static_cast<int>(HIWORD(lparam)) - 20), TRUE);
            }
            return 0;
        case WM_TIMER:
            if (wparam == TimerId && !self->callbackFailed_) {
                try {
                    self->tick_(window);
                } catch (...) {
                    self->callbackFailed_ = true;
                    KillTimer(window, TimerId);
                    OutputDebugStringW(L"Input experiment: timer callback failed.\n");
                    PostQuitMessage(1);
                }
            }
            return 0;
        case WM_CLOSE:
            if (self->requestStop()) DestroyWindow(window);
            return 0;
        case WM_DESTROY:
            KillTimer(window, TimerId);
            self->text_ = nullptr;
            if (self->messageLoopActive_) PostQuitMessage(0);
            return 0;
        }
    }
    return DefWindowProcW(window, message, wparam, lparam);
}
