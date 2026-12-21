#include "KeyboardCatalog.h"

#include <algorithm>
#include <array>

// Use a namespace to encapsulate the definitions of Original Keys and Adittional Keys to this file.
// The other components not need to know about these definitions, they only need to know about the public interface of the KeyboardCatalog class.
namespace {

// Named DirectInput codes that lack an original Nioh editor entry.
// Sorted by key code, as verified against codigos.csv for build 1.24.8.0.
constexpr std::uint32_t GraveCode = 0x29;
constexpr std::array<KeyDefinition, 64> EditorExtensions{{
    {0x0D, "DIK_EQUALS", "Igual", "Equals"},
    {0x28, "DIK_APOSTROPHE", u8"Ap\u00f3strofo", "Apostrophe"},
    {0x29, "DIK_GRAVE", "Acento grave", "Grave"},
    {0x37, "DIK_MULTIPLY", "* (teclado num.)", "* (NumPad)"},
    {0x3A, "DIK_CAPITAL", u8"Bloq May\u00fas", "Caps Lock"},
    {0x3B, "DIK_F1", "F1", "F1"},
    {0x3C, "DIK_F2", "F2", "F2"},
    {0x3D, "DIK_F3", "F3", "F3"},
    {0x3E, "DIK_F4", "F4", "F4"},
    {0x3F, "DIK_F5", "F5", "F5"},
    {0x40, "DIK_F6", "F6", "F6"},
    {0x41, "DIK_F7", "F7", "F7"},
    {0x42, "DIK_F8", "F8", "F8"},
    {0x43, "DIK_F9", "F9", "F9"},
    {0x44, "DIK_F10", "F10", "F10"},
    {0x45, "DIK_NUMLOCK", "Bloq Num", "Num Lock"},
    {0x46, "DIK_SCROLL", "Bloq Despl", "Scroll Lock"},
    {0x4A, "DIK_SUBTRACT", "- (teclado num.)", "- (NumPad)"},
    {0x4E, "DIK_ADD", "+ (teclado num.)", "+ (NumPad)"},
    {0x57, "DIK_F11", "F11", "F11"},
    {0x58, "DIK_F12", "F12", "F12"},
    {0x64, "DIK_F13", "F13", "F13"},
    {0x65, "DIK_F14", "F14", "F14"},
    {0x66, "DIK_F15", "F15", "F15"},
    {0x70, "DIK_KANA", "Kana", "Kana"},
    {0x73, "DIK_ABNT_C1", "ABNT C1", "ABNT C1"},
    {0x79, "DIK_CONVERT", "Convertir", "Convert"},
    {0x7B, "DIK_NOCONVERT", "No convertir", "No Convert"},
    {0x7D, "DIK_YEN", "Yen", "Yen"},
    {0x7E, "DIK_ABNT_C2", "ABNT C2", "ABNT C2"},
    {0x8D, "DIK_NUMPADEQUALS", "= (teclado num.)", "= (NumPad)"},
    {0x93, "DIK_UNDERLINE", "Guion bajo", "Underscore"},
    {0x94, "DIK_KANJI", "Kanji", "Kanji"},
    {0x95, "DIK_STOP", "Detener", "Stop"},
    {0x96, "DIK_AX", "AX", "AX"},
    {0x97, "DIK_UNLABELED", "Sin etiqueta", "Unlabeled"},
    {0x99, "DIK_NEXTTRACK", "Pista siguiente", "Next Track"},
    {0x9C, "DIK_NUMPADENTER", "Intro (teclado num.)", "Enter (NumPad)"},
    {0xA0, "DIK_MUTE", "Silenciar", "Mute"},
    {0xA1, "DIK_CALCULATOR", "Calculadora", "Calculator"},
    {0xA2, "DIK_PLAYPAUSE", "Reproducir/Pausar", "Play/Pause"},
    {0xA4, "DIK_MEDIASTOP", "Detener multimedia", "Media Stop"},
    {0xAE, "DIK_VOLUMEDOWN", "Bajar volumen", "Volume Down"},
    {0xB0, "DIK_VOLUMEUP", "Subir volumen", "Volume Up"},
    {0xB2, "DIK_WEBHOME", "Inicio web", "Web Home"},
    {0xB3, "DIK_NUMPADCOMMA", ", (teclado num.)", ", (NumPad)"},
    {0xB5, "DIK_DIVIDE", "/ (teclado num.)", "/ (NumPad)"},
    {0xB7, "DIK_SYSRQ", "Impr Pant", "Print Screen"},
    {0xC5, "DIK_PAUSE", "Pausa", "Pause"},
    {0xDB, "DIK_LWIN", "Windows izq.", "Left Windows"},
    {0xDC, "DIK_RWIN", "Windows der.", "Right Windows"},
    {0xDD, "DIK_APPS", u8"Men\u00fa contextual", "Application Menu"},
    {0xDE, "DIK_POWER", "Encendido", "Power"},
    {0xDF, "DIK_SLEEP", "Suspender", "Sleep"},
    {0xE3, "DIK_WAKE", "Reactivar", "Wake"},
    {0xE5, "DIK_WEBSEARCH", "Buscar web", "Web Search"},
    {0xE6, "DIK_WEBFAVORITES", "Favoritos web", "Web Favorites"},
    {0xE7, "DIK_WEBREFRESH", "Actualizar web", "Web Refresh"},
    {0xE8, "DIK_WEBSTOP", "Detener web", "Web Stop"},
    {0xE9, "DIK_WEBFORWARD", "Avanzar web", "Web Forward"},
    {0xEA, "DIK_WEBBACK", "Retroceder web", "Web Back"},
    {0xEB, "DIK_MYCOMPUTER", "Mi PC", "My Computer"},
    {0xEC, "DIK_MAIL", "Correo", "Mail"},
    {0xED, "DIK_MEDIASELECT", "Selector multimedia", "Media Select"},
}};

// This array contains all the original keys in the keyboard catalog in the Base Game.
// Is sorted by the DirectInput key code (DIK_*).
constexpr std::array<KeyDefinition, 80> OriginalKeys{{
    {0x01, "DIK_ESCAPE", u8"Esc", u8"Esc"},
    {0x02, "DIK_1", u8"1", u8"1"},
    {0x03, "DIK_2", u8"2", u8"2"},
    {0x04, "DIK_3", u8"3", u8"3"},
    {0x05, "DIK_4", u8"4", u8"4"},
    {0x06, "DIK_5", u8"5", u8"5"},
    {0x07, "DIK_6", u8"6", u8"6"},
    {0x08, "DIK_7", u8"7", u8"7"},
    {0x09, "DIK_8", u8"8", u8"8"},
    {0x0A, "DIK_9", u8"9", u8"9"},
    {0x0B, "DIK_0", u8"0", u8"0"},
    {0x0C, "DIK_MINUS", u8"-", u8"-"},
    {0x0E, "DIK_BACK", u8"Retroceso", u8"Backspace"},
    {0x0F, "DIK_TAB", u8"Tabulador", u8"Tab"},
    {0x10, "DIK_Q", u8"Q", u8"Q"},
    {0x11, "DIK_W", u8"W", u8"W"},
    {0x12, "DIK_E", u8"E", u8"E"},
    {0x13, "DIK_R", u8"R", u8"R"},
    {0x14, "DIK_T", u8"T", u8"T"},
    {0x15, "DIK_Y", u8"Y", u8"Y"},
    {0x16, "DIK_U", u8"U", u8"U"},
    {0x17, "DIK_I", u8"I", u8"I"},
    {0x18, "DIK_O", u8"O", u8"O"},
    {0x19, "DIK_P", u8"P", u8"P"},
    {0x1A, "DIK_LBRACKET", u8"[", u8"["},
    {0x1B, "DIK_RBRACKET", u8"]", u8"]"},
    {0x1C, "DIK_RETURN", u8"Intro", u8"Enter"},
    {0x1D, "DIK_LCONTROL", u8"Ctrl", u8"Ctrl"},
    {0x1E, "DIK_A", u8"A", u8"A"},
    {0x1F, "DIK_S", u8"S", u8"S"},
    {0x20, "DIK_D", u8"D", u8"D"},
    {0x21, "DIK_F", u8"F", u8"F"},
    {0x22, "DIK_G", u8"G", u8"G"},
    {0x23, "DIK_H", u8"H", u8"H"},
    {0x24, "DIK_J", u8"J", u8"J"},
    {0x25, "DIK_K", u8"K", u8"K"},
    {0x26, "DIK_L", u8"L", u8"L"},
    {0x27, "DIK_SEMICOLON", u8";", u8";"},
    {0x2A, "DIK_LSHIFT", u8"May\u00fas", u8"Shift"},
    {0x2B, "DIK_BACKSLASH", u8"\\", u8"\\"},
    {0x2C, "DIK_Z", u8"Z", u8"Z"},
    {0x2D, "DIK_X", u8"X", u8"X"},
    {0x2E, "DIK_C", u8"C", u8"C"},
    {0x2F, "DIK_V", u8"V", u8"V"},
    {0x30, "DIK_B", u8"B", u8"B"},
    {0x31, "DIK_N", u8"N", u8"N"},
    {0x32, "DIK_M", u8"M", u8"M"},
    {0x33, "DIK_COMMA", u8",", u8","},
    {0x34, "DIK_PERIOD", u8".", u8"."},
    {0x35, "DIK_SLASH", u8"/", u8"/"},
    {0x36, "DIK_RSHIFT", u8"May\u00fas", u8"Shift"},
    {0x38, "DIK_LMENU", u8"Alt", u8"Alt"},
    {0x39, "DIK_SPACE", u8"Espacio", u8"Space"},
    {0x47, "DIK_NUMPAD7", u8"7 (teclado num.)", u8"7 (NumPad)"},
    {0x48, "DIK_NUMPAD8", u8"8 (teclado num.)", u8"8 (NumPad)"},
    {0x49, "DIK_NUMPAD9", u8"9 (teclado num.)", u8"9 (NumPad)"},
    {0x4B, "DIK_NUMPAD4", u8"4 (teclado num.)", u8"4 (NumPad)"},
    {0x4C, "DIK_NUMPAD5", u8"5 (teclado num.)", u8"5 (NumPad)"},
    {0x4D, "DIK_NUMPAD6", u8"6 (teclado num.)", u8"6 (NumPad)"},
    {0x4F, "DIK_NUMPAD1", u8"1 (teclado num.)", u8"1 (NumPad)"},
    {0x50, "DIK_NUMPAD2", u8"2 (teclado num.)", u8"2 (NumPad)"},
    {0x51, "DIK_NUMPAD3", u8"3 (teclado num.)", u8"3 (NumPad)"},
    {0x52, "DIK_NUMPAD0", u8"0 (teclado num.)", u8"0 (NumPad)"},
    {0x53, "DIK_DECIMAL", u8". (teclado num.)", u8". (NumPad)"},
    {0x56, "DIK_OEM_102", u8"\\", u8"\\"},
    {0x90, "DIK_PREVTRACK", u8"^", u8"^"},
    {0x91, "DIK_AT", u8"@", u8"@"},
    {0x92, "DIK_COLON", u8":", u8":"},
    {0x9D, "DIK_RCONTROL", u8"Ctrl", u8"Ctrl"},
    {0xB8, "DIK_RMENU", u8"Alt", u8"Alt"},
    {0xC7, "DIK_HOME", u8"Inicio", u8"Home"},
    {0xC8, "DIK_UP", u8"\u2191", u8"\u2191"},
    {0xC9, "DIK_PRIOR", u8"Re p\u00e1g", u8"PageUp"},
    {0xCB, "DIK_LEFT", u8"\u2190", u8"\u2190"},
    {0xCD, "DIK_RIGHT", u8"\u2192", u8"\u2192"},
    {0xCF, "DIK_END", u8"Fin", u8"End"},
    {0xD0, "DIK_DOWN", u8"\u2193", u8"\u2193"},
    {0xD1, "DIK_NEXT", u8"Av p\u00e1g", u8"PageDown"},
    {0xD2, "DIK_INSERT", u8"Insert", u8"Insert"},
    {0xD3, "DIK_DELETE", u8"Suprimir", u8"Delete"},
}};

}

