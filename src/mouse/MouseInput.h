#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

namespace mouse {
inline constexpr std::uint32_t OriginalSelectorCount = 9;
inline constexpr std::uint32_t XButton1 = 9;
inline constexpr std::uint32_t XButton2 = 10;
inline constexpr std::uint32_t SelectorCount = 11;

using MouseButtons = std::array<std::uint8_t, 8>;

struct ExtensionDefinition {
    std::uint32_t selector;
    std::size_t buttonIndex;
    std::string_view label;
};

struct ButtonState {
    bool down;
    bool pressed;
    bool released;
};

// Proposed extended selectors.
// The native adapter must preserve the original
// selector range and use its own bounded storage when handling these values.
inline constexpr std::array<ExtensionDefinition, 2> Extensions{{
    {XButton1, 3, "Mouse X1"},
    {XButton2, 4, "Mouse X2"}
}};

inline const ExtensionDefinition* findExtension(std::uint32_t selector) noexcept {
    for (const auto& definition : Extensions) {
        if (definition.selector == selector) return &definition;
    }
    return nullptr;
}

inline std::optional<ButtonState> extensionState(std::uint32_t selector,
                                                 const MouseButtons& current,
                                                 const MouseButtons& previous) noexcept {
    const auto* definition = findExtension(selector);
    if (!definition) return std::nullopt;
    const bool down = (current[definition->buttonIndex] & 0x80) != 0;
    const bool wasDown = (previous[definition->buttonIndex] & 0x80) != 0;
    return ButtonState{down, down && !wasDown, !down && wasDown};
}

class SelectorConsumption {
public:
    bool available(std::uint32_t selector) const noexcept {
        return selector < consumed_.size() && !consumed_[selector];
    }

    bool consume(std::uint32_t selector) noexcept {
        if (selector >= consumed_.size()) return false;
        consumed_[selector] = true;
        return true;
    }

private:
    std::array<bool, SelectorCount> consumed_{};
};
}
