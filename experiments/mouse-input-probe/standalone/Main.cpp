#include "Window.h"
#include "ProbeCsv.h"
#include <dinput.h>

#include <array>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace {
constexpr std::array<int, 5> VirtualButtons{
    VK_LBUTTON, VK_RBUTTON, VK_MBUTTON, VK_XBUTTON1, VK_XBUTTON2
};
constexpr std::array<const wchar_t*, 5> VirtualButtonNames{
    L"Left", L"Right", L"Middle", L"X1", L"X2"
};

class MouseProbe {
public:
    ~MouseProbe() { close(); }

    int run() {
        return window_.run(L"Nioh 1 Mouse Input Probe",
            [this](HWND window) { return start(window); },
            [this](HWND window) { tick(window); },
            [this] { close(); return true; });
    }

private:
    bool start(HWND window) {
        wchar_t executable[32768]{};
        const DWORD length = GetModuleFileNameW(nullptr, executable,
            static_cast<DWORD>(std::size(executable)));
        if (!length || length >= std::size(executable)) return false;
        logPath_ = std::filesystem::path(executable).parent_path() /
            (L"mouse-input-" + std::to_wstring(GetCurrentProcessId()) + L"-" +
                std::to_wstring(GetTickCount64()) + L".csv");
        log_.open(logPath_);
        if (!log_) return fail(window, L"Could not create the diagnostic CSV.");
        if (!mouse_probe::writeHeader(log_)) return fail(window, L"Could not write the diagnostic CSV header.");

        HRESULT result = DirectInput8Create(GetModuleHandleW(nullptr), DIRECTINPUT_VERSION,
            IID_IDirectInput8W, reinterpret_cast<void**>(&input_), nullptr);
        if (SUCCEEDED(result)) result = input_->CreateDevice(GUID_SysMouse, &mouse_, nullptr);
        if (SUCCEEDED(result)) result = mouse_->SetDataFormat(&c_dfDIMouse2);
        if (SUCCEEDED(result)) result = mouse_->SetCooperativeLevel(window,
            DISCL_FOREGROUND | DISCL_NONEXCLUSIVE);
        if (FAILED(result)) return fail(window, L"DirectInput mouse initialization failed.");
        show(L"Click this window to begin.");
        return true;
    }

    static bool fail(HWND window, const wchar_t* message) {
        MessageBoxW(window, message, L"Mouse Input Probe", MB_OK | MB_ICONERROR);
        return false;
    }

    void close() {
        if (mouse_) {
            mouse_->Unacquire();
            mouse_->Release();
            mouse_ = nullptr;
        }
        if (input_) {
            input_->Release();
            input_ = nullptr;
        }
        if (log_.is_open()) log_.close();
    }

    void pause(const char* reason, const wchar_t* message) {
        if (acquired_) {
            mouse_->Unacquire();
            mouse_probe::writePause(log_, GetTickCount64(), reason);
        }
        acquired_ = false;
        sampled_ = false;
        if (loggingAvailable()) show(message);
    }

    bool loggingAvailable() {
        if (mouse_probe::checkLogging(log_, acquired_, sampled_, [this] { mouse_->Unacquire(); })) return true;
        show(L"Diagnostic CSV write failed. Sampling stopped. Close this window.");
        return false;
    }

    void tick(HWND window) {
        if (!loggingAvailable()) return;
        if (GetForegroundWindow() != window) {
            pause("focus_lost", L"Paused. Return focus to this window.");
            return;
        }
        if (!acquired_) {
            if (FAILED(mouse_->Acquire())) {
                show(L"Waiting for mouse acquisition.");
                return;
            }
            acquired_ = true;
        }

        DIMOUSESTATE2 state{};
        if (FAILED(mouse_->GetDeviceState(sizeof(state), &state))) {
            pause("input_lost", L"Mouse input lost. Waiting to reacquire.");
            return;
        }
        std::array<bool, 8> direct{};
        std::array<bool, 5> virtualKeys{};
        for (std::size_t i = 0; i < direct.size(); ++i)
            direct[i] = (state.rgbButtons[i] & 0x80) != 0;
        for (std::size_t i = 0; i < virtualKeys.size(); ++i)
            virtualKeys[i] = (GetAsyncKeyState(VirtualButtons[i]) & 0x8000) != 0;
        if (GetForegroundWindow() != window) {
            pause("focus_lost", L"Paused. Return focus to this window.");
            return;
        }

        if (!sampled_ || direct != direct_ || virtualKeys != virtual_ || state.lZ != 0) {
            mouse_probe::writeSample(log_, GetTickCount64(), sampled_, direct, virtualKeys, state.lZ);
            if (!loggingAvailable()) return;
            if (state.lZ != 0) lastWheel_ = state.lZ;
            direct_ = direct;
            virtual_ = virtualKeys;
            sampled_ = true;
        }
        show(L"Sampling while focused. Press and release one button at a time.");
    }

    void show(const wchar_t* status) {
        std::wostringstream text;
        text << status << L"\r\n\r\nDirectInput (0-7): ";
        for (std::size_t i = 0; i < direct_.size(); ++i)
            text << i << L'=' << direct_[i] << L' ';
        text << L"\r\nWindows: ";
        for (std::size_t i = 0; i < virtual_.size(); ++i)
            text << VirtualButtonNames[i] << L'=' << virtual_[i] << L' ';
        text << L"\r\nLast nonzero wheel delta: " << lastWheel_
            << L"\r\n\r\nHold each button for about one second, then release it.\r\n"
            << L"Test the wheel separately in each direction.\r\n\r\nCSV: " << logPath_.wstring();
        window_.show(text.str());
    }

    Window window_;
    IDirectInput8W* input_ = nullptr;
    IDirectInputDevice8W* mouse_ = nullptr;
    std::ofstream log_;
    std::filesystem::path logPath_;
    std::array<bool, 8> direct_{};
    std::array<bool, 5> virtual_{};
    LONG lastWheel_ = 0;
    bool acquired_ = false;
    bool sampled_ = false;
};
}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    MouseProbe probe;
    return probe.run();
}
