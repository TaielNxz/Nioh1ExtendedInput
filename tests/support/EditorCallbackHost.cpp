#include "EditorCallbackHost.h"

EditorCallbackHost::EditorCallbackHost(GameBuildIdentity build)
    : productVersion_(build.productVersion), sha256_(build.sha256), bridge_(*this) {}

bool EditorCallbackHost::activateExtension() noexcept {
    return bridge_.activate();
}

bool EditorCallbackHost::deactivateExtension() noexcept {
    return bridge_.deactivate();
}

bool EditorCallbackHost::isActive() const noexcept {
    return registeredQueries_ != nullptr;
}

bool EditorCallbackHost::canCapture(std::uint32_t code, EditorKeyRole role) const noexcept {
    const bool originalAllowed = originalCatalog_.find(code) != nullptr;
    return registeredQueries_ ? registeredQueries_->canCapture(code, role, originalAllowed) : originalAllowed;
}

EditorCallbackHost::Label EditorCallbackHost::displayName(std::uint32_t code, EditorKeyRole role,
                                                         EditorLanguage language) const noexcept {
    Label originalLabel;
    if (const auto* entry = originalCatalog_.find(code)) {
        if (language == EditorLanguage::Spanish) originalLabel = entry->spanishLabel;
        if (language == EditorLanguage::English) originalLabel = entry->englishLabel;
    }
    return registeredQueries_ ? registeredQueries_->displayName(code, role, language, originalLabel) : originalLabel;
}

GameBuildIdentity EditorCallbackHost::buildIdentity() const noexcept {
    return {productVersion_, sha256_};
}

bool EditorCallbackHost::registerQueries(const EditorQueryCallbacks& callbacks) noexcept {
    if (registeredQueries_) return false;
    registeredQueries_ = &callbacks;
    return true;
}

void EditorCallbackHost::unregisterQueries(const EditorQueryCallbacks& callbacks) noexcept {
    if (registeredQueries_ == &callbacks) registeredQueries_ = nullptr;
}
