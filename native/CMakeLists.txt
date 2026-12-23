cmake_minimum_required(VERSION 3.20)
project(NativeGrave LANGUAGES C CXX)
if(NOT MSVC OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8 OR BUILD_SHARED_LIBS)
    message(FATAL_ERROR "Use x64 MSVC with static dependencies")
endif()
enable_language(ASM_MASM)
include(CTest)
add_subdirectory(.. sdk)
include("${CMAKE_CURRENT_SOURCE_DIR}/../cmake/dependencies/MinHook.cmake")
add_library(NativeEditor STATIC
    keyboard/KeyboardEditor.cpp
    keyboard/KeyboardInputFilter.asm
    mouse/MouseNative.cpp
    mouse/MouseState.cpp
    mouse/MouseNative.asm)
target_compile_features(NativeEditor PUBLIC cxx_std_17)
target_include_directories(NativeEditor PRIVATE ../src/mouse)
target_link_libraries(NativeEditor PUBLIC Nioh1ExtendedInputSdk minhook)
target_compile_options(NativeEditor PRIVATE
    $<$<COMPILE_LANGUAGE:CXX>:/W4>
    $<$<COMPILE_LANGUAGE:CXX>:/utf-8>)
add_library(NativeGrave MODULE Module.cpp)
target_compile_options(NativeGrave PRIVATE /W4 /utf-8)
target_link_libraries(NativeGrave PRIVATE NativeEditor crypt32)
option(NIOH_MOUSE_DIAGNOSTICS "Sample the verified game's mouse state for research" OFF)
if(NIOH_MOUSE_DIAGNOSTICS)
    set(MOUSE_INPUT_PROBE_NATIVE "${CMAKE_CURRENT_SOURCE_DIR}/../experiments/mouse-input-probe/native")
    target_sources(NativeGrave PRIVATE "${MOUSE_INPUT_PROBE_NATIVE}/MouseDiagnostic.cpp")
    target_include_directories(NativeGrave PRIVATE "${MOUSE_INPUT_PROBE_NATIVE}")
    target_compile_definitions(NativeGrave PRIVATE NIOH_MOUSE_DIAGNOSTICS)
endif()
add_custom_command(TARGET NativeGrave POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${minhook_SOURCE_DIR}/LICENSE.txt"
    "$<TARGET_FILE_DIR:NativeGrave>/MinHook-LICENSE.txt")
if(BUILD_TESTING)
    add_executable(NativeEditorTest ../tests/native/NativeEditorTest.cpp ../tests/native/TestInputFilter.asm)
    target_include_directories(NativeEditorTest PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(NativeEditorTest PRIVATE NativeEditor)
    add_test(NAME NativeEditorTest COMMAND NativeEditorTest)
    add_executable(MouseNativeTest ../tests/native/MouseNativeTest.cpp ../tests/native/TestMouseNative.asm)
    target_include_directories(MouseNativeTest PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(MouseNativeTest PRIVATE NativeEditor)
    add_test(NAME MouseNativeTest COMMAND MouseNativeTest)
endif()
