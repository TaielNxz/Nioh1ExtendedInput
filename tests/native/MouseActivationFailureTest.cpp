#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <MinHook.h>

#include <algorithm>
#include <cstring>
#include <iostream>
#include <string_view>
#include <vector>

namespace {
struct HookState {
    void* address;
    bool enabled = false;
    bool queued = false;
    bool removed = false;
};

std::string_view scenario;
std::vector<unsigned char> image;
std::vector<HookState> hookStates;
std::size_t disableAttempts = 0;

SIZE_T fakeVirtualQuery(const void*, MEMORY_BASIC_INFORMATION* page, SIZE_T) {
    page->BaseAddress = image.data();
    page->RegionSize = image.size();
    page->State = MEM_COMMIT;
    page->Protect = PAGE_EXECUTE_READ;
    return sizeof(*page);
}

MH_STATUS fakeCreateHook(void* address, void*, void** original) {
    if (scenario == "create" && hookStates.size() == 2) return MH_ERROR_MEMORY_ALLOC;
    hookStates.push_back({address});
    *original = address;
    return MH_OK;
}

MH_STATUS fakeQueueEnableHook(void* address) {
    if (scenario == "queue" && address == hookStates[1].address) return MH_ERROR_NOT_CREATED;
    for (auto& hook : hookStates) {
        if (hook.address != address) continue;
        hook.queued = true;
        return MH_OK;
    }
    return MH_ERROR_NOT_CREATED;
}

MH_STATUS fakeQueueDisableHook(void* address) {
    for (auto& hook : hookStates) {
        if (hook.address != address) continue;
        hook.queued = false;
        return MH_OK;
    }
    return MH_ERROR_NOT_CREATED;
}

MH_STATUS fakeApplyQueued() {
    hookStates.front().enabled = true;
    if (scenario == "success") {
        for (auto& hook : hookStates) hook.enabled = hook.queued;
        return MH_OK;
    }
    return MH_ERROR_MEMORY_PROTECT;
}

MH_STATUS fakeDisableHook(void* address) {
    ++disableAttempts;
    for (auto& hook : hookStates) {
        if (hook.address != address) continue;
        if (!hook.enabled) return MH_ERROR_DISABLED;
        if (scenario == "recovery") return MH_ERROR_MEMORY_PROTECT;
        hook.enabled = false;
        return MH_OK;
    }
    return MH_ERROR_NOT_CREATED;
}

MH_STATUS fakeRemoveHook(void* address) {
    for (auto& hook : hookStates) {
        if (hook.address != address) continue;
        hook.removed = true;
        hook.queued = false;
        return MH_OK;
    }
    return MH_ERROR_NOT_CREATED;
}
}

// Exercise the real installation sequence without running or patching game code.
#define VirtualQuery fakeVirtualQuery
#define MH_CreateHook fakeCreateHook
#define MH_QueueEnableHook fakeQueueEnableHook
#define MH_QueueDisableHook fakeQueueDisableHook
#define MH_ApplyQueued fakeApplyQueued
#define MH_DisableHook fakeDisableHook
#define MH_RemoveHook fakeRemoveHook
#include "mouse/MouseNative.cpp"
#undef VirtualQuery
#undef MH_CreateHook
#undef MH_QueueEnableHook
#undef MH_QueueDisableHook
#undef MH_ApplyQueued
#undef MH_DisableHook
#undef MH_RemoveHook

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    scenario = argv[1];

    for (const auto& signature : native::signatures)
        image.resize((std::max)(image.size(), signature.rva + signature.bytes.size()));
    for (const auto& signature : native::signatures)
        std::memcpy(image.data() + signature.rva, signature.bytes.data(), signature.bytes.size());

    const auto result = native::installMouse(image.data());
    if (hookStates.size() < 2) return 1;
    const bool ready = native::mouse_detail::ready();
    const auto installedCount = hookStates.size();
    if (native::installMouse(image.data()) || hookStates.size() != installedCount ||
        native::mouse_detail::ready() != ready) {
        std::cerr << "A second installation attempt must leave the first result intact.\n";
        return 1;
    }

    const bool anyRemoved = std::any_of(hookStates.begin(), hookStates.end(), [](auto& hook) { return hook.removed; });
    const bool anyEnabled = std::any_of(hookStates.begin(), hookStates.end(), [](auto& hook) { return hook.enabled; });
    const bool anyQueued = std::any_of(hookStates.begin(), hookStates.end(), [](auto& hook) { return hook.queued; });
    if (scenario == "success") {
        const bool allEnabled = std::all_of(hookStates.begin(), hookStates.end(), [](auto& hook) { return hook.enabled; });
        return result && ready && allEnabled && !anyRemoved ? 0 : 1;
    }

    if (result || ready || anyQueued) return 1;
    if (scenario == "create" || scenario == "queue") {
        const bool allRemoved = std::all_of(hookStates.begin(), hookStates.end(), [](auto& hook) { return hook.removed; });
        const auto expectedError = scenario == "create" ? MH_ERROR_MEMORY_ALLOC : MH_ERROR_NOT_CREATED;
        return result.status == expectedError && result.recovery == MH_OK &&
               allRemoved && !anyEnabled && disableAttempts == 0 ? 0 : 1;
    }

    const bool failedRecovery = scenario == "recovery";
    const auto expectedRecovery = failedRecovery ? MH_ERROR_MEMORY_PROTECT : MH_OK;
    if (result.status != MH_ERROR_MEMORY_PROTECT || result.recovery != expectedRecovery ||
        anyRemoved || anyEnabled != failedRecovery || disableAttempts != hookStates.size()) {
        std::cerr << "Partial activation must attempt recovery and retain every possibly live trampoline.\n";
        return 1;
    }
    return 0;
}
