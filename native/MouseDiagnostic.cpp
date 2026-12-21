#include "MouseDiagnostic.h"

#include <array>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>

namespace native {
namespace {
// Nioh 1.24.8.0, documented mouse state: current and previous button bytes.
constexpr std::uintptr_t MouseObjectRva = 0x1B78648;
constexpr std::uintptr_t CurrentButtons = 0x434;
constexpr std::uintptr_t PreviousButtons = 0x448;
constexpr DWORD SampleIntervalMs = 20;

struct MouseSample {
    std::array<BYTE, 8> current{};
    std::array<BYTE, 8> previous{};
    bool x1 = false;
    bool x2 = false;

    bool operator==(const MouseSample& other) const {
        return current == other.current && previous == other.previous &&
               x1 == other.x1 && x2 == other.x2;
    }
};

template<class T>
bool readLocal(std::uintptr_t address, T& value) {
    SIZE_T bytesRead = 0;
    return ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(address),
        &value, sizeof(value), &bytesRead) && bytesRead == sizeof(value);
}

bool gameFocused() {
    DWORD owner = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &owner);
    return owner == GetCurrentProcessId();
}

bool sampleMouse(std::uintptr_t base, MouseSample& sample) {
    std::uintptr_t object{};
    std::uintptr_t confirmed{};
    if (!readLocal(base + MouseObjectRva, object) || !object ||
        !readLocal(object + CurrentButtons, sample.current) ||
        !readLocal(object + PreviousButtons, sample.previous) ||
        !readLocal(base + MouseObjectRva, confirmed) || confirmed != object) {
        return false;
    }
    sample.x1 = (GetAsyncKeyState(VK_XBUTTON1) & 0x8000) != 0;
    sample.x2 = (GetAsyncKeyState(VK_XBUTTON2) & 0x8000) != 0;
    return gameFocused();
}

void writeSample(std::ofstream& log, const char* kind, const MouseSample& sample) {
    log << GetTickCount64() << ',' << kind;
    for (BYTE value : sample.current) log << ',' << static_cast<unsigned>(value);
    for (BYTE value : sample.previous) log << ',' << static_cast<unsigned>(value);
    log << ',' << sample.x1 << ',' << sample.x2 << '\n' << std::flush;
}
}

void runMouseDiagnostic(HMODULE self, const BYTE* gameBase) {
    wchar_t modulePath[MAX_PATH]{};
    const DWORD length = GetModuleFileNameW(self, modulePath, MAX_PATH);
    if (!length || length >= MAX_PATH) return;
    const auto path = std::filesystem::path(modulePath).parent_path() /
        (L"mouse-native-" + std::to_wstring(GetCurrentProcessId()) + L".csv");
    std::ofstream log(path);
    if (!log) return;

    log << "timestamp_ms,kind,";
    for (unsigned i = 0; i < 8; ++i) log << "current" << i << ',';
    for (unsigned i = 0; i < 8; ++i) log << "previous" << i << ',';
    log << "vk_x1,vk_x2\n" << std::flush;

    const auto base = reinterpret_cast<std::uintptr_t>(gameBase);
    MouseSample last{};
    bool sampled = false;
    for (;;) {
        MouseSample sample{};
        if (gameFocused() && sampleMouse(base, sample)) {
            if (!sampled || !(sample == last)) {
                writeSample(log, sampled ? "sample" : "baseline", sample);
                last = sample;
            }
            sampled = true;
        } else if (sampled) {
            log << GetTickCount64() << ",unavailable";
            for (unsigned i = 0; i < 18; ++i) log << ',';
            log << '\n' << std::flush;
            sampled = false;
        }
        if (!log) return;
        Sleep(SampleIntervalMs);
    }
}
}
