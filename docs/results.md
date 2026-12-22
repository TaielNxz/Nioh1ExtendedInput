# Proof-of-concept results

## Prior static evidence

The knowledge base records 256 keyboard indices and an 80-code editor catalogue. `DIK_GRAVE` (`0x29`) has a DirectInput descriptor, passes the main event filter, and is excluded by the editor's catalogue. The studied assignment structures store a primary key as a DWORD and the studied gameplay queries read that value. The examined persistence route could retain an out-of-catalogue primary key under the conditions documented there. The displayed name remains unresolved for `0x29`.

- [Keyboard catalogue and input paths](../../../research/knowledge-base/paso-3/entrada/teclado/Teclado-Nioh-1.md)
- [Assignment paths](../../../research/knowledge-base/paso-3/entrada/asignaciones.md)
- [Persistence and display](../../../research/knowledge-base/paso-3/entrada/teclado/persistencia/Persistencia-Nioh-1.md)
- [Outstanding keyboard verification](../../../research/to-verify/teclado.md)
- [Mod loader compatibility](../../../research/to-verify/loader.md)

The static evidence supports the candidate's plausibility. It does not establish physical input reception, gameplay behavior, or save/reload success.

## Observed implementation checks

| Check | Result |
| --- | --- |
| Windows SDK 10.0.26100.0 header | `DIK_GRAVE=0x29`, `DIK_W=0x11`, `DIK_BACKSLASH=0x2B`, `DIK_OEM_102=0x56` |
| Initial state-machine test before implementation | Failed as expected for missing press/release transitions |
| Release x64 build, MSVC 19.52.37029, CMake 4.3.1 and Ninja | Passed |
| `RemapStateTest` | Passed press/hold/release, rearm, focus/input loss, pre-held target, failed press and failed release scenarios |
| `KeyboardOpenTest` | Passed buffered foreground configuration and background keyboard acquisition and state read |
| Diagnostic application startup | Initialized DirectInput and created the CSV. The automated launch did not obtain foreground focus |
| Physical `DIK_GRAVE` press/release | One complete pair in the user-provided diagnostic CSV |
| Remapped action in Nioh 1.24.8.0 | User reported that both `DIK_GRAVE` and physical `W` move the character forward |

The final CTest run reported 2/2 tests passed. The standalone diagnostic startup produced these CSV lines before the smoke-test process was closed.

```csv
kind,timestamp_ms,sequence,offset,data,edge
initialized,,,,,
```

No physical-key event was observed in that automated launch. No Nioh process was running during the checks.

The repository-level native review preflight could not start because the existing untracked `dependencies/MinHook` directory contains its own Git repository. The project-level build and test results are available independently of that preflight.

## User-provided diagnostic run

The file `build/directinput-31192-37638109.csv` records one complete pair of candidate events with consecutive sequence numbers.

```csv
event,37638703,161,0x29,0x80,down
event,37638781,162,0x29,0x00,up
```

The offset matches `DIK_GRAVE`. The high bit of `dwData` is set on press and clear on release. The reported timestamps are 78 ms apart. No overflow or input-loss records appear in the supplied snapshot. The run includes three focus losses and four acquisitions, with the candidate events occurring before the first focus loss.

This confirms one complete candidate transition pair on the user's system. Ten repetitions, a sustained hold, the W control event, and the keyboard model and layout remain undocumented.

## User-reported gameplay result

The user ran the external remapper with Nioh open and reported that the character moves forward with either `DIK_GRAVE` or the physical `W` key. This establishes the basic external mapping on the tested system. The accepted transition counters, movement release, focus-change behavior, and disable behavior have not yet been recorded from this gameplay session.

## User-reported original editor baseline

With the game open normally, the user tested the original controls editor and reported that `DIK_GRAVE` was not recognized while `W` was recognized. This is consistent with the documented catalogue restriction and establishes a baseline for comparison with a future editor extension. The installed `nioh.exe` product version and SHA-256 were checked again and match the verified Steam 1.24.8.0 build.

## Dynamic verification checklist

| Observation | Evidence | Status |
| --- | --- | --- |
| Physical candidate emits `0x29` | User-provided diagnostic CSV, one pair | Passed for one press; keyboard model and layout pending |
| Press and release are both received | `0x80` down, `0x00` up, 78 ms apart | Passed for one pair; repetitions and sustained hold pending |
| `DIK_W` control emits `0x11` | Diagnostic CSV | Pending |
| Original controls editor recognizes `W` and rejects `DIK_GRAVE` | User-reported in-game editor test | Confirmed by user |
| Candidate causes the existing movement action | User reported forward movement with both keys | Passed for the reported test; transition counters pending |
| Movement stops when the candidate is released | In-game observation during repeated presses and a hold | Pending |
| Refocus and disable are reversible | Counters, in-game observations after focus change and closure | Pending |

