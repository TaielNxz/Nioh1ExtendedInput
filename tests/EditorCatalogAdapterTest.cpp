#include "EditorCatalogAdapter.h"

#include <iostream>
#include <type_traits>

static_assert(std::is_constructible_v<EditorCatalogAdapter, const KeyboardCatalog&, GameBuildIdentity>);
static_assert(!std::is_constructible_v<EditorCatalogAdapter, KeyboardCatalog&&, GameBuildIdentity>);
static_assert(!std::is_constructible_v<EditorCatalogAdapter, const KeyboardCatalog&&, GameBuildIdentity>);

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
using Label = EditorCatalogAdapter::Label;

bool check(bool condition, const char* message) {
    if (!condition) std::cerr << message << '\n';
    return condition;
}

// A simulated host uses the original catalogue to answer its own queries.
// The adapter receives those results through its public interface.
bool checkHostQueries(const EditorCatalogAdapter& adapter, const KeyboardCatalog& original,
                      const KeyboardCatalog* extended) {
    for (std::uint32_t code = 0; code < 256; ++code) {
        const auto* nativeEntry = original.find(code);
        for (const auto role : {Primary, Additional, Other}) {
            const auto* extension = extended && role == Primary ? extended->findExtension(code) : nullptr;
            const bool expectedAllowed = extension != nullptr || nativeEntry != nullptr;
            if (adapter.canCapture(code, role, nativeEntry != nullptr) != expectedAllowed) {
                std::cerr << "Unexpected capture result for code 0x" << std::hex << code << '\n';
                return false;
            }

            for (const auto language : {Spanish, English, OtherLanguage}) {
                Label nativeLabel;
                if (nativeEntry && language != OtherLanguage) {
                    nativeLabel = language == Spanish ? nativeEntry->spanishLabel : nativeEntry->englishLabel;
                }
                Label expectedLabel = nativeLabel;
                if (extension && language == Spanish) expectedLabel = extension->spanishLabel;
                if (extension && language == English) expectedLabel = extension->englishLabel;
                if (adapter.displayName(code, role, language, nativeLabel) != expectedLabel) {
                    std::cerr << "Unexpected display name for code 0x" << std::hex << code << '\n';
                    return false;
                }
            }
        }
    }
    return true;
}
}

int main() {
    const KeyboardCatalog original;
    KeyboardCatalog catalog;
    const EditorCatalogAdapter adapter(catalog, SupportedBuild);
    bool passed = check(adapter.isCompatible(), "Exact Nioh 1.24.8.0 identity must be supported.");
    passed &= checkHostQueries(adapter, original, nullptr);
    passed &= check(catalog.registerEditorExtensions(), "Register all editor extensions.");
    passed &= checkHostQueries(adapter, original, &catalog);
    for (std::uint32_t code = 0; code < 256; ++code) {
        const auto* extension = catalog.findExtension(code);
        passed &= check(adapter.canCapture(code, Primary, false) == (extension != nullptr),
                        "Only registered extensions may override host denial.");
        passed &= check(!adapter.canCapture(code, Additional, false),
                        "Additional-key denial must remain unchanged.");
        if (extension) {
            passed &= check(adapter.displayName(code, Primary, English, std::nullopt) == Label{extension->englishLabel},
                            "English extension label must come from the catalog.");
            passed &= check(adapter.displayName(code, Primary, Spanish, std::nullopt) == Label{extension->spanishLabel},
                            "Spanish extension label must come from the catalog.");
        }
    }

    passed &= check(!adapter.canCapture(0x11, Primary, false), "Preserve the host's denial of an original key.");
    passed &= check(adapter.canCapture(0x3A, Additional, true), "Preserve the host's acceptance of another key.");
    passed &= check(!adapter.canCapture(0x29, Additional, false), "DIK_GRAVE must remain excluded as an additional key.");
    passed &= check(!adapter.canCapture(0xFF, Primary, false), "Preserve an unavailable code.");
    passed &= check(!adapter.canCapture(0x100, Primary, false), "Preserve an out-of-range code.");

    const Label nativeName = "Host-provided label";
    passed &= check(adapter.displayName(0x11, Primary, Spanish, nativeName) == nativeName,
                    "Preserve a host-provided label for an original key.");
    passed &= check(adapter.displayName(0x29, Additional, Spanish, nativeName) == nativeName,
                    "Preserve additional-key presentation.");
    passed &= check(adapter.displayName(0x29, Primary, OtherLanguage, nativeName) == nativeName,
                    "Preserve presentation for an unsupported language.");
    passed &= check(adapter.displayName(0x29, Primary, OtherLanguage, std::nullopt) == std::nullopt,
                    "Preserve an absent name for an unsupported language.");

    const EditorCatalogAdapter wrongVersion(catalog, {"1.24.7.0", SupportedBuild.sha256});
    const EditorCatalogAdapter wrongDigest(catalog, {SupportedBuild.productVersion,
        "1C3508C6B4D0696D84423949DF9FACCB3F9C6D93833854E1E17A78D66DEFC389"});
    const EditorCatalogAdapter missingDigest(catalog, {SupportedBuild.productVersion, ""});
    for (const auto* incompatible : {&wrongVersion, &wrongDigest, &missingDigest}) {
        passed &= check(!incompatible->isCompatible(), "Reject a missing or mismatched build identity.");
        passed &= checkHostQueries(*incompatible, original, nullptr);
    }

    const EditorCatalogAdapter lowerCaseDigest(catalog, {SupportedBuild.productVersion,
        "0c3508c6b4d0696d84423949df9faccb3f9c6d93833854e1e17a78d66defc389"});
    passed &= check(lowerCaseDigest.isCompatible(), "SHA-256 comparison must accept lowercase hexadecimal.");

    if (passed) std::cout << "Adapter preserves host decisions and labels; primary extensions are supported.\n";
    return passed ? 0 : 1;
}
