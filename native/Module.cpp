#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wincrypt.h>
#include <MinHook.h>
#include <cstdio>
#include <cstring>
#include <memory>
#include <utility>
#include "SupportedBuild.h"
#include "keyboard/KeyboardEditor.h"
#include "mouse/MouseNative.h"
#include "support/ReadOnlyMapping.h"
#ifdef NIOH_MOUSE_DIAGNOSTICS
#include "MouseDiagnostic.h"
#endif

namespace {
void report(HMODULE self, const char* status) {
    wchar_t path[MAX_PATH];
    DWORD length = GetModuleFileNameW(self, path, MAX_PATH);
    if (!length || length >= MAX_PATH) return;
    auto slash = wcsrchr(path, L'\\');
    if (!slash || wcscpy_s(slash + 1, MAX_PATH - (slash + 1 - path), L"NativeGrave.log")) return;
    FILE* rawLog{};
    if (_wfopen_s(&rawLog, path, L"a")) return;
    const std::unique_ptr<FILE, decltype(&std::fclose)> log(rawLog, &std::fclose);
    std::fprintf(log.get(), "PID %lu: %s\n", GetCurrentProcessId(), status);
}

void reportHookFailure(HMODULE self, const char* feature, const native::HookInstallResult& result) {
    char message[256]{};
    if (result.status) {
        const char* status = MH_StatusToString(static_cast<MH_STATUS>(*result.status));
        if (result.recovery) {
            const auto recovery = static_cast<MH_STATUS>(*result.recovery);
            std::snprintf(message, sizeof message, "Inactive: %s %s failed (%s). Hook recovery: %s.",
                          feature, result.failure, status,
                          recovery == MH_OK ? "completed" : MH_StatusToString(recovery));
        } else {
            std::snprintf(message, sizeof message, "Inactive: %s %s failed (%s).",
                          feature, result.failure, status);
        }
    } else {
        std::snprintf(message, sizeof message, "Inactive: %s %s failed.", feature, result.failure);
    }
    report(self, message);
}

bool hashImage(char (&hex)[65]) {
    constexpr DWORD ImageSize = 26943456;
    wchar_t path[MAX_PATH];
    DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (!length || length >= MAX_PATH) return false;
    auto file = native::detail::adoptHandle(CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
                                                        nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
    const auto bytes = native::detail::mapReadOnlyFile(std::move(file), ImageSize);
    if (!bytes) return false;
    BYTE digest[32];
    DWORD count = sizeof digest;
    BOOL ok = CryptHashCertificate2(L"SHA256", 0, nullptr, bytes.get(), ImageSize, digest, &count);
    if (!ok || count != sizeof digest) return false;
    for (unsigned i = 0; i < count; ++i)
        std::snprintf(hex + i * 2, 3, "%02X", digest[i]);
    return true;
}

bool matches(BYTE* address, const char* expected, size_t length) {
    MEMORY_BASIC_INFORMATION page{};
    return VirtualQuery(address, &page, sizeof page) && page.State == MEM_COMMIT &&
        (page.Protect == PAGE_EXECUTE_READ || page.Protect == PAGE_EXECUTE_READWRITE ||
         page.Protect == PAGE_EXECUTE_WRITECOPY) &&
        address + length <= static_cast<BYTE*>(page.BaseAddress) + page.RegionSize &&
        std::memcmp(address, expected, length) == 0;
}

DWORD WINAPI start(void* module) {
    auto self = static_cast<HMODULE>(module);
    auto base = reinterpret_cast<BYTE*>(GetModuleHandleW(nullptr));
    char hash[65]{};
    if (!hashImage(hash) || hash != supported_build::Sha256) {
        report(self, "Inactive: executable identity mismatch or read failure.");
        return 0;
    }
    auto capture = base + 0xBCB530;
    auto name = base + 0xBCA6E0;
    auto classify = base + 0xBCA5B0;
    if (!matches(capture, "\x81\xfa\xff\x00\x00\x00\x74\x4f\x33\xc9", 10) ||
        !matches(name, "\x48\x8b\xc4\x55\x57\x41\x56\x48\x8d\x68\xa1", 11) ||
        !matches(classify, "\x48\x89\x5c\x24\x08\x48\x89\x6c\x24\x10", 10) ||
        !matches(base + 0xBCDF38, "\xe8\xf3\xd5\xff\xff\x84\xc0\x74\x5a", 9)) {
        report(self, "Inactive: editor signature mismatch.");
        return 0;
    }
    native::InputFilterBinding filter{base + 0xE62FEB, base + 0xE63017, base + 0xE6303F};
    // Verify the event-code load, entire old gate and both native continuations.
    if (!matches(base + 0xE62FE0, "\x8b\xc2\x4c\x8d\x04\x40\x42\x8b\x4c\xc4\x40", 11) ||
        !matches(base + 0xE62FEB,
                 "\x8d\x41\xc6\x83\xf8\x39\x77\x06\x49\x0f\xa3\xc1\x72\x46"
                 "\x8d\x41\x87\x83\xf8\x3e\x77\x06\x49\x0f\xa3\xc2\x72\x38"
                 "\x81\xf9\xc5\x00\x00\x00\x74\x30\x81\xf9\xdb\x00\x00\x00\x73\x28", 44) ||
        !matches(base + 0xE63017,
                 "\x42\x0f\xb6\x44\xc4\x44\x88\x44\x19\x01\x42\x8b\x44\xc4\x40"
                 "\x42\x38\x6c\xc4\x44\x7d\x0a\xc6\x84\x18\x01\x01\x00\x00\x01"
                 "\xeb\x08\xc6\x84\x18\x01\x02\x00\x00\x01", 40) ||
        !matches(base + 0xE6303F, "\xff\xc2\x3b\x54\x24\x30\x72\x99", 8)) {
        report(self, "Inactive: keyboard event filter signature mismatch.");
        return 0;
    }
    HMODULE pinned{};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                             reinterpret_cast<LPCWSTR>(self), &pinned)) {
        report(self, "Inactive: native module could not be pinned.");
        return 0;
    }
    const auto keyboard = native::install(hash, reinterpret_cast<native::Capture>(capture),
                                           reinterpret_cast<native::Name>(name),
                                           reinterpret_cast<native::AdditionalIndex>(classify), filter);
    if (!keyboard) {
        reportHookFailure(self, "keyboard", keyboard);
        return 0;
    }
    report(self, "Active: stage 2 full named keyboard catalogue and event filter.");
    const auto mouse = native::installMouse(base);
    if (mouse)
        report(self, "Active: mouse X1/X2 editor selectors and input queries.");
    else
        reportHookFailure(self, "mouse", mouse);
#ifdef NIOH_MOUSE_DIAGNOSTICS
    try {
        native::runMouseDiagnostic(self, base);
    } catch (...) {
        report(self, "Stopped: an exception ended the optional mouse diagnostic.");
    }
#endif
    return 0;
}
}

BOOL WINAPI DllMain(HMODULE self, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH && GetModuleHandleW(L"nioh.exe") == GetModuleHandleW(nullptr)) {
        HANDLE worker = CreateThread(nullptr, 0, start, self, 0, nullptr);
        if (!worker) return FALSE;
        CloseHandle(worker);
    }
    return TRUE;
}
