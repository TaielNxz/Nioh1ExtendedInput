# Editor key catalog expansion — stage 1
Branch feat/editor-key-catalog-stage1; inline implementation and independent verification; MSVC x64/Ninja/CTest; ask-on-risk.
Stage 1 expands the existing 81-key support to 119 named DirectInput keys (80 original, 39 extensions). Later stage addresses the remaining 25.

## Specs
S1 “Sí, quiero que las 144 teclas sean asignables. Avancemos por etapas, empezando por las 38 que reconoce Nioh.” Stage 1 adds the 38 named DIK codes accepted by the game event filter but excluded by its editor, retaining Grave. Preserve original capture, names, conflict rules and SDK ABI. The 25 event-filtered codes are deferred.
S2 “Avisame cuando haya que abrir el juego para probarlas.” Compile, verify offline, and notify the user when the native live check is ready.

## Tasks
- T1 S1 inline, RED at 0x0D, GREEN Release CTest 8/8, independent verifier passed offline; live check pending. Risk item 6 for game integration.
- T2 S2 inline, pending. Prepare live test; activation, editor label, gameplay and persistence are runtime evidence.

## Log
L1 Sí, quiero que las 144 teclas sean asignables. Avancemos por etapas, empezando por las 38 que reconoce Nioh. Avisame cuando haya que abrir el juego para probarlas.
L2 Verified 80 original, 39 named event-admitted extensions including Grave, and 25 event-filtered names in the audited CSV. Nested Git repository baseline fb2808f. Existing worktree edits/notes are unrelated and must be preserved. Tests directory is ignored by existing repo convention; track integration assertions in native/Test.cpp, update local suite for the intended changed behavior.
L3 Corrected CMake paths to existing experiment files. NativeEditorTest failed on 0x0D before implementation, then all 8 Release CTest tests passed. The native test uses original membership from the research CSV and checks every code and the primary-slot and additional-index gates. Retained registerGrave and C SDK ABI. Existing README and SDK documentation edited locally only because they contain pre-existing uncommitted content.
L4 Independent verifier confirmed the 39 extension codes, unchanged 80 original definitions and C ABI header against fb2808f, and isolated NativeEditorTest exit 0. Additional independent SDK differential executable was not run after toolchain invocation failed; no CLI commands or options changed. Build artifact: build/stage1/NativeGrave.dll; SHA-256 E0B14FCE466F5794151A8845F310206C74DC5CC5C37642652D4F3A90D07B9BC8.
