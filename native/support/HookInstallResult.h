#pragma once

#include <optional>

namespace native {
struct HookInstallResult {
    const char* failure = nullptr;
    // MinHook status codes, kept at the implementation boundary.
    std::optional<int> status{};
    std::optional<int> recovery{};

    explicit operator bool() const noexcept { return failure == nullptr; }
};
}
