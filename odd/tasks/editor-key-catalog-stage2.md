# Full named DirectInput keyboard catalogue — stage 2
Branch feat/editor-key-catalog-stage2; inline implementation, independent verification; MSVC x64/Ninja/CTest; ask-on-risk.
Complete the 144 named DirectInput codes on the verified Nioh 1.24.8.0 build.

## Specs
S1 “Avancemos con la segunda etapa, incorporando las 25 teclas restantes para completar las 144.” Preserve the 119 catalogue entries from stage 1 and register the remaining 25 named codes. Extend the game-local event filter to admit precisely the extra named codes while preserving the 209 previously accepted indices, the rejection of 22 unnamed indices and out-of-range codes, native event state/repetition/conflicts, and SDK ABI. Editor extensions remain primary-only as in stage 1.
S2 “Avisame cuando tenga que abrir el juego para probarlas.” Compile, verify offline, install with reversible backup after applicable review and notify for the live test. Physical delivery of system and layout-specific keys is a runtime constraint.

## Tasks
- T1 S1 inline, RED 0x3A then GREEN Release CTest 8/8 and independent offline verifier passed; live evidence pending. Risk items 4 and 6 for native activation and game ABI.
- T2 S2 inline, pending. Native module activation, labels, gameplay and persistence for available physical keys.

## Log
L1 Avancemos con la segunda etapa, incorporando las 25 teclas restantes para completar las 144. Avisame cuando tenga que abrir el juego para probarlas.
L2 Baseline 6466e68. Ghidra server unavailable; verified audited research and dump byte offsets. Native filters exclude 10 named codes below DB and 37 high codes (15 named, 22 unnamed). The event loop already handles down/up state, repeat and device loss. A game-local interception at the filter boundary with verified signatures keeps that flow. Stage 1 DLL remains installed. Existing user edits in README and notes are preserved.
L3 NativeEditorTest failed as expected at 0x3A. Added all 25 named definitions. MinHook now enables the existing editor hooks and a version-checked native filter hook together. A shared readiness gate preserves original behavior during partial activation. The assembly routine keeps the game's continuation paths and state updates. The isolated assembly fixture models the original filter and verifies all 256 inputs plus out-of-range and inactive fallback. Full MSVC Release CTest 8/8. Updated local ignored suite, native documentation and existing uncommitted root/SDK documentation without committing unrelated user edits.
L4 Independent verifier confirmed exactly 25 additions to the baseline 119 definitions, unchanged SDK header and original definitions, correct admitted/rejected membership, all checked dump signatures, continuation register liveness and MinHook prefix relocation. Copied NativeEditorTest.exe exited 0 without arguments in fresh scratch. Actual hook-enable failure was not injected; inactive trampoline behavior was tested. Build artifact build/stage2/NativeGrave.dll SHA-256 F85F19088A95680891D24D2EDFC1EA47F366B094A5F1429BA40F86CEA38A0828. Native review and live test pending.
