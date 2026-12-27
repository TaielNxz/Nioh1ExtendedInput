# NativeGrave for Nioh 1.24.8.0

From Nioh1ExtendedInput_v1 in an x64 MSVC shell with Ninja and CMake:

```cmd
cmake -S native -B build/native -G Ninja -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build build/native
```

For standalone and native tests, use a fresh build directory and configure with `-DBUILD_TESTING=ON`.
To also build the standalone probes, the remapper and their tests from the native
entry point, add `-DNIOH_BUILD_EXPERIMENTS=ON`. Run CTest in the same build directory.

The first native configure downloads MinHook v1.3.4 from GitHub over HTTPS and verifies its SHA-256 before building it statically. For an offline build, append `-DFETCHCONTENT_SOURCE_DIR_MINHOOK="C:/path/to/minhook-1.3.4"` to the configure command. This override uses an extracted source directory and skips the archive hash check. Only use a trusted copy.

With the game closed, place NativeGrave.dll and MinHook-LICENSE.txt from build/native in a dedicated mods/NativeGrave directory under the game with the existing Nioh native loader. To disable, close the game and move that directory outside mods. No hot unloading.

After a hook activation failure, check `NativeGrave.log` for the failed stage
and the recovery status. An extension whose hooks could have run stays
inactive and keeps its trampolines until process exit. Restart the game before
trying that integration again.

The DLL verifies the executable hash, editor signatures and keyboard event filter before activation. The SDK resolves the primary-key policy and English labels once at startup. The native callbacks keep successful game decisions and accept 64 named DirectInput extensions (including Grave) only for an empty primary slot and a negative additional-key lookup. Together with the original 80 entries, this supports the complete 144-code named catalogue.

The event filter extension admits the 25 previously filtered named codes, preserves 209 previously accepted event indices and rejects the remaining 22 unnamed filtered indices. It uses the game's original event writes and continuations. MinHook activates the editor and event filter together. While activation is incomplete, the callbacks and filter retain the original behavior through their trampolines. Extension labels are English in every locale. The module logs startup status to NativeGrave.log beside the DLL.

NativeEditorTest uses actual MinHook interception with simulated editor functions and an assembly fixture for the original event filter. It verifies all 256 codes, out-of-range rejection, label bounds and original behavior while inactive. The fixture contains the audited data and can execute without the research directory.

For a live check, leave the external remapper closed and open keyboard settings. Record the current bindings before changing them, because the editor applies assignments immediately. Try Equals, Apostrophe, Grave, a function key, and operators from the numeric keypad on disposable bindings. Check the displayed labels and restore the original bindings if desired. Verify ordinary keys and assigned actions still work. Test F11 and F12 separately because existing game or external functionality may react to them. Test multimedia and layout-specific codes only when the device can emit them. Verify persistence by restarting the game with a test binding still assigned.

Stage 1 was tested in the game on 21 December 2026 with the available physical keyboard keys. The user confirmed editor assignments and labels, actions, combinations, menus, and persistence after restarting. The activation log matched the new game process. Individual live testing of keys unavailable on that keyboard remains outstanding.

For stage 2, start with Caps Lock, Num Lock, Scroll Lock and Pause if available. Verify assignment, hold/release, existing bindings, focus loss, gameplay and restart persistence. Print Screen, Windows, media, browser and other special keys can be intercepted or acted on by the operating system. Power and Sleep may change the system power state. The mod processes only the events Nioh receives and leaves operating system behavior intact. Device-specific keys require a keyboard that can deliver them to Nioh.

Stage 2 was tested in the game on 21 December 2026. The user confirmed that the newly enabled keys available on their physical keyboard functioned correctly, retained their assignments after restart, and worked in gameplay. The activation log matched the restarted game process, and the deployed DLL and original game executable hashes matched the verified builds. Individual live tests of keys unavailable on that keyboard remain outstanding.

The mouse extension adds selectors 9 and 10 for Mouse X1 and
Mouse X2. It uses the current and previous mouse button bytes observed in the
game, preserves the nine original selector queries, and supplies stable
English labels to the three native formatting paths. The group arbitration
retains its original order for modifier and plain bindings, with bounds for
eleven selectors and readiness captured at the start of each arbitration
pass. All mouse signatures must match and the mouse hooks must activate
successfully before new selectors can be captured. If mouse activation fails,
the diagnostic log reports the failure and the existing keyboard extension
continues to operate.

The offline native fixture covers the capture loop, original and extended
label paths, priority storage bounds, and an activation transition during an
in-flight arbitration pass. The full x64 Release CTest suite passed 10/10.
Live testing on 21 December 2026 confirmed both selector labels, assignment,
gameplay, modifier combinations and persistence after restarting Nioh.
The activation log confirmed the module loaded in two tested game sessions.
Dedicated focus-change and conflict edge case testing remains outstanding.
The native editor saves assignments immediately, and a saved extension
selector is outside the original game's supported selector range. Clear or
restore extended mouse bindings before disabling the module.
