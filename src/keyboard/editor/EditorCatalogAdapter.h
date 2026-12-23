#pragma once

#include "KeyboardCatalog.h"

#include <optional>

// Represents the role of a key in the editor context.
// e.g., maybe we change stances with the combination of "SHIFT" + "1"
// in that case, "SHIFT" is the 'Primary' key and "1" is the 'Additional' key.
enum class EditorKeyRole {
    Primary,
    Additional,
    Other
};

// Represents the language of the label.
// For the moment, only Spanish and English are supported. 
// Other languages will be treated as English.
enum class EditorLanguage {
    Spanish,
    English,
    Other
};

// Represents the identity of a game build.
// check the version of nioh.exe its not enough, because the same version can have different builds with different keys.
// that's why we need to check the sha256 of the nioh.exe file.
struct GameBuildIdentity {
    std::string_view productVersion;
    std::string_view sha256;
};


class EditorCatalogAdapter {
public:

    using Label = std::optional<std::string_view>; // Alias for the label type. 
    
    EditorCatalogAdapter(
        const KeyboardCatalog& catalog,  // IMPORTANT: the catalog reference must remain valid for the lifetime of this adapter. Labels use UTF-8.
        GameBuildIdentity build
    ) noexcept;
    EditorCatalogAdapter(const KeyboardCatalog&&, GameBuildIdentity) = delete;

    // Public methods
    bool isCompatible() const noexcept;
    bool canCapture(std::uint32_t code, EditorKeyRole role, bool originalAllowed ) const noexcept;
    Label displayName(std::uint32_t code, EditorKeyRole role, EditorLanguage language, Label originalLabel ) const noexcept;

private:

    // Private method to obtain a pointer to the corresponding KeyDefinition.
    const KeyDefinition* registeredPrimary(
        std::uint32_t code,
        EditorKeyRole role
    ) const noexcept;

    /*
     * catalog_ is a constant reference to the keyboard catalog.
     * This means that EditorCatalogAdapter:
     * - Does not create a copy of the catalog.
     * - Does not own the catalog.
     * - Can query its definitions.
     * - Cannot modify it directly through this reference.
     * An important feature is that if another component modifies the original catalog, the adapter will be able to observe those changes through its reference.
     * On the other hand, the catalog must exist for the entire lifetime of the adapter. Otherwise, the reference would point to a destroyed object.     *
    */
    const KeyboardCatalog& catalog_;     

    /*
     * compatible_ is a boolean that stores the result of the compatibility check of the game (version and SHA-256).
     * In this way, it is not necessary to compare the version and SHA-256 every time a key is queried.
     */
    bool compatible_;

};

