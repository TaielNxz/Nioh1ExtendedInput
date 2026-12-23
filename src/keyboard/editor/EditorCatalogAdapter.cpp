#include "EditorCatalogAdapter.h"
#include "SupportedBuild.h"

#include <algorithm>

// Namespace for internal linkage to avoid polluting the global namespace with constants and helper functions.
namespace {
// Checks if the provided game build identity matches the supported release.
bool matchesBuild(GameBuildIdentity build) noexcept {
    return  build.productVersion == supported_build::ProductVersion &&
            std::equal(
                build.sha256.begin(), 
                build.sha256.end(), 
                supported_build::Sha256.begin(),
                supported_build::Sha256.end(),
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
// c. If the key is registered as an extension in the catalog.
const KeyDefinition* EditorCatalogAdapter::registeredPrimary(std::uint32_t code, EditorKeyRole role) const noexcept {
    if (
        !compatible_ || 
        role != EditorKeyRole::Primary
    ) return nullptr;
    return catalog_.findExtension(code);
}