## Native, independently assignable input

The external mapping is a functional experiment and leaves the documented editor restriction intact. A native extension would need a supported route for accepting the additional key in the editor, providing its localized display name, respecting profile and conflict validation, and confirming persistence and action dispatch during execution. The installed NativeModLoader was identified by an exact match with the published binary hash. Its editor extension interface remains unverified. No native extension was installed or exercised in this proof of concept.

### Independent extended catalogue model

The C++17 `KeyboardCatalog` library provides per-instance registration for the sole extension, `DIK_GRAVE` (`0x29`), with the prototype labels `Acento grave` and `Grave`. The original 80 entries were transcribed from the verified catalogue. The lookup uses numeric codes, so identical display labels remain distinct entries.

| Check | Result |
| --- | --- |
| Test with the original catalogue and registration unimplemented | Failed on registration, entry count, and candidate lookup as expected |
| All 256 lookup results and original identifiers and localized labels, before and after registration | Passed |
| Exclusive extension increases the size from 80 to 81 | Passed |
| Candidate lookup returns its own code, identifier and labels | Passed |
| Repeated registration, invalid codes and independent instances | Passed |
| Final x64 Release CTest suite | 3/3 tests passed |

These results verify the catalogue model and its interface outside the game. Connecting it to Nioh's editor and validating assignment, conflict resolution and persistence during execution remain pending.

### Independent editor adapter

`EditorCatalogAdapter` consumes the catalogue and host-provided capture decisions and display labels. It provides an extension result for a registered primary `DIK_GRAVE` only when the supplied product version and SHA-256 match the verified executable. Spanish and English labels come from `KeyboardCatalog`; unsupported languages retain the host label or absence of a label.

| Check | Result |
| --- | --- |
| Initial adapter test before implementing compatibility and extension behavior | Failed as expected |
| Exact version and digest, including lowercase digest | Passed |
| Different version, different digest, and missing digest | Passed host-preserving behavior |
| All 256 indices across primary, additional, and other roles | Passed before and after registration |
| Spanish and English name resolution; unsupported-language fallback | Passed |
| Original host decisions and labels, including unavailable and out-of-range codes | Passed |
| Final x64 Release CTest suite | 4/4 tests passed |

The tests use a simulated host and exercise the independent adapter contract. The native editor integration service, runtime assignment, validation of conflicts, and persistence remain pending.

### Explicit callback host

`EditorCallbackHost` models the editor queries through an explicit pair of callbacks. The host starts with original catalogue-based callbacks. Activation verifies the build identity, registers `DIK_GRAVE`, and routes both queries through the independent adapter. Deactivation restores the original callback pair and resets the extended catalogue.

| Check | Result |
| --- | --- |
| Initial host test before activation implementation | Failed on activation, candidate availability, and deactivation as expected |
| Initial inactive host and all original capture and name queries | Passed |
| Activation exposes only primary `DIK_GRAVE` and its Spanish and English names | Passed |
| All 256 codes across primary, additional, and other roles and three language cases | Passed in both callback states |
| Repeated activation/deactivation, reactivation, and independent host instances | Passed |
| Incompatible identity retains the original callback table | Passed |
| Final x64 Release CTest suite | 5/5 tests passed |

The host validates callback dispatch and the activation/deactivation lifecycle in a project-owned environment. These checks do not establish a native editor integration point in Nioh.

### Editor bridge contract

`EditorBridgeHost` defines the host-provided build identity and paired query registration. `EditorBridge` owns the extension catalogue and its adapter, validates the host identity at activation, and registers both capture and label callbacks as one provider. The host accepts or rejects the provider as a unit. Identity-specific unregistration and bridge destruction restore the original queries without detaching another provider. The existing callback host implements this contract and uses it for its established activation entry points.

| Check | Result |
| --- | --- |
| Initial bridge test with unimplemented activation | Failed on registration and lifecycle as expected |
| Build identity supplied by the host and stored independently of the caller's strings | Passed |
| Registration of both queries and restoration on deactivation | Passed |
| Rejected registration leaves the current provider active; rejected bridge can retry after release | Passed |
| Unrelated unregistration and rejected bridge destruction preserve the owning provider | Passed |
| Owning bridge destruction restores baseline queries | Passed |
| Incompatible host build stays unextended | Passed |
| Final x64 Release CTest suite, including the original callback host tests | 6/6 tests passed |

