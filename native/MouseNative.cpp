#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <MinHook.h>
#include "MouseNative.h"
#include "MouseInput.h"

#include <array>
#include <cstring>
#include <string_view>

extern "C" {
alignas(4) volatile LONG MouseNativeReady = 0;
void* MouseCaptureOriginal = nullptr;
void* MouseCaptureNext = nullptr;
void* MouseCaptureDone = nullptr;
void* MousePriorityInitOriginal = nullptr;
void* MousePriorityInitDone = nullptr;
void* MousePriorityMarkOriginal = nullptr;
void* MousePriorityMarkValid = nullptr;
void* MousePriorityMarkSkip = nullptr;
void* MousePriorityCheckOriginal = nullptr;
void* MousePriorityCheckValid = nullptr;
void* MousePriorityCheckSkip = nullptr;
void* MousePriorityOriginal = nullptr;
void* MouseLabelHelperOriginal = nullptr;
void* MouseLabelHelperDone = nullptr;
void* MouseLabelHelperInvalid = nullptr;
void* MouseLabelCaptureOriginal = nullptr;
void* MouseLabelCaptureDone = nullptr;
void* MouseLabelRowOriginal = nullptr;
void* MouseLabelRowDone = nullptr;
wchar_t MouseLabelX1[32]{};
wchar_t MouseLabelX2[32]{};
wchar_t MouseLabelEmpty[1]{};

void MouseCaptureGate();
void MousePriorityInitGate();
void MousePriorityMarkGate();
void MousePriorityCheckGate();
void MouseLabelHelperGate();
void MouseLabelCaptureGate();
void MouseLabelRowGate();
}