// Change the state of the graveRegistered_ flag to true when the DIK_GRAVE key is registered for the first time, and return true. 
// If the key is already registered, return false.
bool KeyboardCatalog::registerGrave() noexcept {
    if (graveRegistered_) return false;
    graveRegistered_ = true;
    return true;
}

bool KeyboardCatalog::registerEditorExtensions() noexcept {
    if (editorExtensionsRegistered_) return false;
    editorExtensionsRegistered_ = true;
    graveRegistered_ = true;
    return true;
}

std::size_t KeyboardCatalog::size() const noexcept {
    return OriginalKeys.size() +
        (editorExtensionsRegistered_ ? EditorExtensions.size() : static_cast<std::size_t>(graveRegistered_));
}

const KeyDefinition* KeyboardCatalog::findExtension(std::uint32_t code) const noexcept {
    if (!editorExtensionsRegistered_ && (!graveRegistered_ || code != GraveCode)) return nullptr;
    const auto match = std::lower_bound(
        EditorExtensions.begin(), EditorExtensions.end(), code,
        [](const KeyDefinition& entry, std::uint32_t requested) { return entry.code < requested; }
    );
    return match != EditorExtensions.end() && match->code == code ? &*match : nullptr;
}

const KeyDefinition* KeyboardCatalog::find(std::uint32_t code) const noexcept {
    if (const auto* extension = findExtension(code)) return extension;
    const auto match = std::lower_bound(
        OriginalKeys.begin(), 
        OriginalKeys.end(), 
        code,
        [](const KeyDefinition& entry, std::uint32_t requested) { return entry.code < requested; }
    );
    return match != OriginalKeys.end() && match->code == code ? &*match : nullptr;
}
