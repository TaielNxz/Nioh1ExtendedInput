#include "Keyboard.h"
#include "RemapState.h"
#include "Window.h"

#include <cwchar>

namespace {
bool isGameWindow(HWND window) {
    DWORD processId = 0;
    GetWindowThreadProcessId(window, &processId);
    if (processId == 0) return false;

    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, processId);
    if (!process) return false;
    wchar_t path[1024]{};
    DWORD length = static_cast<DWORD>(std::size(path));
    const bool found = QueryFullProcessImageNameW(process, 0, path, &length) != FALSE;
    CloseHandle(process);
    if (!found) return false;

    const wchar_t* filename = std::wcsrchr(path, L'\\');
    return _wcsicmp(filename ? filename + 1 : path, L"nioh.exe") == 0;
}

bool sendW(bool down) {
    INPUT event{};
    event.type = INPUT_KEYBOARD;
    event.ki.wScan = DIK_W;
    event.ki.dwFlags = KEYEVENTF_SCANCODE | (down ? 0 : KEYEVENTF_KEYUP);
    return SendInput(1, &event, sizeof(event)) == 1;
}

class Remapper {
public:
    int run() {
        return window_.run(L"Nioh1ExtendedInput v1 - DIK_GRAVE to W",
            [this](HWND hwnd) { return start(hwnd); },
            [this](HWND) { tick(); },
            [this] { return stop(); });
    }

private:
    bool start(HWND hwnd) {
        const HRESULT result = keyboard_.open(hwnd, DISCL_BACKGROUND | DISCL_NONEXCLUSIVE, false);
        if (FAILED(result)) {
            MessageBoxW(hwnd, L"DirectInput keyboard initialization failed.", L"Nioh1ExtendedInput", MB_OK | MB_ICONERROR);
            return false;
        }
        display(L"Ready. Focus nioh.exe, then release DIK_GRAVE to arm the remapping.");
        return true;
    }

    void tick() {
        if (pausedAfterFailure_) return;
        const HWND foreground = GetForegroundWindow();
        if (!foreground || !isGameWindow(foreground)) {
            suspendSampling();
            if (!release()) {
                fail();
                return;
            }
            display(L"Waiting for nioh.exe in the foreground.");
            return;
        }

        if (!acquired_) {
            if (GetTickCount64() < retryAt_) return;
            retryAt_ = GetTickCount64() + 500;
            if (FAILED(keyboard_.acquire())) {
                display(L"Nioh is focused. Waiting for DirectInput keyboard acquisition.");
                return;
            }
            acquired_ = true;
        }

        std::array<BYTE, 256> keys{};
        if (FAILED(keyboard_.readState(keys)) || GetForegroundWindow() != foreground) {
            suspendSampling();
            if (!release()) {
                fail();
                return;
            }
            display(L"Input or focus changed. Waiting to rearm.");
            return;
        }

        const bool graveDown = (keys[DIK_GRAVE] & 0x80) != 0;
        const bool wDown = (keys[DIK_W] & 0x80) != 0;
        if (!state_.update(true, graveDown, wDown, [this, foreground](bool down) {
            if (down && GetForegroundWindow() != foreground) return false;
            return emit(down);
        })) {
            fail();
            return;
        }
        display(graveDown ? L"Nioh is focused. DIK_GRAVE is down." : L"Nioh is focused. DIK_GRAVE is up.");
    }

    void suspendSampling() {
        if (acquired_) {
            keyboard_.unacquire();
            acquired_ = false;
        }
    }

    bool emit(bool down) {
        if (!sendW(down)) return false;
        if (down) ++presses_;
        else ++releases_;
        return true;
    }

    bool release() {
        return state_.update(false, false, false, [this](bool down) { return emit(down); });
    }

    void fail() {
        pausedAfterFailure_ = true;
        suspendSampling();
        const bool released = release();
        display(released ? L"Input delivery failed or focus changed. Close and reopen to retry."
                         : L"W release failed. Close this window to retry the release.");
    }

    bool stop() {
        pausedAfterFailure_ = true;
        if (!release()) {
            display(L"W release failed. Close the window again to retry.");
            return false;
        }
        keyboard_.close();
        return true;
    }

    void display(const wchar_t* status) {
        window_.show(std::wstring(status) + L"\r\n\r\n"
            L"DIK_GRAVE (0x29) -> DIK_W (0x11)\r\n"
            L"Use the existing W movement assignment in Nioh.\r\n"
            L"W transitions accepted by Windows: " + std::to_wstring(presses_) + L" down / " +
            std::to_wstring(releases_) + L" up\r\n"
            L"The source key is observed only while nioh.exe is focused.\r\n"
            L"The physical W key must be released before pressing DIK_GRAVE.\r\n"
            L"Close this window to disable the remapping.");
    }

    Window window_;
    Keyboard keyboard_;
    RemapState state_;
    ULONGLONG retryAt_ = 0;
    unsigned presses_ = 0;
    unsigned releases_ = 0;
    bool acquired_ = false;
    bool pausedAfterFailure_ = false;
};
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    Remapper remapper;
    return remapper.run();
}