namespace native {
namespace {
static_assert(mouse::OriginalSelectorCount == 9 && mouse::XButton1 == 9 &&
              mouse::XButton2 == 10 && mouse::SelectorCount == 11);

using Query = bool (*)(const void*, std::uint32_t);
using Activity = bool (*)(const void*);
void* originalDown{};
void* originalPressed{};
void* originalReleased{};
void* originalActivity{};
thread_local bool priorityPassReady = false;

bool ready() {
    return InterlockedCompareExchange(&MouseNativeReady, 0, 0) != 0;
}

// The readiness decision is captured at the entry of the native arbitration
// routine. A pass already in flight during activation must never consult the
// two additional slots.
struct PriorityPassScope {
    explicit PriorityPassScope(bool active) : previous(priorityPassReady) {
        priorityPassReady = active;
    }
    ~PriorityPassScope() { priorityPassReady = previous; }
    bool previous;
};

bool focused() {
    DWORD owner = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &owner);
    return owner == GetCurrentProcessId();
}

std::optional<mouse::ButtonState> sideState(const void* object, std::uint32_t selector) {
    if (!object || !mouse::findExtension(selector) || !focused()) return std::nullopt;
    mouse::MouseButtons current{};
    mouse::MouseButtons previous{};
    const auto* bytes = static_cast<const unsigned char*>(object);
    std::memcpy(current.data(), bytes + 0x434, current.size());
    std::memcpy(previous.data(), bytes + 0x448, previous.size());
    return mouse::extensionState(selector, current, previous);
}

bool query(const void* object, std::uint32_t selector, void* original,
           bool mouse::ButtonState::* member) {
    if (!ready() || selector < mouse::OriginalSelectorCount)
        return reinterpret_cast<Query>(original)(object, selector);
    const auto state = sideState(object, selector);
    return state && ((*state).*member);
}

bool down(const void* object, std::uint32_t selector) {
    return query(object, selector, originalDown, &mouse::ButtonState::down);
}
bool pressed(const void* object, std::uint32_t selector) {
    return query(object, selector, originalPressed, &mouse::ButtonState::pressed);
}
bool released(const void* object, std::uint32_t selector) {
    return query(object, selector, originalReleased, &mouse::ButtonState::released);
}

bool activity(const void* object) {
    if (reinterpret_cast<Activity>(originalActivity)(object)) return true;
    if (!ready()) return false;
    const auto x1 = sideState(object, mouse::XButton1);
    const auto x2 = sideState(object, mouse::XButton2);
    return (x1 && x1->pressed) || (x2 && x2->pressed);
}

template<std::size_t N>
bool copyLabel(wchar_t (&output)[N], std::uint32_t selector) {
    const auto* definition = mouse::findExtension(selector);
    if (!definition || definition->label.empty() || definition->label.size() >= N) return false;
    for (std::size_t i = 0; i < definition->label.size(); ++i)
        output[i] = static_cast<wchar_t>(definition->label[i]);
    output[definition->label.size()] = L'\0';
    return true;
}

struct Signature {
    std::uintptr_t rva;
    std::string_view bytes;
};

// Verify both the targeted instructions and the execution boundaries on
// Nioh 1.24.8.0, including the priority stack slot and native cookie location.
using namespace std::string_view_literals;
constexpr Signature signatures[] = {
    {0xE650D0, "\x48\x89\x5c\x24\x08\x48\x89\x74\x24\x10\x57\x48\x83\xec\x20"sv},
    {0xE65430, "\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x48\x8b\xd9\x48\x63\xfa"sv},
    {0xE65570, "\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x48\x8b\xd9\x48\x63\xfa"sv},
    {0xE65700, "\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x48\x8b\xd9\x48\x63\xfa"sv},
    {0xBCE978, "\x83\xff\x04\x72\x1b\x8b\xd7\x48\x8b\xce\xe8\x79\x6d\x29\x00\x84"sv},
    {0xBCE998, "\xff\xc7\x83\xff\x09\x72\xd9\x44\x38\x3d\x32\x6d\xf7\x00\x74\x3c\x41"sv},
    {0xE68670, "\x40\x53\x57\x41\x55\x41\x57\x48\x83\xec\x58\x48\x8b\x05\x16\xf9\x98\x00\x48\x33\xc4\x48\x89\x44\x24\x38"sv},
    {0xE68751, "\x48\xb8\x01\x01\x01\x01\x01\x01\x01\x01\x41\xbe\x03\x00\x00\x00\x48\x89\x44\x24\x28\x88\x44\x24\x30\x66\x0f\x1f\x44\x00\x00\x41\x8b\xd6"sv},
    {0xE68803, "\x48\x83\xfd\x09\x0f\x83\x9b\x02\x00\x00\x44\x8b\xc7\xc6\x44\x2c\x28\x00\x41\x8b\xd6\x49\x8b\xcf\xe8"sv},
    {0xE688CD, "\xff\xc7\x41\x3b\xfc\x0f\x82\xb8\xfe\xff\xff\x41"sv},
    {0xE6893A, "\x83\xfe\xff\x0f\x84\xfb\x00\x00\x00\x80\x7c\x34\x28\x00\x0f\x84\xf0\x00\x00\x00\x44"sv},
    {0xE68A3E, "\xff\xc7\x3b\xfd\x0f\x82\xc8\xfe\xff\xff\x41\xff"sv},
    {0xBCA925, "\x32\xc0\x48\x8b\x5c\x24\x30\x48\x83\xc4\x20\x5f\xc3"sv},
    {0xBCA932, "\x48\x63\xc2\x48\x8d\x0d\x74\x8c\x69\x00\x8b\x14\x81\x48\x8b\x0d\xe2\x4a\xcd\x00\xe8\x75\xdc\x26\x00\x4c\x8b\xc8\x4c\x8d\x05\xd3\x68\x5e\x00\x48\x8b"sv},
    // Verify the authoritative selector loads in both inline name paths.
    {0xBCE9E4, "\x48\x63\xbb\x38\x01\x00\x00\x4c\x8d\x25\x0e\x16\x43\xff"sv},
    {0xBCEA3F, "\x41\x8b\x94\xbc\xb0\x35\x26\x01\x48\x8b\x0d\xda\x09\xcd\x00\xe8\x6d\x9b\x26\x00\x4c\x8b\xc8\x4c\x8d\x05\xcb\x27\x5e\x00\xba\x80\x00\x00\x00"sv},
    {0xBCF604, "\x48\x8d\x42\x0c\x48\x6b\xc8\x1c\x48\x6b\xc2\x1c\x4e\x63\x0c\x29\x42\x8b\xbc\x28\x54\x01\x00\x00"sv},
    {0xBCF62E, "\x42\x8b\x94\x89\xb0\x35\x26\x01\x48\x8b\x0d\xeb\xfd\xcc\x00\xe8\x7e\x8f\x26\x00\x4c\x8b\xc8\x4c\x8d\x05\xdc\x1b\x5e\x00\xba\x80\x00\x00\x00"sv}
};

bool matches(const unsigned char* base, const Signature& signature) {
    const auto* address = base + signature.rva;
    MEMORY_BASIC_INFORMATION page{};
    return VirtualQuery(address, &page, sizeof page) && page.State == MEM_COMMIT &&
        (page.Protect == PAGE_EXECUTE_READ || page.Protect == PAGE_EXECUTE_READWRITE ||
         page.Protect == PAGE_EXECUTE_WRITECOPY) &&
        address + signature.bytes.size() <= static_cast<const unsigned char*>(page.BaseAddress) +
                                          page.RegionSize &&
        std::memcmp(address, signature.bytes.data(), signature.bytes.size()) == 0;
}

struct Hook {
    std::uintptr_t rva;
    void* detour;
    void** original;
};

// Leave the verified keyboard hooks alone if any mouse hook fails. A disabled
// readiness flag keeps already-created mouse detours on their original paths.
void rollback(const unsigned char* base, const Hook* hooks, std::size_t count) {
    while (count) {
        const auto& hook = hooks[--count];
        auto* target = const_cast<unsigned char*>(base + hook.rva);
        const auto result = MH_DisableHook(target);
        if (result == MH_OK || result == MH_ERROR_DISABLED)
            MH_RemoveHook(target);
    }
}
}

