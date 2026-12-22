#pragma once

#include "EditorBridge.h"

#include <string>

// Standalone editor model with an explicit host-owned callback registration.
class EditorCallbackHost final : public EditorBridgeHost {
public:

    using Label = EditorCatalogAdapter::Label;

    explicit EditorCallbackHost(GameBuildIdentity build);
    EditorCallbackHost(const EditorCallbackHost&) = delete;
    EditorCallbackHost& operator=(const EditorCallbackHost&) = delete;

    bool activateExtension() noexcept;
    bool deactivateExtension() noexcept;
    bool isActive() const noexcept;

    bool canCapture(std::uint32_t code, EditorKeyRole role) const noexcept;
    Label displayName(std::uint32_t code, EditorKeyRole role, EditorLanguage language) const noexcept;

private:
    GameBuildIdentity buildIdentity() const noexcept override;
    bool registerQueries(const EditorQueryCallbacks& callbacks) noexcept override;
    void unregisterQueries(const EditorQueryCallbacks& callbacks) noexcept override;



    /* The originalCatalog_ is a constant reference to the original keyboard catalog.
     * Exists 2 instances of KeyboardCatalog one owned by the host and another owned by the bridge.
     *
     *  EditorCallbackHost
        ├── originalCatalog_
        │       └── 80 original keys
        └── bridge_
                └── catalog_
                        └── 80 original keys + additional keys
     */
    KeyboardCatalog originalCatalog_;

    /* Store their own string representations of the product version and the SHA256 hash of the build. */
    /* The host owns their own copy of these values. */
    std::string productVersion_;
    std::string sha256_;

    /*
    * The registeredQueries_ pointer points to the currently registered query callbacks.
    * Represents registeredQueries_ ────► EditorQueryCallbacks
    */
    const EditorQueryCallbacks* registeredQueries_ = nullptr;

    /* The bridge_ is an instance of the EditorBridge class */
    EditorBridge bridge_;
};
