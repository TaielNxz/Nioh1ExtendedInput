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
// Has 3 public operations:
//   1. registerGrave(): Registers the DIK_GRAVE key for the first time and returns true. If the key is already registered, it returns false.
//   2. size(): Returns the number of registered keys in the catalog.
//   3. find(std::uint32_t code): Finds and returns the KeyDefinition associated of a key code.
// And 1 private attribute:
//   -  graveRegistered_: A boolean flag indicating whether the DIK_GRAVE key is registered.
class KeyboardCatalog {
public:
    bool registerGrave() noexcept;
    std::size_t size() const noexcept;
    const KeyDefinition* find(std::uint32_t code) const noexcept;

private:
    bool graveRegistered_ = false;
};
