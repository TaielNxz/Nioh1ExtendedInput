#include "EditorCatalogAdapter.h"

#include <algorithm>

// Namespace for internal linkage to avoid polluting the global namespace with constants and helper functions.
namespace {
constexpr std::string_view SupportedProductVersion = "1.24.8.0";
constexpr std::string_view SupportedSha256 = "0C3508C6B4D0696D84423949DF9FACCB3F9C6D93833854E1E17A78D66DEFC389";
constexpr std::uint32_t GraveCode = 0x29;
// Checks if the provided game build identity matches the SupportedProductVersion and SupportedSha256.
bool matchesBuild(GameBuildIdentity build) noexcept {
    return  build.productVersion == SupportedProductVersion &&
            std::equal(
                build.sha256.begin(), 
                build.sha256.end(), 
                SupportedSha256.begin(), 
                SupportedSha256.end(),
                [](char actual, char expected) {
                    const char normalized = actual >= 'a' && actual <= 'f' ? static_cast<char>(actual - 'a' + 'A') : actual;
                    return normalized == expected;
                });
}
}

// Implementation of the EditorCatalogAdapter class methods.
EditorCatalogAdapter::EditorCatalogAdapter(const KeyboardCatalog& catalog, GameBuildIdentity build) noexcept : catalog_(catalog), compatible_(matchesBuild(build)) {}


// Public methods

// 1. Check if the adapter is compatible with the provided game build identity.
bool EditorCatalogAdapter::isCompatible() const noexcept {
    return compatible_;
}

// 2. Checks if a key can be captured.
bool EditorCatalogAdapter::canCapture(
    std::uint32_t code, 
    EditorKeyRole role, 
    bool originalAllowed
) const noexcept {
    return originalAllowed || registeredPrimary(code, role) != nullptr;
}

// 3. Determine the name to be displayed for a key.
EditorCatalogAdapter::Label EditorCatalogAdapter::displayName(std::uint32_t code, EditorKeyRole role, EditorLanguage language, Label originalLabel) const noexcept {
    if (const auto* entry = registeredPrimary(code, role)) {
        if (language == EditorLanguage::Spanish) return entry->spanishLabel;
        if (language == EditorLanguage::English) return entry->englishLabel;
    }
    return originalLabel;
}

// Private method

// Take the "code" and "role" as input and returns a pointer to the corresponding KeyDefinition
// Check if...
// a. the adapter is compatible with the game build.
// b. If the role of the key is Primary.
// c. If the key code matches the GraveCode (0x29).
// d. If the key is registered in the catalog.
const KeyDefinition* EditorCatalogAdapter::registeredPrimary(std::uint32_t code, EditorKeyRole role) const noexcept {
    if (
        !compatible_ || 
        role != EditorKeyRole::Primary || 
        code != GraveCode
    ) return nullptr;
    return catalog_.find(code);
}