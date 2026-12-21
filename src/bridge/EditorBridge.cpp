#include "EditorBridge.h"

EditorBridge::EditorBridge(EditorBridgeHost& host) noexcept : host_(host) {}

// When the EditorBridge is destroyed, it ensures that it is deactivated and cleans up any resources associated with the adapter and catalog.
EditorBridge::~EditorBridge() {
    deactivate();
}

bool EditorBridge::activate() noexcept {
    if (active_) return false;

    adapter_.emplace(catalog_, host_.buildIdentity());

    if (!adapter_->isCompatible() || !catalog_.registerEditorExtensions()) {
        adapter_.reset();
        return false;
    }

    if (!host_.registerQueries(*this)) {
        adapter_.reset();
        catalog_ = KeyboardCatalog{};
        return false;
    }

    active_ = true;
    return true;
}

bool EditorBridge::deactivate() noexcept {
    if (!active_) return false;

    host_.unregisterQueries(*this);
    active_ = false;
    adapter_.reset();
    catalog_ = KeyboardCatalog{};
    return true;
}

bool EditorBridge::isActive() const noexcept {
    return active_;
}

bool EditorBridge::canCapture(std::uint32_t code, EditorKeyRole role, bool originalAllowed) const noexcept {
    return adapter_ ? adapter_->canCapture(code, role, originalAllowed) : originalAllowed;
}

EditorBridge::Label EditorBridge::displayName(std::uint32_t code, EditorKeyRole role, EditorLanguage language, Label originalLabel) const noexcept {
    return adapter_ ? adapter_->displayName(code, role, language, originalLabel) : originalLabel;
}
