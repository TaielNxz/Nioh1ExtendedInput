#pragma once

#include "EditorCatalogAdapter.h"

// This file defines 2 interfaces: EditorQueryCallbacks and EditorBridgeHost.
// EditorQueryCallbacks is an interface that allows the bridge to query the host for information about key capture and display names.
// EditorBridgeHost is an interface that allows the host to provide its identity and register/unregister query callbacks.
class EditorQueryCallbacks {
public:
    using Label = EditorCatalogAdapter::Label;

    virtual ~EditorQueryCallbacks() = default;

    // Check if a key can be captured
    virtual bool canCapture(std::uint32_t code, EditorKeyRole role, bool originalAllowed) const noexcept = 0;
    // Check the name that should be displayed for a key
    virtual Label displayName(std::uint32_t code, EditorKeyRole role, EditorLanguage language, Label originalLabel) const noexcept = 0;
};

// A host owns dispatch and supplies the original query results to the callbacks.
// Registration accepts both queries together or leaves the current registration unchanged.
// Unregistration is identity-specific and returns only when the host can no longer call that provider.
class EditorBridgeHost {
public:
    virtual ~EditorBridgeHost() = default;

    // The host supplies its verified identity, which must remain stable while queries are registered.
    virtual GameBuildIdentity buildIdentity() const noexcept = 0;
    virtual bool registerQueries(const EditorQueryCallbacks& callbacks) noexcept = 0;
    virtual void unregisterQueries(const EditorQueryCallbacks& callbacks) noexcept = 0;
};