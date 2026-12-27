# Nioh1ExtendedInput

Nioh1ExtendedInput extends the keyboard and mouse bindings available in the controls editor of **Nioh 1: Complete Edition** on Windows x64. The supported game build is Steam 1.24.8.0. The mod runs inside the game as **`NativeGrave.dll`** through NiohNativeModLoader.

## Features and current status

- **Keyboard.** The editor recognizes 64 additional named DirectInput codes, including Grave, alongside the original 80 entries. The mod also lets 25 previously filtered named codes reach the game. Extension labels are in English in every locale.
- **Mouse.** The editor adds Mouse X1 and X2 alongside the original nine selectors. Mouse support activates after the keyboard extension. If mouse activation fails, the keyboard extension can remain active. Check `NativeGrave.log` beside the DLL for activation status.

[In-game checks recorded on 21 December 2026](native/README.md) covered assignment, labels, gameplay, combinations and persistence after restarting with the available hardware. Keys absent from that keyboard and dedicated mouse focus-change and conflict cases still need live verification. Windows may handle special keys before Nioh receives them.

**Before disabling the mod**, clear or restore extended mouse bindings while the editor can still recognize them. The game saves assignments immediately. Close the game before changing installed files. The DLL does not support hot unloading.

## What to use

| Goal | Component |
|---|---|
| Play with extended bindings | The native distribution consists of `NativeGrave.dll`, `LICENSE` and `MinHook-LICENSE.txt` for the existing loader. See the [native guide](native/README.md) for installation, removal and live checks. |
| Integrate keyboard queries into another application | [Nioh1ExtendedInputSdk](docs/sdk.md) is a static library with a versioned C interface. The host supplies the registration service. The SDK alone cannot modify the game's editor. |
| Investigate input behavior | `Nioh1InputProbe` and `Nioh1MouseInputProbe` are diagnostic tools. `Nioh1ExtendedInput.exe` is an experimental external remapper. None of these programs is required to play. Keep the remapper closed when checking the DLL. |

## Project layout

- [src/keyboard](src/keyboard/) contains the key catalog, editor adapter, bridge and SDK. The adapter reads the catalog and the bridge exposes queries to a cooperating host.
- [src/mouse](src/mouse/) contains mouse input and selector logic.
- [native](native/) connects the keyboard SDK and mouse logic to the game. The module checks the executable and integration points before enabling the corresponding extensions.
- [tests](tests/) contains standalone tests and fixtures, including the [C reference client](tests/Nioh1ExtendedInputSdkTest.c). [experiments](experiments/) contains the probes and remapper.

## Build and test

### Native mod

Use the [native CMake project](native/CMakeLists.txt) to build the DLL. Follow the [native build instructions](native/README.md) from the repository root in an x64 MSVC developer shell with MASM, CMake and Ninja. This build links MinHook statically. The guide covers both the download and a trusted local source. If `build/native` already contains results, use a fresh directory in all three native commands.

### Reference checks from the repository root

Open an **x64 MSVC developer shell** at the repository root with CMake, CTest and Ninja available (declared CMake minimum 3.20). The [local presets](CMakePresets.json) select Ninja and MSVC's `cl` for a C++17 Release build with a C11 SDK client. Ninja runs the compiler from the shell. The MSVC environment determines the target architecture, so the preset name alone does not guarantee x64.

The root pilot builds `KeyboardCatalogTest` and `Nioh1ExtendedInputSdkTest`. CTest also runs `MalformedKeyboardCatalogTest` using the catalog executable. This checks the catalog, invalid CSV handling and the C client without loading Nioh. The native DLL and experimental programs are outside this selection.

**Clean build.** Use these commands only if `build/release-base` does not exist. Configure with `release-base`, then build and test with `release-pilot`. Stop on any error. Check the inventory and confirm all three selected names before building. Check the executable and script paths again before running the tests.

```powershell
cmake --preset release-base
ctest --test-dir build/release-base --show-only=json-v1
ctest --preset release-pilot --show-only=json-v1
cmake --build --preset release-pilot --verbose
ctest --preset release-pilot --show-only=json-v1
ctest --preset release-pilot
```

**Existing build or historical results.** Preserve the entire original directory. Choose an unused path below and apply the same checks. Both `release-pilot` presets still point to `build/release-base` after a configure with `-B`, so use the new path explicitly for every subsequent command.

```powershell
$out = 'build/repeat-01'
if (Test-Path -LiteralPath $out) { throw 'Choose an unused build directory.' }
$filter = '^(KeyboardCatalogTest|MalformedKeyboardCatalogTest|Nioh1ExtendedInputSdkTest)$'
cmake --preset release-base -B $out
ctest --test-dir $out --show-only=json-v1
ctest --test-dir $out --show-only=json-v1 -R $filter
cmake --build $out --target KeyboardCatalogTest Nioh1ExtendedInputSdkTest --verbose
ctest --test-dir $out --show-only=json-v1 -R $filter
ctest --test-dir $out -R $filter --no-tests=error --output-on-failure
```

The pilot is a repeatable subset. For other changes, build the affected targets and select the relevant tests from the inventory.
The root configuration includes the standalone experiments and their tests by default.
Set `-DNIOH_BUILD_EXPERIMENTS=OFF` to omit them from this configuration.

## License

The source code, tests, build files and project documentation are available under the [MIT License](LICENSE), copyright (c) 2026 Taiel Alen Nunes.

The native module links MinHook, which has its own BSD license. The build copies `MinHook-LICENSE.txt` beside the DLL. Include that file and `LICENSE` when distributing the module.
