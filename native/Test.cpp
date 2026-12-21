#include "Editor.h"
#include <cwchar>
#include <cstdio>
#include <cstring>

#define CHECK(x) do { if (!(x)) { std::printf("Failed: %s\n", #x); return 1; } } while (0)
namespace {
bool reserved;
__declspec(noinline) bool gameCapture(void*, uint32_t key) { return key == 0x11; }
__declspec(noinline) bool gameName(void*, uint32_t key, wchar_t* out, size_t capacity) {
    if (key != 0x11 || capacity < 2) return false;
    out[0] = L'W';
    out[1] = 0;
    return true;
}
int additional(void*, uint32_t) { return reserved ? 0 : -1; }
}
int main() {
    // Exercise the public x64 ABI even when the optimizer can see the stub bodies.
    native::Capture volatile capture = gameCapture;
    native::Name volatile name = gameName;
    constexpr auto hash = "0C3508C6B4D0696D84423949DF9FACCB3F9C6D93833854E1E17A78D66DEFC389";
    uint32_t editor[0x134 / 4]{};
    auto& primary = editor[0x130 / 4];
    primary = 0xff;
    CHECK(!native::install("wrong", capture, name, additional));
    CHECK(!capture(editor, 0x29));
    CHECK(native::install(hash, capture, name, additional));
    wchar_t out[32]{};
    for (unsigned i = 0; i < 256; ++i) {
        CHECK(capture(editor, i) == (i == 0x11 || i == 0x29));
        CHECK(name(editor, i, out, 32) == (i == 0x11 || i == 0x29));
        if (i == 0x11) CHECK(!std::wcscmp(out, L"W"));
        if (i == 0x29) CHECK(!std::wcscmp(out, L"Grave"));
    }
    primary = 0x11;
    CHECK(!capture(editor, 0x29));
    primary = 0xff;
    reserved = true;
    CHECK(!capture(editor, 0x29));
    out[0] = L'!';
    CHECK(!name(editor, 0x29, out, 5) && out[0] == L'!');
    CHECK(name(editor, 0x29, out, 6) && !std::wcscmp(out, L"Grave"));
}
