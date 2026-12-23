#include "KeyboardCatalog.h"

#include <array>
#include <charconv>
#include <fstream>
#include <iostream>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace {

struct ExpectedKey {
    bool present = false;
    bool allowed = false;
    bool extension = false;
    std::string identifier;
    std::string spanishLabel;
    std::string englishLabel;
};

using ReferenceCatalog = std::array<ExpectedKey, 256>;

std::vector<std::string> splitCsv(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    bool quoted = false;

    for (std::size_t index = 0; index < line.size(); ++index) {
        const char character = line[index];
        if (character == '"') {
            if (quoted && index + 1 < line.size() && line[index + 1] == '"') {
                field += '"';
                ++index;
            } else {
                quoted = !quoted;
            }
        } else if (character == ',' && !quoted) {
            fields.push_back(field);
            field.clear();
        } else {
            field += character;
        }
    }
    if (quoted) return {};
    fields.push_back(field);
    return fields;
}

std::optional<std::uint32_t> parseCode(std::string_view text) {
    if (text.size() >= 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X')) {
        text.remove_prefix(2);
    }
    if (text.empty()) return std::nullopt;

    std::uint32_t code{};
    const auto end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, code, 16);
    if (result.ec != std::errc{} || result.ptr != end) return std::nullopt;
    return code;
}

bool loadReference(const char* path, ReferenceCatalog& reference) {
    std::ifstream csv(path);
    std::string line;
    if (!std::getline(csv, line)) return false;

    std::size_t rowCount = 0;
    std::size_t allowedCount = 0;
    while (std::getline(csv, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const auto columns = splitCsv(line);
        if (columns.size() != 14) return false;

        const auto code = parseCode(columns[0]);
        if (!code || *code >= reference.size() || reference[*code].present) {
            std::cerr << "Invalid or duplicate hexadecimal code on CSV row " << rowCount + 2 << '\n';
            return false;
        }
        auto& entry = reference[*code];
        entry.present = true;
        entry.allowed = columns[4] == "1";
        entry.extension = !columns[1].empty() && columns[4] == "0";
        entry.identifier = columns[1];
        entry.spanishLabel = columns[11];
        entry.englishLabel = columns[12];
        ++rowCount;
        if (entry.allowed) ++allowedCount;
    }
    return rowCount == 256 && allowedCount == 80 && csv.eof();
}

bool checkOriginalEntries(const KeyboardCatalog& catalog, const ReferenceCatalog& reference) {
    for (std::size_t code = 0; code < reference.size(); ++code) {
        const auto& expected = reference[code];
        const auto* actual = catalog.find(static_cast<std::uint32_t>(code));
        if (expected.allowed != (actual != nullptr) || (actual &&
            (actual->code != code || actual->identifier != expected.identifier ||
             actual->spanishLabel != expected.spanishLabel || actual->englishLabel != expected.englishLabel))) {
            std::cerr << "Original catalogue mismatch at 0x" << std::hex << code << '\n';
            return false;
        }
    }
    return true;
}

bool check(bool condition, const char* message) {
    if (!condition) std::cerr << message << '\n';
    return condition;
}

}

int main(int argc, char* argv[]) {

    ReferenceCatalog reference{};

    if (argc != 2 || !loadReference(argv[1], reference)) {
        std::cerr << "Expected the verified 256-row codigos.csv catalogue.\n";
        return 1;
    }

    KeyboardCatalog catalog;

    bool passed = check(
        catalog.size() == 80,
        "Original catalogue must contain 80 keys."
    );

    passed &= check(parseCode("0xFF") == 255u && parseCode("ff") == 255u,
                    "Hexadecimal codes must accept both prefixed and unprefixed values.");
    passed &= check(!parseCode("0x00junk") && !parseCode("0x") && !parseCode("not hex") &&
                    !parseCode("100000000"),
                    "Malformed or overflowing hexadecimal codes must be rejected.");

    passed &= checkOriginalEntries(catalog, reference);

    passed &= check(catalog.find(0x29) == nullptr, "DIK_GRAVE must be absent before registration.");

    passed &= check(catalog.registerEditorExtensions() && catalog.size() == 144,
                    "Register all 64 editor extensions, including Grave.");

    const auto* grave = catalog.find(0x29);
    passed &= check(grave && grave->code == 0x29 && grave->identifier == "DIK_GRAVE" &&
                    grave->spanishLabel == "Acento grave" && grave->englishLabel == "Grave",
                    "DIK_GRAVE must have its own code, identifier and labels.");
    passed &= check(!catalog.registerEditorExtensions() && catalog.size() == 144 && catalog.find(0x29) == grave,
                    "Repeated registration must preserve the expanded catalogue and its entries.");
    passed &= check(catalog.find(0xFF) == nullptr && catalog.find(0x100) == nullptr && catalog.find(std::numeric_limits<std::uint32_t>::max()) == nullptr, "Empty or out-of-range codes must be rejected.");
    const KeyboardCatalog independent;
    passed &= check(independent.size() == 80 && independent.find(0x29) == nullptr,
                    "Registration must belong to the individual catalogue instance.");

    for (std::uint32_t code = 0; code < reference.size(); ++code) {
        const auto& expected = reference[code];
        const auto* actual = catalog.find(code);
        passed &= check(expected.allowed || expected.extension ? actual != nullptr : actual == nullptr,
                        "Expanded catalogue must match the audited membership.");
        const auto* extension = catalog.findExtension(code);
        passed &= check((extension != nullptr) == expected.extension,
                        "Extension lookup must exclude original and unnamed keys.");
        if (actual) {
            passed &= check(actual->identifier == expected.identifier, "Preserve the audited identifier.");
            if (expected.allowed)
                passed &= check(actual->spanishLabel == expected.spanishLabel &&
                                actual->englishLabel == expected.englishLabel, "Preserve original labels.");
            else
                passed &= check(!actual->spanishLabel.empty() && !actual->englishLabel.empty(),
                                "Extensions require both labels.");
        }
    }
    if (passed) std::cout << "80 original entries preserved; 64 editor extensions registered.\n";
    return passed ? 0 : 1;
}
