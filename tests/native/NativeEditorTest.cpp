#include "keyboard/KeyboardEditor.h"
#define NOMINMAX
#include <windows.h>
#include <cwchar>
#include <cstdio>
#include <limits>

extern "C" bool TestInputFilter(uint32_t code);
extern "C" void TestInputFilterGate();
extern "C" void TestInputFilterAccept();
extern "C" void TestInputFilterReject();
extern "C" volatile LONG NativeIntegrationReady;

#define CHECK(x) do { if (!(x)) { std::printf("Failed: %s\n", #x); return 1; } } while (0)
namespace {
bool reserved;
bool originalKeys[256]{};
bool extensions[256]{};
bool formerlyFiltered[256]{};

// Independent membership fixture from the 1.24.8.0 keyboard audit (codigos.csv).
// Keeping the codes here allows the native test to run without the research directory.
constexpr unsigned auditedOriginals[] = {
    0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A,
    0x0B, 0x0C, 0x0E, 0x0F, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15,
    0x16, 0x17, 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x2A, 0x2B,
    0x2C, 0x2D, 0x2E, 0x2F, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35,
    0x36, 0x38, 0x39, 0x47, 0x48, 0x49, 0x4B, 0x4C, 0x4D, 0x4F,
    0x50, 0x51, 0x52, 0x53, 0x56, 0x90, 0x91, 0x92, 0x9D, 0xB8,
    0xC7, 0xC8, 0xC9, 0xCB, 0xCD, 0xCF, 0xD0, 0xD1, 0xD2, 0xD3,
};
constexpr unsigned auditedExtensions[] = {
    0x0D, 0x28, 0x29, 0x37, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F, 0x40,
    0x41, 0x42, 0x43, 0x44, 0x4A, 0x4E, 0x57, 0x58, 0x64, 0x65,
    0x66, 0x7D, 0x7E, 0x8D, 0x93, 0x95, 0x96, 0x97, 0x99, 0x9C,
    0xA0, 0xA1, 0xA2, 0xA4, 0xAE, 0xB0, 0xB2, 0xB3, 0xB5,
};
constexpr unsigned auditedFiltered[] = {
    0x3A, 0x45, 0x46, 0x70, 0x73, 0x79, 0x7B, 0x94, 0xB7, 0xC5,
    0xDB, 0xDC, 0xDD, 0xDE, 0xDF, 0xE3, 0xE5, 0xE6, 0xE7, 0xE8,
    0xE9, 0xEA, 0xEB, 0xEC, 0xED,
};
static_assert(sizeof(auditedOriginals) / sizeof(unsigned) == 80);
static_assert(sizeof(auditedExtensions) / sizeof(unsigned) == 39);
static_assert(sizeof(auditedFiltered) / sizeof(unsigned) == 25);

bool initializeCatalogue() {
    for (unsigned code : auditedOriginals) {
        if (code >= 256 || originalKeys[code]) return false;
        originalKeys[code] = true;
    }
    for (unsigned code : auditedExtensions) {
        if (code >= 256 || originalKeys[code] || extensions[code]) return false;
        extensions[code] = true;
    }
    for (unsigned code : auditedFiltered) {
        if (code >= 256 || originalKeys[code] || extensions[code]) return false;
        formerlyFiltered[code] = true;
        extensions[code] = true;
    }
    return true;
}

__declspec(noinline) bool gameCapture(void*, uint32_t key) {
    return key < 256 && originalKeys[key];
}
__declspec(noinline) bool gameName(void*, uint32_t key, wchar_t* out, size_t capacity) {
    if (key >= 256 || !originalKeys[key] || !out || capacity < 2) return false;
    out[0] = L'W';
    out[1] = 0;
    return true;
}
int additional(void*, uint32_t) { return reserved ? 0 : -1; }
}
int main() {
    CHECK(initializeCatalogue());
    unsigned originallyAdmitted = 0;
    for (unsigned i = 0; i < 256; ++i) {
        const bool expected = i < 0xDB && !formerlyFiltered[i];
        CHECK(TestInputFilter(i) == expected);
        originallyAdmitted += expected;
    }
    CHECK(originallyAdmitted == 209);
    // Exercise the public x64 ABI even when the optimizer can see the stub bodies.
    native::Capture volatile capture = gameCapture;
    native::Name volatile name = gameName;
    const native::InputFilterBinding filter{
        reinterpret_cast<void*>(TestInputFilterGate),
        reinterpret_cast<void*>(TestInputFilterAccept),
        reinterpret_cast<void*>(TestInputFilterReject)
    };
    constexpr auto hash = "0C3508C6B4D0696D84423949DF9FACCB3F9C6D93833854E1E17A78D66DEFC389";
    uint32_t editor[0x134 / 4]{};
    auto& primary = editor[0x130 / 4];
    primary = 0xff;
    CHECK(!native::install("wrong", capture, name, additional, filter));
    CHECK(!native::install(hash, capture, name, additional, {}));
    CHECK(!capture(editor, 0x29));
    CHECK(native::install(hash, capture, name, additional, filter));
    wchar_t out[32]{};
    for (unsigned i = 0; i < 256; ++i) {
        if (capture(editor, i) != (originalKeys[i] || extensions[i])) {
            std::printf("Unexpected capture result for 0x%02X\n", i);
            return 1;
        }
        out[0] = L'!';
        CHECK(name(editor, i, out, 32) == (originalKeys[i] || extensions[i]));
        if (originalKeys[i]) {
            CHECK(!std::wcscmp(out, L"W"));
            primary = 0x11;
            reserved = true;
            CHECK(capture(editor, i));
            reserved = false;
            primary = 0xff;
        }
        else if (extensions[i]) {
            size_t length = std::wcslen(out);
            CHECK(length > 0);
            if (i == 0x29) CHECK(!std::wcscmp(out, L"Grave"));
            if (i == 0x0D) CHECK(!std::wcscmp(out, L"Equals"));
            if (i == 0x3B) CHECK(!std::wcscmp(out, L"F1"));
            if (i == 0x9C) CHECK(!std::wcscmp(out, L"Enter (NumPad)"));
            if (i == 0xAE) CHECK(!std::wcscmp(out, L"Volume Down"));
            if (i == 0x3A) CHECK(!std::wcscmp(out, L"Caps Lock"));
            if (i == 0xDB) CHECK(!std::wcscmp(out, L"Left Windows"));
            CHECK(!name(editor, i, out, length));
            CHECK(name(editor, i, out, length + 1));
            primary = 0x11;
            CHECK(!capture(editor, i));
            primary = 0xff;
            reserved = true;
            CHECK(!capture(editor, i));
            reserved = false;
            CHECK(!name(editor, i, nullptr, 32));
            CHECK(!capture(nullptr, i));
        } else CHECK(out[0] == L'!');
    }
    CHECK(!capture(editor, 256) && !name(editor, 256, out, 32));
    unsigned admitted = 0;
    for (unsigned i = 0; i < 256; ++i) {
        const bool expected = i < 0xDB || formerlyFiltered[i];
        if (TestInputFilter(i) != expected) {
            std::printf("Unexpected input filter result at 0x%02X\n", i);
            return 1;
        }
        admitted += expected;
    }
    CHECK(admitted == 234);
    CHECK(!TestInputFilter(256) && !TestInputFilter(std::numeric_limits<uint32_t>::max()));
    // Exercise the installed detours in their inactive state as on a partial
    // activation failure. The original trampoline must retain the old decision.
    InterlockedExchange(&NativeIntegrationReady, 0);
    for (unsigned i = 0; i < 256; ++i) {
        CHECK(TestInputFilter(i) == (i < 0xDB && !formerlyFiltered[i]));
        CHECK(capture(editor, i) == originalKeys[i]);
        CHECK(name(editor, i, out, 32) == originalKeys[i]);
    }
    InterlockedExchange(&NativeIntegrationReady, 1);
    CHECK(TestInputFilter(0x3A) && capture(editor, 0x3A));
    out[0] = L'!';
    CHECK(!name(editor, 0x29, out, 5) && out[0] == L'!');
    CHECK(name(editor, 0x29, out, 6) && !std::wcscmp(out, L"Grave"));
}
