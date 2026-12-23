#pragma once

#include <windows.h>
#include <memory>
#include <utility>

namespace native::detail {
struct HandleCloser {
    void operator()(void* handle) const noexcept { CloseHandle(handle); }
};
using UniqueHandle = std::unique_ptr<void, HandleCloser>;

inline UniqueHandle adoptHandle(HANDLE handle) noexcept {
    return UniqueHandle(handle == INVALID_HANDLE_VALUE ? nullptr : handle);
}

struct ViewUnmapper {
    void operator()(const BYTE* view) const noexcept { UnmapViewOfFile(view); }
};
using MappedBytes = std::unique_ptr<const BYTE, ViewUnmapper>;

inline MappedBytes mapReadOnlyView(UniqueHandle mapping) noexcept {
    if (!mapping) return {};
    return MappedBytes(static_cast<const BYTE*>(MapViewOfFile(mapping.get(), FILE_MAP_READ, 0, 0, 0)));
}

inline MappedBytes mapReadOnlyFile(UniqueHandle file, LONGLONG expectedSize) noexcept {
    if (!file) return {};
    LARGE_INTEGER size{};
    if (!GetFileSizeEx(file.get(), &size) || size.QuadPart != expectedSize) return {};

    auto mapping = adoptHandle(CreateFileMappingW(file.get(), nullptr, PAGE_READONLY, 0, 0, nullptr));
    file.reset();
    return mapReadOnlyView(std::move(mapping));
}
}
