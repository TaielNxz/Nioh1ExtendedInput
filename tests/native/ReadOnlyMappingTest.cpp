#define WIN32_LEAN_AND_MEAN
#include "support/ReadOnlyMapping.h"

#include <cstring>
#include <iostream>
#include <utility>

namespace {
constexpr char Contents[] = "mapping-test";
constexpr DWORD ContentsSize = sizeof(Contents) - 1;

class TemporaryFile {
public:
    TemporaryFile() {
        wchar_t directory[MAX_PATH]{};
        const DWORD length = GetTempPathW(MAX_PATH, directory);
        if (length && length < MAX_PATH) created_ = GetTempFileNameW(directory, L"n1e", 0, path_) != 0;
    }

    ~TemporaryFile() { if (created_) DeleteFileW(path_); }
    TemporaryFile(const TemporaryFile&) = delete;
    TemporaryFile& operator=(const TemporaryFile&) = delete;

    bool created() const noexcept { return created_; }
    native::detail::UniqueHandle open(DWORD access) const noexcept {
        return native::detail::adoptHandle(CreateFileW(path_, access, FILE_SHARE_READ | FILE_SHARE_DELETE,
                                                       nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_TEMPORARY, nullptr));
    }

private:
    wchar_t path_[MAX_PATH]{};
    bool created_ = false;
};

bool check(bool condition, const char* message) {
    if (!condition) std::cerr << message << '\n';
    return condition;
}

bool closed(HANDLE handle) {
    DWORD flags{};
    return !GetHandleInformation(handle, &flags) && GetLastError() == ERROR_INVALID_HANDLE;
}
}

int main() {
    using native::detail::adoptHandle;
    using native::detail::mapReadOnlyFile;
    using native::detail::mapReadOnlyView;
    bool passed = check(!adoptHandle(INVALID_HANDLE_VALUE) && !mapReadOnlyFile(adoptHandle(nullptr), ContentsSize),
                        "Invalid handles must be rejected before mapping.");

    auto nonFile = adoptHandle(CreateEventW(nullptr, FALSE, FALSE, nullptr));
    if (!check(static_cast<bool>(nonFile), "Create a non-file test handle.")) return 1;
    const HANDLE nonFileHandle = nonFile.get();
    passed &= check(!mapReadOnlyFile(std::move(nonFile), ContentsSize) && closed(nonFileHandle),
                    "Failure to read the file size must release the adopted handle.");

    auto nonMapping = adoptHandle(CreateEventW(nullptr, FALSE, FALSE, nullptr));
    if (!check(static_cast<bool>(nonMapping), "Create a non-mapping test handle.")) return 1;
    const HANDLE nonMappingHandle = nonMapping.get();
    passed &= check(!mapReadOnlyView(std::move(nonMapping)) && closed(nonMappingHandle),
                    "Failure to map a view must release the adopted mapping handle.");

    const TemporaryFile fixture;
    if (!check(fixture.created(), "Create a temporary mapping fixture.")) return 1;
    {
        auto output = fixture.open(GENERIC_WRITE);
        DWORD written{};
        if (!check(output && WriteFile(output.get(), Contents, ContentsSize, &written, nullptr) &&
                   written == ContentsSize, "Write the mapping fixture.")) return 1;
    }

    auto wrongSize = fixture.open(GENERIC_READ);
    if (!check(static_cast<bool>(wrongSize), "Open the size mismatch fixture.")) return 1;
    const HANDLE wrongSizeHandle = wrongSize.get();
    passed &= check(!mapReadOnlyFile(std::move(wrongSize), ContentsSize + 1) && closed(wrongSizeHandle),
                    "A size mismatch must release the file handle.");

    auto writeOnly = fixture.open(GENERIC_WRITE);
    if (!check(static_cast<bool>(writeOnly), "Open the write-only fixture.")) return 1;
    LARGE_INTEGER actualSize{};
    if (!check(GetFileSizeEx(writeOnly.get(), &actualSize) && actualSize.QuadPart == ContentsSize,
               "Reach mapping creation with the correct file size.")) return 1;
    const HANDLE writeOnlyHandle = writeOnly.get();
    passed &= check(!mapReadOnlyFile(std::move(writeOnly), ContentsSize) && closed(writeOnlyHandle),
                    "A mapping denied read access must release the file handle.");

    auto readOnly = fixture.open(GENERIC_READ);
    if (!check(static_cast<bool>(readOnly), "Open the readable fixture.")) return 1;
    const HANDLE readOnlyHandle = readOnly.get();
    auto bytes = mapReadOnlyFile(std::move(readOnly), ContentsSize);
    if (!check(bytes && closed(readOnlyHandle), "A successful view must outlive its file handle.")) return 1;
    passed &= check(std::memcmp(bytes.get(), Contents, ContentsSize) == 0, "Preserve all mapped bytes.");
    const BYTE* mappedAddress = bytes.get();
    bytes.reset();
    MEMORY_BASIC_INFORMATION page{};
    passed &= check(VirtualQuery(mappedAddress, &page, sizeof(page)) && page.State == MEM_FREE,
                    "The view owner must unmap its pages on release.");
    return passed ? 0 : 1;
}
