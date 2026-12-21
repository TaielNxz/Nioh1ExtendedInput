#include "EditorCallbackHost.h"

#include <iostream>
#include <string>

namespace {
constexpr GameBuildIdentity SupportedBuild{
    "1.24.8.0", "0C3508C6B4D0696D84423949DF9FACCB3F9C6D93833854E1E17A78D66DEFC389"
};
constexpr auto Primary = EditorKeyRole::Primary;
constexpr auto Spanish = EditorLanguage::Spanish;
constexpr auto English = EditorLanguage::English;
using Label = EditorCatalogAdapter::Label;

class UnrelatedQueries final : public EditorQueryCallbacks {
public:
    bool canCapture(std::uint32_t, EditorKeyRole, bool originalAllowed) const noexcept override {
        return originalAllowed;
    }
    Label displayName(std::uint32_t, EditorKeyRole, EditorLanguage, Label originalLabel) const noexcept override {
        return originalLabel;
    }
};

bool check(bool condition, const char* message) {
    if (!condition) std::cerr << message << '\n';
    return condition;
}

bool isExtended(const EditorCallbackHost& host) {
    return host.isActive() && host.canCapture(0x29, Primary) &&
        host.displayName(0x29, Primary, Spanish) == Label{"Acento grave"} &&
        host.displayName(0x29, Primary, English) == Label{"Grave"} &&
        !host.canCapture(0x29, EditorKeyRole::Additional) && host.canCapture(0x11, Primary) &&
        host.canCapture(0x3B, Primary) && host.displayName(0x3B, Primary, English) == Label{"F1"} &&
        !host.canCapture(0x3B, EditorKeyRole::Additional) &&
        host.canCapture(0x3A, Primary) && host.displayName(0x3A, Primary, English) == Label{"Caps Lock"} &&
        !host.canCapture(0x3A, EditorKeyRole::Additional);
}

bool isOriginal(const EditorCallbackHost& host) {
    return !host.isActive() && !host.canCapture(0x29, Primary) &&
        !host.displayName(0x29, Primary, Spanish).has_value() && host.canCapture(0x11, Primary) &&
        !host.canCapture(0x3B, Primary) && !host.displayName(0x3B, Primary, English).has_value() &&
        !host.canCapture(0x3A, Primary) && !host.displayName(0x3A, Primary, English).has_value();
}
}

int main() {
    EditorCallbackHost host({std::string(SupportedBuild.productVersion), std::string(SupportedBuild.sha256)});
    EditorBridge bridge(host);
    bool passed = check(!bridge.isActive() && isOriginal(host), "Bridge must begin detached.");

    passed &= check(bridge.activate() && bridge.isActive() && isExtended(host),
                    "Bridge must register capture and label queries together.");
    passed &= check(!bridge.activate() && isExtended(host), "Repeated activation must preserve the registration.");
    const UnrelatedQueries unrelated;
    static_cast<EditorBridgeHost&>(host).unregisterQueries(unrelated);
    passed &= check(isExtended(host), "Host must ignore an unrelated provider's unregistration.");
    passed &= check(bridge.deactivate() && !bridge.isActive() && isOriginal(host),
                    "Deactivation must remove both bridge queries.");
    passed &= check(!bridge.deactivate() && isOriginal(host), "Repeated deactivation must be harmless.");

    passed &= check(host.activateExtension() && isExtended(host), "Built-in host bridge must be available.");
    passed &= check(!bridge.activate() && !bridge.isActive() && isExtended(host),
                    "Rejected registration must preserve the existing provider.");
    {
        EditorBridge rejected(host);
        passed &= check(!rejected.activate(), "A second provider must be rejected.");
    }
    passed &= check(isExtended(host), "Destruction of a rejected bridge must not unregister another provider.");
    passed &= check(host.deactivateExtension() && isOriginal(host), "Existing provider must be detachable.");
    passed &= check(bridge.activate() && isExtended(host), "A previously rejected bridge must support retry.");
    passed &= check(!host.deactivateExtension() && isExtended(host), "The built-in bridge must not detach an external provider.");
    passed &= check(bridge.deactivate() && isOriginal(host), "The owning bridge must detach its provider.");

    {
        EditorBridge temporary(host);
        passed &= check(temporary.activate() && isExtended(host), "Scoped bridge must activate.");
    }
    passed &= check(isOriginal(host), "Bridge destruction must restore original host behavior.");

    EditorCallbackHost incompatibleHost({"1.24.7.0", SupportedBuild.sha256});
    EditorBridge incompatible(incompatibleHost);
    passed &= check(!incompatible.activate() && isOriginal(incompatibleHost),
                    "Incompatible host identity must leave that host unchanged.");

    if (passed) std::cout << "Bridge registers both queries, preserves ownership, and restores the host on detach.\n";
    return passed ? 0 : 1;
}