extern "C" bool MousePriorityPassReady() noexcept {
    return priorityPassReady;
}

extern "C" std::uintptr_t MousePriorityDispatch(void* context, std::uintptr_t argument,
                                                void* output) {
    using Priority = std::uintptr_t (*)(void*, std::uintptr_t, void*);
    const PriorityPassScope scope{ready()};
    return reinterpret_cast<Priority>(MousePriorityOriginal)(context, argument, output);
}

bool installMouse(const unsigned char* base) {
    if (!base || ready()) return false;
    for (const auto& signature : signatures)
        if (!matches(base, signature)) return false;
    if (!copyLabel(MouseLabelX1, mouse::XButton1) || !copyLabel(MouseLabelX2, mouse::XButton2))
        return false;

    const auto address = [base](std::uintptr_t rva) -> void* {
        return const_cast<unsigned char*>(base + rva);
    };
    MouseCaptureNext = address(0xBCE978);
    MouseCaptureDone = address(0xBCE99F);
    MousePriorityInitDone = address(0xE6876A);
    MousePriorityMarkValid = address(0xE6880D);
    MousePriorityMarkSkip = address(0xE688CD);
    MousePriorityCheckValid = address(0xE68943);
    MousePriorityCheckSkip = address(0xE68A3E);
    MouseLabelHelperDone = address(0xBCA94B);
    MouseLabelHelperInvalid = address(0xBCA925);
    MouseLabelCaptureDone = address(0xBCEA53);
    MouseLabelRowDone = address(0xBCF642);

    const Hook hooks[] = {
        {0xE650D0, reinterpret_cast<void*>(activity), &originalActivity},
        {0xE65430, reinterpret_cast<void*>(down), &originalDown},
        {0xE65570, reinterpret_cast<void*>(released), &originalReleased},
        {0xE65700, reinterpret_cast<void*>(pressed), &originalPressed},
        {0xE68670, reinterpret_cast<void*>(MousePriorityDispatch), &MousePriorityOriginal},
        {0xBCE998, reinterpret_cast<void*>(MouseCaptureGate), &MouseCaptureOriginal},
        {0xE68761, reinterpret_cast<void*>(MousePriorityInitGate), &MousePriorityInitOriginal},
        {0xE68803, reinterpret_cast<void*>(MousePriorityMarkGate), &MousePriorityMarkOriginal},
        {0xE6893A, reinterpret_cast<void*>(MousePriorityCheckGate), &MousePriorityCheckOriginal},
        {0xBCA932, reinterpret_cast<void*>(MouseLabelHelperGate), &MouseLabelHelperOriginal},
        {0xBCEA3F, reinterpret_cast<void*>(MouseLabelCaptureGate), &MouseLabelCaptureOriginal},
        {0xBCF62E, reinterpret_cast<void*>(MouseLabelRowGate), &MouseLabelRowOriginal}
    };
    std::size_t created = 0;
    for (const auto& hook : hooks) {
        if (MH_CreateHook(address(hook.rva), hook.detour, hook.original) != MH_OK) {
            rollback(base, hooks, created);
            return false;
        }
        ++created;
    }
    for (const auto& hook : hooks) {
        if (MH_QueueEnableHook(address(hook.rva)) != MH_OK) {
            rollback(base, hooks, created);
            return false;
        }
    }
    if (MH_ApplyQueued() != MH_OK) {
        rollback(base, hooks, created);
        return false;
    }
    InterlockedExchange(&MouseNativeReady, 1);
    return true;
}
}
