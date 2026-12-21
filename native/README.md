# NativeGrave for Nioh 1.24.8.0

From Nioh1ExtendedInput_v1 in an x64 MSVC shell with Ninja and CMake:

```cmd
cmake -S native -B build/native -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/native
ctest --test-dir build/native --output-on-failure
```

Requires the existing SDK source and workspace/dependencies/MinHook. With the game closed, place NativeGrave.dll and MinHook-LICENSE.txt from build/native in a dedicated mods/NativeGrave directory under the game with the existing Nioh native loader. To disable, close the game and move that directory outside mods. No hot unloading.

The DLL verifies the executable hash and editor signatures before activation. The SDK resolves the primary-key policy and English labels once at startup. The native callbacks keep successful game decisions and accept 39 named DirectInput extensions (including Grave) only for an empty primary slot and a negative additional-key lookup. Together with the original 80 entries, this supports a 119-key catalogue. The editor retains control of events, conflicts and saving. Extension labels are English in every locale. The module logs startup status to NativeGrave.log beside the DLL.

NativeEditorTest uses actual MinHook interception with simulated game functions and verifies all 256 codes against a membership fixture from the keyboard audit. The 25 named codes removed by Nioh's event filter are deferred. Actual delivery of multimedia and specialized layout keys depends on the device, operating system and game; their in-game behavior still requires verification.

For a live check, leave the external remapper closed and open keyboard settings. Try Equals, Apostrophe, Grave, a function key, and operators from the numeric keypad on disposable bindings. Check the displayed labels and cancel before saving. Verify ordinary keys still work. Test F11 and F12 separately because existing game or external functionality may react to them. Test multimedia and layout-specific codes only when the device can emit them. Saving, gameplay and persistence across restart require a separate live test.
