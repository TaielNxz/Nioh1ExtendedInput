# Mouse Input Probe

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
