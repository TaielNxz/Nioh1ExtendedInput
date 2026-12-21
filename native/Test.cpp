#include "Editor.h"
#include <cwchar>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#define CHECK(x) do { if (!(x)) { std::printf("Failed: %s\n", #x); return 1; } } while (0)
namespace {
bool reserved;
bool originalKeys[256]{};
bool extensions[256]{};

bool readCatalogue(const char* path) {
    std::ifstream input(path);
    std::string row;
    if (!std::getline(input, row)) return false;
    unsigned rows = 0, originals = 0, added = 0;
    while (std::getline(input, row)) {
        std::istringstream fields(row);
        std::string hex, identifier, aliases, event, editor;
        if (!std::getline(fields, hex, ',') ||
            !std::getline(fields, identifier, ',') ||
            !std::getline(fields, aliases, ',') ||
            !std::getline(fields, event, ',') ||
            !std::getline(fields, editor, ',')) return false;
        auto code = std::stoul(hex, nullptr, 16);
        if (code != rows || code >= 256) return false;
        originalKeys[code] = editor == "1";
        extensions[code] = !identifier.empty() && event == "1" && editor == "0";
        originals += originalKeys[code];
        added += extensions[code];
        ++rows;
    }
    return rows == 256 && originals == 80 && added == 39;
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
int main(int argc, char* argv[]) {
    CHECK(argc == 2 && readCatalogue(argv[1]));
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
    out[0] = L'!';
    CHECK(!name(editor, 0x29, out, 5) && out[0] == L'!');
    CHECK(name(editor, 0x29, out, 6) && !std::wcscmp(out, L"Grave"));
}
