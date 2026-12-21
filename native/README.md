# NativeGrave for Nioh 1.24.8.0

From Nioh1ExtendedInput_v1 in an x64 MSVC shell with Ninja and CMake:

```cmd
cmake -S native -B build/native -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/native
ctest --test-dir build/native --output-on-failure
```

Requires the existing SDK source and workspace/dependencies/MinHook. With the game closed, place NativeGrave.dll and MinHook-LICENSE.txt from build/native in a dedicated mods/NativeGrave directory under the game with the existing Nioh native loader. To disable, close the game and move that directory outside mods. No hot unloading.

The DLL verifies the executable hash and editor signatures before activation. The SDK resolves the fixed primary-key policy and English label once at startup. The native callbacks keep successful game decisions and add 0x29 only for an empty primary slot and a negative additional-key lookup. The editor retains control of events, conflicts and saving. The label is Grave in every locale. The module logs startup status to NativeGrave.log beside the DLL.

NativeEditorTest uses actual MinHook interception with simulated game functions. For a live check, leave the external remapper closed, open keyboard settings and try the physical key left of 1 on a disposable binding. Check for Grave and cancel before saving. Verify ordinary keys still work. Saving, gameplay and persistence across restart require a separate live test.