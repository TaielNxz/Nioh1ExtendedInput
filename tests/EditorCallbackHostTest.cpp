#include "EditorCallbackHost.h"

#include <initializer_list>
#include <iostream>

namespace {
constexpr GameBuildIdentity SupportedBuild{
    "1.24.8.0", "0C3508C6B4D0696D84423949DF9FACCB3F9C6D93833854E1E17A78D66DEFC389"
};
constexpr auto Primary = EditorKeyRole::Primary;
constexpr auto Additional = EditorKeyRole::Additional;
constexpr auto Other = EditorKeyRole::Other;
constexpr auto Spanish = EditorLanguage::Spanish;
constexpr auto English = EditorLanguage::English;
constexpr auto OtherLanguage = EditorLanguage::Other;
using Label = EditorCallbackHost::Label;

bool check(bool condition, const char* message) {
    if (!condition) std::cerr << message << '\n';
    return condition;
}

bool checkQueries(const EditorCallbackHost& host, const KeyboardCatalog& original, bool active) {
    KeyboardCatalog catalogue;
    catalogue.registerEditorExtensions();
    for (std::uint32_t code = 0; code < 256; ++code) {
        const auto* originalEntry = original.find(code);
        for (const auto role : {Primary, Additional, Other}) {
            const auto* extension = active && role == Primary ? catalogue.findExtension(code) : nullptr;
            const bool extended = extension != nullptr;
            if (host.canCapture(code, role) != (extended || originalEntry != nullptr)) {
                std::cerr << "Unexpected host capture result at 0x" << std::hex << code << '\n';
                return false;
            }
            for (const auto language : {Spanish, English, OtherLanguage}) {
                Label expected;
                if (originalEntry && language == Spanish) expected = originalEntry->spanishLabel;
                if (originalEntry && language == English) expected = originalEntry->englishLabel;
                if (extended && language == Spanish) expected = extension->spanishLabel;
                if (extended && language == English) expected = extension->englishLabel;
                if (host.displayName(code, role, language) != expected) {
                    std::cerr << "Unexpected host label at 0x" << std::hex << code << '\n';
                    return false;
                }
            }
        }
    }
    return check(!host.canCapture(0x100, Primary) &&
                 !host.displayName(0x100, Primary, English).has_value(),
                 "Out-of-range key must remain unavailable.");
}
}

int main() {
    const KeyboardCatalog original;
    EditorCallbackHost host(SupportedBuild);
    bool passed = check(!host.isActive() && !host.deactivateExtension(), "Host must begin inactive.");
    passed &= checkQueries(host, original, false);

    passed &= check(host.activateExtension() && host.isActive(), "Activation must install both extension callbacks.");
    passed &= checkQueries(host, original, true);
    passed &= check(!host.activateExtension() && host.isActive(), "Repeated activation must preserve active state.");
    passed &= checkQueries(host, original, true);

    EditorCallbackHost independent(SupportedBuild);
    passed &= check(!independent.isActive() && !independent.canCapture(0x29, Primary),
                    "Activation must be local to the host instance.");

    passed &= check(host.deactivateExtension() && !host.isActive(), "Deactivation must restore both original callbacks.");
    passed &= checkQueries(host, original, false);
    passed &= check(!host.deactivateExtension(), "Repeated deactivation must preserve original state.");

    passed &= check(host.activateExtension() && host.isActive(), "Host must support reactivation.");
    passed &= checkQueries(host, original, true);
    passed &= check(host.deactivateExtension(), "Host must deactivate again after reactivation.");
    passed &= checkQueries(host, original, false);

    EditorCallbackHost wrongVersion({"1.24.7.0", SupportedBuild.sha256});
    EditorCallbackHost wrongDigest({SupportedBuild.productVersion, ""});
    for (auto* incompatible : {&wrongVersion, &wrongDigest}) {
        passed &= check(!incompatible->activateExtension() && !incompatible->isActive(),
                        "An incompatible build must retain the original callback table.");
        passed &= checkQueries(*incompatible, original, false);
    }

    if (passed) std::cout << "Editor callback host activates all editor extensions and restores original queries on deactivation.\n";
    return passed ? 0 : 1;
}
