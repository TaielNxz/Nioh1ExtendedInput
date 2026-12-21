#include "Keyboard.h"
#include "Window.h"

#include <deque>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace {
class Probe {
public:

    // Init the app
    int run() {
        return window_.run(L"Nioh 1 DirectInput diagnostic",
            [this](HWND hwnd) { return start(hwnd); },
            [this](HWND hwnd) { tick(hwnd); },
            [this] { keyboard_.close(); return true; });
    }

private:

    // Initialize DirectInput keyboard and create a CSV log file for recording events.
    bool start(HWND hwnd) {
        wchar_t executable[32768]{};
        const DWORD length = GetModuleFileNameW(nullptr, executable, static_cast<DWORD>(std::size(executable)));
        if (length == 0 || length >= std::size(executable)) return false;
        logPath_ = std::filesystem::path(executable).parent_path() /
            (L"directinput-" + std::to_wstring(GetCurrentProcessId()) + L"-" +
                std::to_wstring(GetTickCount64()) + L".csv");
        log_.open(logPath_);
        if (!log_) {
            MessageBoxW(hwnd, L"Could not create the diagnostic CSV beside this executable.",
                L"DirectInput diagnostic", MB_OK | MB_ICONERROR);
            return false;
        }
        log_ << "kind,timestamp_ms,sequence,offset,data,edge\n";

        const HRESULT result = keyboard_.open(hwnd, DISCL_FOREGROUND | DISCL_NONEXCLUSIVE, true);
        if (FAILED(result)) {
            log_ << "initialization_failed,,,,,\n";
            MessageBoxW(hwnd, L"DirectInput keyboard initialization failed.", L"DirectInput diagnostic", MB_OK | MB_ICONERROR);
            return false;
        }
        display(L"Keyboard initialized. Click this window and press the test keys.");
        log_ << "initialized,,,,,\n" << std::flush;
        return true;
    }

    // Poll the DirectInput keyboard for events, handle focus changes, and log the events to the CSV file.
    void tick(HWND hwnd) {
        if (GetForegroundWindow() != hwnd) {
            if (acquired_) {
                keyboard_.unacquire();
                acquired_ = false;
                log_ << "focus_lost,,,,,\n" << std::flush;
            }
            display(L"Paused. Return focus to this diagnostic window.");
            return;
        }

        if (!acquired_) {
            if (GetTickCount64() < retryAt_) return;
            retryAt_ = GetTickCount64() + 500;
            const HRESULT result = keyboard_.acquire();
            if (FAILED(result)) {
                display(L"Waiting for DirectInput keyboard acquisition.");
                return;
            }
            acquired_ = true;
            log_ << "acquired,,,,,\n" << std::flush;
        }

        std::array<DIDEVICEOBJECTDATA, 32> events{};
        DWORD count = static_cast<DWORD>(events.size());
        const HRESULT result = keyboard_.readEvents(events.data(), count);
        if (GetForegroundWindow() != hwnd) {
            keyboard_.unacquire();
            acquired_ = false;
            log_ << "focus_lost,,,,,\n" << std::flush;
            display(L"Paused. Return focus to this diagnostic window.");
            return;
        }
        if (FAILED(result)) {
            keyboard_.unacquire();
            acquired_ = false;
            log_ << "input_lost,,,,,\n" << std::flush;
            display(L"Input lost. Attempting to reacquire while focused.");
            return;
        }
        if (result == DI_BUFFEROVERFLOW) {
            ++overflows_;
            log_ << "buffer_overflow,,,,,\n";
        }
        for (DWORD index = 0; index < count; ++index) record(events[index]);
        log_.flush();
        display(log_ ? L"Receiving buffered DirectInput events while focused."
                     : L"CSV write failed. This run cannot provide complete logged evidence.");
    }

    // Record a single DirectInput event, updating counters and logging the event to the CSV file.
    void record(const DIDEVICEOBJECTDATA& event) {
        const bool pressed = (event.dwData & 0x80) != 0;
        if (event.dwOfs == DIK_GRAVE) {
            if (pressed) ++graveDown_;
            else ++graveUp_;
        }

        log_ << "event," << event.dwTimeStamp << ',' << event.dwSequence << ",0x"
            << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << event.dwOfs << ",0x"
            << std::setw(2) << event.dwData << std::dec << ',' << (pressed ? "down" : "up") << '\n';

        std::wostringstream line;
        line << L"0x" << std::hex << std::uppercase << std::setw(2) << std::setfill(L'0')
            << event.dwOfs << (pressed ? L" DOWN" : L" UP");
        if (event.dwOfs == DIK_GRAVE) line << L"  DIK_GRAVE";
        else if (event.dwOfs == DIK_W) line << L"  DIK_W";
        else if (event.dwOfs == DIK_BACKSLASH) line << L"  DIK_BACKSLASH";
        else if (event.dwOfs == DIK_OEM_102) line << L"  DIK_OEM_102";
        recent_.push_back(line.str());
        if (recent_.size() > 10) recent_.pop_front();
    }

    // Display the current status and recent events in the diagnostic window.
    void display(const wchar_t* status) {
        std::wostringstream text;
        text << status << L"\r\n\r\n"
            << L"Press the physical key left of 1, then release it.\r\n"
            << L"Control: W (0x11). Other candidates: 0x2B and 0x56.\r\n"
            << L"DIK_GRAVE (0x29): " << graveDown_ << L" down / " << graveUp_ << L" up\r\n"
            << L"Buffer overflows: " << overflows_ << L"\r\n\r\n";
        for (const auto& event : recent_) text << event << L"\r\n";
        text << L"\r\nCSV: " << logPath_.wstring();
        window_.show(text.str());
    }

    Window window_;
    Keyboard keyboard_;
    std::ofstream log_;
    std::filesystem::path logPath_;
    std::deque<std::wstring> recent_;
    ULONGLONG retryAt_ = 0;
    unsigned graveDown_ = 0;
    unsigned graveUp_ = 0;
    unsigned overflows_ = 0;
    bool acquired_ = false;
};
}

// Entry point for the Windows application. Initializes and runs the Probe instance.
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    Probe probe;
    return probe.run();
}
