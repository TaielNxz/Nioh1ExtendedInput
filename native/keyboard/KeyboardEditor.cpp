#include "KeyboardEditor.h"
#include "Nioh1ExtendedInputSdk.h"
#include "SupportedBuild.h"
#include <MinHook.h>
#include <array>
#include <cstring>
#include <memory>

extern "C" {
    alignas(4) volatile LONG NativeIntegrationReady = 0;
    void* NativeFilterOriginal = nullptr;
    void* NativeFilterAccepted = nullptr;
    void* NativeFilterRejected = nullptr;
    // The 22 unnamed codes in DB..FF remain excluded. Bit zero represents DB.
    extern const uint64_t NativeFilterHighRejections = 0x1FFFF802E0ull;
    void NativeInputFilter();
}

namespace native {
namespace {
Capture originalCapture;
Name originalName;
AdditionalIndex additionalIndex;
bool isReady() {
    return InterlockedCompareExchange(&NativeIntegrationReady, 0, 0) != 0;
}
struct ExtensionLabel {
    wchar_t text[32]{};
    size_t size{};
};
std::array<ExtensionLabel, 256> labels;

class HookLibraryInitialization {
public:
    HookLibraryInitialization() noexcept : owned_(MH_Initialize() == MH_OK) {}
    ~HookLibraryInitialization() {
        if (owned_) MH_Uninitialize();
    }

    HookLibraryInitialization(const HookLibraryInitialization&) = delete;
    HookLibraryInitialization& operator=(const HookLibraryInitialization&) = delete;

    bool initialized() const noexcept { return owned_; }
    void retainForProcessLifetime() noexcept { owned_ = false; }

private:
    bool owned_;
};

// Resolve invariant SDK results before installing the editor callbacks.
// The SDK is single-threaded. No game thread receives a borrowed view.
struct Provider {
    const N1EI_QueryCallbacksV1* queries{};
    static int attach(void* self, const N1EI_QueryCallbacksV1* value) {
        auto& slot = static_cast<Provider*>(self)->queries;
        if (slot || !value || !value->can_capture || !value->display_name) return 0;
        slot = value;
        return 1;
    }
    static void detach(void* self, const N1EI_QueryCallbacksV1* value) {
        auto& slot = static_cast<Provider*>(self)->queries;
        if (slot == value) slot = nullptr;
    }
    bool resolve() const {
        if (!queries) return false;
        labels = {};
        bool resolved = false;
        for (uint32_t code = 0; code < labels.size(); ++code) {
            if (!queries->can_capture(queries->context, code, N1EI_ROLE_PRIMARY, 0)) continue;
            const auto text = queries->display_name(queries->context, code, N1EI_ROLE_PRIMARY,
                                                     N1EI_LANGUAGE_ENGLISH, {});
            auto& label = labels[code];
            const auto capacity = sizeof(label.text) / sizeof(*label.text);
            if (!text.data || !text.length || text.length >= capacity) return false;
            int count = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, text.data,
                                            static_cast<int>(text.length), label.text,
                                            static_cast<int>(capacity - 1));
            if (!count) return false;
            label.text[count] = 0;
            label.size = static_cast<size_t>(count) + 1;
            resolved = true;
        }
        return resolved;
    }
};

bool resolveLabels(const char* sha256) {
    Provider provider;
    N1EI_HostV1 host{N1EI_SDK_ABI_VERSION, sizeof(N1EI_HostV1), &provider,
        {supported_build::ProductVersion.data(), supported_build::ProductVersion.size()},
        {sha256, std::strlen(sha256)}, Provider::attach, Provider::detach};
    N1EI_Session* rawSession{};
    if (n1ei_sdk_create(&host, &rawSession) != N1EI_OK) return false;
    const std::unique_ptr<N1EI_Session, decltype(&n1ei_sdk_destroy)> session(rawSession, &n1ei_sdk_destroy);
    return n1ei_sdk_activate(session.get()) == N1EI_OK && provider.resolve();
}

bool capture(void* editor, uint32_t code) {
    const bool active = isReady();
    if (originalCapture(editor, code)) return true;
    if (!active || code >= labels.size() || !labels[code].size || !editor) return false;
    uint32_t primary;
    std::memcpy(&primary, static_cast<const char*>(editor) + 0x130, sizeof primary);
    // Same classification used downstream by the editor for its three modifiers.
    return primary == 0xff && additionalIndex(editor, code) < 0;
}

bool name(void* editor, uint32_t code, wchar_t* out, size_t capacity) {
    const bool active = isReady();
    if (originalName(editor, code, out, capacity)) return true;
    if (!active || code >= labels.size() || !out) return false;
    const auto& label = labels[code];
    if (!label.size || capacity < label.size) return false;
    std::memcpy(out, label.text, label.size * sizeof(wchar_t));
    return true;
}
}

bool install(const char* sha256, Capture eligibility, Name display, AdditionalIndex classify,
             InputFilterBinding filter) {
    if (isReady() || !sha256 || !eligibility || !display || !classify ||
        !filter.gate || !filter.accepted || !filter.rejected ||
        filter.gate == filter.accepted || filter.gate == filter.rejected ||
        filter.accepted == filter.rejected) return false;
    if (!resolveLabels(sha256)) return false;
    HookLibraryInitialization initialization;
    if (!initialization.initialized()) return false;
    additionalIndex = classify;
    NativeFilterAccepted = filter.accepted;
    NativeFilterRejected = filter.rejected;
    if (MH_CreateHook(reinterpret_cast<void*>(display), reinterpret_cast<void*>(name),
                      reinterpret_cast<void**>(&originalName)) != MH_OK ||
        MH_CreateHook(reinterpret_cast<void*>(eligibility), reinterpret_cast<void*>(capture),
                      reinterpret_cast<void**>(&originalCapture)) != MH_OK ||
        MH_CreateHook(filter.gate, reinterpret_cast<void*>(NativeInputFilter),
                      &NativeFilterOriginal) != MH_OK) {
        return false;
    }
    // Callback lifetime can extend beyond this function once activation is attempted.
    // Retain the library until process exit even if activation fails.
    initialization.retainForProcessLifetime();
    // Enable all three hooks together. Until readiness is published, they pass
    // through the original trampolines, even if enabling only partially succeeds.
    if (MH_EnableHook(MH_ALL_HOOKS) != MH_OK) {
        MH_DisableHook(MH_ALL_HOOKS);
        return false;
    }
    InterlockedExchange(&NativeIntegrationReady, 1);
    return true;
}
}
