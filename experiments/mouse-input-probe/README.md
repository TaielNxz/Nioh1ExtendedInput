# Mouse Input Probe

The `standalone/` directory contains the independent Windows diagnostic.
The `native/` directory contains the optional in-game diagnostic, built only
when `NIOH_MOUSE_DIAGNOSTICS` is enabled.

## Standalone diagnostic

This standalone Windows diagnostic samples the eight button positions in
`DIMOUSESTATE2`, the five Windows virtual mouse button states, and the relative
vertical wheel delta. It records a baseline and subsequent state changes in a
CSV beside the executable while its window has focus. It does not capture
keyboard input or mouse movement and does not modify Nioh.

Build from an x64 MSVC shell with CMake and Ninja:

```powershell
cmake -S . -B build/mouse-probe -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/mouse-probe --target Nioh1MouseInputProbe
```

Run `build/mouse-probe/Nioh1MouseInputProbe.exe`, focus its window, and test
left, right, middle, each side button, other available buttons, and vertical
wheel directions separately. Hold each button for about one second before
releasing so the sampled state is observable. Close the window to finish.
The CSV records DirectInput indices, Windows states, and wheel delta.

This establishes which signals are delivered to the diagnostic with the
standard DirectInput mouse format. Nioh uses a separate device format and
editor selector representation, so game-side mapping, assignment, and
persistence require further evidence.

## In-game diagnostic build

The optional native diagnostic build samples the current and previous mouse
button bytes of the verified game build after successful keyboard activation.
It uses a read-only sample of the game's own process and compares the side
buttons with Windows states. It writes no game input fields and adds no mouse
hooks. It runs only in the diagnostic build and records changes while Nioh
has focus. Sampling is asynchronous, so hold each button for at least one
second and release it before testing another. This establishes steady-state
delivery, not exact frame timing or new selector support.

```powershell
cmake -S native -B build/mouse-native-probe -G Ninja -DCMAKE_BUILD_TYPE=Release -DNIOH_MOUSE_DIAGNOSTICS=ON
cmake --build build/mouse-native-probe
ctest --test-dir build/mouse-native-probe --output-on-failure
```

Use this diagnostic build temporarily with the existing loader and a backup
of the working module. It writes `mouse-native-<pid>.csv` beside the DLL.
Restore the normal module after the test with Nioh closed. Normal builds
leave `NIOH_MOUSE_DIAGNOSTICS` disabled.
