#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

// Represents the definition of a key in the keyboard catalog.
// Ej: the key "W" has the following definition:
// {
//     code: 0x11,
//     identifier: "DIK_W",
//     spanishLabel: "W",
//     englishLabel: "W"
// }
// std::uint32_t -> Represents the DirectInput key code (DIK_*).
// std::string_view -> Its a non-owning reference to a string, used here for the identifier and labels of the key.
struct KeyDefinition {
    std::uint32_t code;             
    std::string_view identifier;
    std::string_view spanishLabel;
    std::string_view englishLabel;
};


// This class represents a catalog of keyboard keys, allowing for the registration and retrieval of key definitions based on their DirectInput key codes (DIK_*).
// The original catalogue is always available. Extensions are registered per instance.
class KeyboardCatalog {
public:
    bool registerGrave() noexcept;
    bool registerEditorExtensions() noexcept;
    std::size_t size() const noexcept;
    const KeyDefinition* find(std::uint32_t code) const noexcept;
    const KeyDefinition* findExtension(std::uint32_t code) const noexcept;

private:
    bool graveRegistered_ = false;
    bool editorExtensionsRegistered_ = false;
};
