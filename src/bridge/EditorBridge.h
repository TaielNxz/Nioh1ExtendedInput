#pragma once

#include "EditorBridgeHost.h"

#include <optional>

// The host must outlive the bridge. The bridge owns its extension catalogue.
class EditorBridge final : private EditorQueryCallbacks {
public:
    explicit EditorBridge(EditorBridgeHost& host) noexcept;
    ~EditorBridge() override;

    // the "delete" specifier is used to prevent copying of the EditorBridge instance, ensuring that each instance is unique and cannot be duplicated.
    EditorBridge(const EditorBridge&) = delete;
    EditorBridge& operator=(const EditorBridge&) = delete;

    bool activate() noexcept;
    bool deactivate() noexcept;
    bool isActive() const noexcept;

private:

    bool canCapture(std::uint32_t code, EditorKeyRole role, bool originalAllowed) const noexcept override;
    Label displayName(std::uint32_t code, EditorKeyRole role, EditorLanguage language, Label originalLabel) const noexcept override;

    /* host_ is a reference to the component that goint to use the bridge
     * The host must outlive the bridge.
     */
    EditorBridgeHost& host_;

    /* catalog_ is a constant reference to the keyboard catalog.
     * The catalogs owns to EditorBridge, so each instance of EditorBridge has its own catalog.
     */
    KeyboardCatalog catalog_;

    /* adapter_ is an optional EditorCatalogAdapter that adapts the catalog for the specific game build.
     * std::optional is useful to manage the lifetime of the adapter and to indicate whether the adapter is active or not.
     */
    std::optional<EditorCatalogAdapter> adapter_;

    /* active_ is a boolean flag indicating whether the bridge is currently active.
     * when the bridge is active, it can respond to queries.
     */
    bool active_ = false;
};