The verified SHA-256 of the installed `nioh.exe` was checked before and after these standalone tests and remained unchanged. The contract has been exercised through a project-owned host. A compatible native editor registration service remains an external integration dependency.

### Native integration readiness

The standalone callback host test was rerun successfully. A read-only check of the installed game confirmed product version `1.24.8.0`, a SHA-256 match with the verified game build, and a SHA-256 match between the installed loader and the binary identified by the Perfect Guard author.

The remaining dependency is a compatible editor extension contract providing the primary-key eligibility and display-name queries. The available loader documentation establishes module loading; it does not establish these editor services. Native editor integration remains unverified.

### Independent SDK V1

The static `Nioh1ExtendedInputSdk` library exposes the bridge through a versioned C ABI. Its reference client is compiled as C and supplies an explicit host registration table. The SDK owns the copied build identity and each session's bridge, while the host supplies the original query decisions and labels.

| Check | Result |
| --- | --- |
| Initial C-client test against unimplemented SDK session creation | Failed as expected |
| C compilation and linking against the C++ SDK | Passed |
| V1 version negotiation and incomplete or invalid host tables | Passed |
| Exclusive primary `DIK_GRAVE` query results and native label fallbacks | Passed |
| Rejected registration, retry, repeated activation/deactivation, and competing sessions | Passed |
| Destruction unregisters only the owning session | Passed |
| Incompatible build identity, copied metadata lifetime and null handles | Passed |
| Final x64 Release CTest suite | 7/7 tests passed |

The installed executable's SHA-256 remained identical to the verified Nioh 1.24.8.0 baseline. The SDK has been validated with its standalone C reference client. An actual Nioh editor host implementation remains pending.

## MinHook v1.3.4 dependency validation (2026-12-21)

The native build now uses the official MinHook v1.3.4 source archive through CMake FetchContent. The previously used workspace copy differed from the official release in 13 files beyond line-ending changes, including native library source files. Both sources report 1.3.3 in their CMake version variables, so the release archive and its SHA-256 identify the dependency.

| Artifact | SHA-256 |
| --- | --- |
| Official MinHook v1.3.4 source archive | `1AEBEAE4CA898330C507860ACC2FCA2EB335FE446A3A2B8444C3BF8B2660A14E` |
| Tested NativeGrave.dll (44,032 bytes) | `A719A8A969310733FEF7771DD8A62F11F4895D8B3A24AB10F8AE9058A9461B70` |

### Build and automated tests

From a clean checkout in an x64 MSVC development shell:

```powershell
cmake -S native -B build/native -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/native
ctest --test-dir build/native --output-on-failure
```

| Check | Result |
| --- | --- |
| Previous workspace-relative configuration from a clean copy | Failed because the external dependency directory was absent |
| Clean configure with automatic HTTPS download and archive hash verification | Passed |
| Clean Release x64 build and CTest | 8/8 passed |
| Independent clean offline build with the extracted official source and `FETCHCONTENT_FULLY_DISCONNECTED=ON` | 8/8 passed |
| Static MinHook linkage and official license copied to the build output | Passed |
| Formal resilience and reliability review | Approved, zero findings |

MinHook's upstream CMake project emits a compatibility deprecation warning. Configuration and compilation succeeded with the tested toolchain.

### Live validation

The updated module was installed with the previous working DLL and license backed up. The user tested the extended keyboard bindings in Nioh 1.24.8.0, confirmed that assigned actions worked in gameplay, restarted the game, and confirmed that the assignments persisted and remained functional.

```text
PID 18536: Active: stage 2 full named keyboard catalogue and event filter.
PID 38368: Active: stage 2 full named keyboard catalogue and event filter.
```

The loader completed module loading in the restarted session at 11:34:49 local time. The activation log reports no errors for either session. The installed module hash matched the tested build, and the game executable hash remained unchanged. The logs establish activation; assignment, gameplay and persistence were confirmed by the user. Individual physical tests of keys unavailable on the user's keyboard remain outstanding.

## Mouse side button research (2026-12-21)

Two diagnostic runs established physical button delivery before introducing
new editor assignments.

