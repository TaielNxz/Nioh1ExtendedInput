# Nioh1ExtendedInput SDK V1

The SDK exposes the independently tested input catalogue and editor bridge to cooperating applications with a versioned C ABI. It is implemented as a static library and requires an explicit, host-owned query registration service.

## Public interface

- Public header [Nioh1ExtendedInputSdk.h](../src/keyboard/sdk/Nioh1ExtendedInputSdk.h).
- CMake target `Nioh1ExtendedInputSdk`.
- ABI version `N1EI_SDK_ABI_VERSION` (`1`).
- Executable reference client `build/Nioh1ExtendedInputSdkTest.exe`.
- Reference client source [Nioh1ExtendedInputSdkTest.c](../tests/Nioh1ExtendedInputSdkTest.c).

The SDK is built for the project's Windows x64 C and C++ toolchain. In CMake, link the SDK target. A consumer linking the built static archives directly also needs `EditorBridge.lib`, `EditorCatalogAdapter.lib`, and `KeyboardCatalog.lib` and a compatible C++ runtime.

## Host contract

The host provides an `N1EI_HostV1` containing the ABI version, structure size, a caller-owned context, verified product version and executable SHA-256, and two function pointers for registration and unregistration. The version and hash are copied when the session is created. The context and callback functions must remain valid until the session is destroyed.

The SDK gives the host one `N1EI_QueryCallbacksV1` containing both query callbacks and an opaque SDK context. The table and context are borrowed for the registration's lifetime. The host either accepts the complete table or rejects registration with its current provider unchanged and discards the borrowed table.

Use each session and its queries on one thread. Registration and unregistration callbacks must return normally across the C ABI and must not reenter the session lifecycle. Unregistration must detach that specific provider before returning, with no queries still in flight. The host must discard the callback table and SDK context when it detaches the provider.

Before invoking the query callbacks, the host obtains its original eligibility decision or label. The SDK preserves those results except for registered primary extensions on the verified Nioh 1.24.8.0 identity. Activation registers all 64 named codes that lack original editor entries, including `DIK_GRAVE`. The host retains responsibility for receiving the events, action assignment, conflict validation and persistence. The native module extends the game's event filter for the 25 previously rejected named codes.

## Query data

| Parameter | Meaning |
| --- | --- |
| `code` | Numeric DirectInput key code, carried in `uint32_t` |
| `role` | Primary, additional, or other key context |
| `language` | Spanish, English, or other language |
| `original_allowed` | The host's original capture decision (zero or nonzero) |
| `original_label` | The host's original text result |

Text is represented as borrowed UTF-8 bytes in `N1EI_TextView`. A null pointer with zero length represents an absent label. A non-null pointer with zero length represents a present empty label. Views need not be null-terminated. The SDK's extension labels have static storage. When returning an existing host label, the SDK preserves the host's original view, whose storage remains the host's responsibility.

Unrecognized role and language values preserve the host's result. The catalogue defines Spanish and English labels for each extension. DIK_GRAVE retains `Acento grave` and `Grave`.

## Session lifecycle

| Function | Contract |
| --- | --- |
| `n1ei_sdk_abi_version()` | Returns the supported ABI version |
| `n1ei_sdk_create(host, &session)` | Validates the V1 host table, copies identity metadata, and creates an inactive session |
| `n1ei_sdk_activate(session)` | Checks the host identity and attempts to register the query pair |
| `n1ei_sdk_deactivate(session)` | Unregisters the active query pair |
| `n1ei_sdk_is_active(session)` | Returns whether the session is active |
| `n1ei_sdk_destroy(session)` | Detaches the session if active and releases it |

Use a fresh output handle when calling `n1ei_sdk_create`. A failed creation sets that output to null. An inactive session can retry activation after a rejected registration. Each session owns its extension. It cannot unregister another session's provider.

| Status | Meaning |
| --- | --- |
| `N1EI_OK` | Requested operation succeeded |
| `N1EI_INVALID_ARGUMENT` | Required pointer, structure size, callback, or view is invalid |
| `N1EI_UNSUPPORTED_ABI` | Host ABI version differs from V1 |
| `N1EI_ACTIVATION_REJECTED` | Game identity is incompatible or the host refused registration |
| `N1EI_ALREADY_ACTIVE` | Session already owns an active provider |
| `N1EI_NOT_ACTIVE` | Session has no active provider to release |
| `N1EI_OUT_OF_MEMORY` | Session allocation failed |

The standalone C client demonstrates a cooperating host and verifies the complete lifecycle. A native Nioh integration requires an editor host capable of implementing this registration contract. The V1 SDK neither acquires a game process nor controls its editor directly.