| Check | Result |
| --- | --- |
| Standalone standard DirectInput format and Windows virtual button states | X1 mapped to button index 3; X2 mapped to index 4 |
| Vertical wheel in the standalone probe | Both directions observed separately from the buttons |
| Nioh diagnostic, game process 1308 | Both side buttons changed the current and previous native mouse state |
| X1 native current-state transitions | 5 presses and 5 releases |
| X2 native current-state transitions | 5 presses and 5 releases |
| Independent default and diagnostic Release builds | 8/8 CTest each |
| Normal native build | Diagnostic source and imports excluded |

The user tested the native diagnostic during control configuration and gameplay.
The installed diagnostic DLL matched the verified build, and the game
executable hash remained unchanged. The observations are asynchronous samples,
so they establish button delivery and steady-state identity rather than exact
per-frame timing. Native editor assignment, action execution, and persistence
for the two new mouse controls were outside the scope of these diagnostic runs.

### Mouse selector extension model

The local model proposes selector values 9 and 10 for X1 and X2, respectively.
It maps the observed DirectInput button indices to explicit held, pressed and
released states and defines independent consumption for all eleven selectors.
The existing nine selectors remain the responsibility of the native game.

| Check | Result |
| --- | --- |
| Initial model test before implementation | Failed as expected |
| Side-button states, simultaneous input, labels and invalid selectors | Passed |
| Independent consumption for original and proposed selectors | Passed |
| Full x64 Release CTest suite | 9/9 passed |

A read-only Ghidra audit of the verified game confirmed distinct capture,
state, release, activation, label and binding-priority consumers. The native
binding accessor stores a full 32-bit mouse selector; disk persistence for
new values had not been tested at this stage. Three consumers index the original mouse
label table. The binding-priority routine initializes nine available flags
and consults them across its two passes. Those native boundaries must be
handled together before exposing the proposed selectors in the game.
At this stage, the local model was exercised by tests and did not activate new
controls in the installed module.

### Native X1 and X2 integration

The subsequent native adapter integrates mouse selectors 9 and 10 into the
editor capture, input queries, label formatting, and modifier-priority
arbitration paths. It preserves the original nine selectors and rejects
unsupported values before accessing the extended priority storage.

| Check | Result |
| --- | --- |
| Release x64 test suite, including mouse native fixtures | 10/10 passed |
| Executable signature comparison | 18/18 matched |
| Independent verification of native priority activation | Passed after correcting the in-flight readiness transition |
| Formal review of the mouse integration | Approved after correcting and validating the two inline label paths |
| Live editor assignment and Mouse X1 / Mouse X2 labels | Passed |
| Live gameplay and modifier combinations | Passed |
| Live persistence and gameplay after restart | Confirmed by the user |

Tested module SHA-256:
`1884B4A4049024D9E7628D7CF2FA215F9C787ADA203F3EF766AAEFC622BF11C9`.

The activation log reported the keyboard and mouse integrations active for
game processes 42076 and 2176. The installed module hash matched the tested
build, and the original Nioh 1.24.8.0 executable hash remained unchanged.
The logs establish successful activation. The individual bindings, their
labels, gameplay behavior with modifiers, and persistence after restarting
were confirmed by the user. Dedicated focus-change and conflict edge case
tests have not been separately recorded.

## Keyboard and native source layout refactor

The reference editor host now lives in `tests/support/` and is compiled only
when testing is enabled. Native test sources live in `tests/native/`. The
native keyboard and mouse implementations have separate directories, and
the two mouse diagnostics are grouped under `experiments/mouse-input-probe/`.
The unused Grave-only registration has been removed. Grave remains one of
the 64 extensions registered by the catalogue.

| Check | Result |
| --- | --- |
| Clean Release x64 build and normal CTest configuration | 10/10 passed |
| Clean Release x64 build with native mouse diagnostics enabled | 10/10 passed |
| Production module build with testing and diagnostics disabled | Passed |
| Comparison of all ten test executables before and after the catalogue refactor | Identical output, error output and exit code |

The public SDK C ABI and the native keyboard and mouse behavior are
preserved by the refactor. Live regression testing of the recompiled module
remains pending.

## API references

- [DirectInput buffered keyboard data](https://learn.microsoft.com/en-us/previous-versions/windows/desktop/ee416238(v=vs.85))
- [DirectInput cooperative levels](https://learn.microsoft.com/en-us/previous-versions/windows/desktop/ee417921(v=vs.85))
- [SendInput](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-sendinput)
- [KEYBDINPUT](https://learn.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-keybdinput)
