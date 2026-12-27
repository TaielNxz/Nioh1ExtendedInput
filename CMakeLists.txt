cmake_minimum_required(VERSION 3.20)
project(Nioh1ExtendedInput_v1 LANGUAGES C CXX)

add_library(KeyboardCatalog STATIC src/keyboard/catalog/KeyboardCatalog.cpp)
target_include_directories(KeyboardCatalog PUBLIC src/keyboard/catalog)
target_compile_features(KeyboardCatalog PUBLIC cxx_std_17)

add_library(EditorCatalogAdapter STATIC src/keyboard/editor/EditorCatalogAdapter.cpp)
target_include_directories(EditorCatalogAdapter PUBLIC src/keyboard/editor)
target_include_directories(EditorCatalogAdapter PRIVATE src/keyboard)
target_link_libraries(EditorCatalogAdapter PUBLIC KeyboardCatalog)

add_library(EditorBridge STATIC src/keyboard/bridge/EditorBridge.cpp)
target_include_directories(EditorBridge PUBLIC src/keyboard/bridge)
target_link_libraries(EditorBridge PUBLIC EditorCatalogAdapter)

add_library(Nioh1ExtendedInputSdk STATIC src/keyboard/sdk/Nioh1ExtendedInputSdk.cpp)
target_include_directories(Nioh1ExtendedInputSdk PUBLIC src/keyboard/sdk)
target_link_libraries(Nioh1ExtendedInputSdk PRIVATE EditorBridge)
target_compile_features(Nioh1ExtendedInputSdk PRIVATE cxx_std_17)

if(MSVC)
    target_compile_options(KeyboardCatalog PRIVATE /W4 /permissive- /utf-8)
    target_compile_options(EditorCatalogAdapter PRIVATE /W4 /permissive- /utf-8)
    target_compile_options(EditorBridge PRIVATE /W4 /permissive- /utf-8)
    target_compile_options(Nioh1ExtendedInputSdk PRIVATE /W4 /permissive- /utf-8)
endif()

set(experiments_default OFF)
if(CMAKE_CURRENT_SOURCE_DIR STREQUAL CMAKE_SOURCE_DIR)
    set(experiments_default ON)
endif()
option(NIOH_BUILD_EXPERIMENTS "Build the standalone input experiments and their tests" ${experiments_default})
unset(experiments_default)

set(KEY_ASSIGNMENT_EXPERIMENT "${CMAKE_CURRENT_SOURCE_DIR}/experiments/directinput-probe")
if(WIN32 AND NIOH_BUILD_EXPERIMENTS)
    add_library(InputSupport STATIC
        "${KEY_ASSIGNMENT_EXPERIMENT}/common/Keyboard.cpp"
        "${KEY_ASSIGNMENT_EXPERIMENT}/common/Window.cpp")
    target_include_directories(InputSupport PUBLIC "${KEY_ASSIGNMENT_EXPERIMENT}/common")
    target_compile_features(InputSupport PUBLIC cxx_std_17)
    target_compile_definitions(InputSupport PUBLIC UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX DIRECTINPUT_VERSION=0x0800)
    target_link_libraries(InputSupport PUBLIC dinput8 dxguid user32 gdi32)

    add_executable(Nioh1InputProbe WIN32 "${KEY_ASSIGNMENT_EXPERIMENT}/diagnostic/Main.cpp")
    target_link_libraries(Nioh1InputProbe PRIVATE InputSupport)

    add_executable(Nioh1MouseInputProbe WIN32 experiments/mouse-input-probe/standalone/Main.cpp)
    target_link_libraries(Nioh1MouseInputProbe PRIVATE InputSupport)

    add_executable(Nioh1ExtendedInput WIN32 "${KEY_ASSIGNMENT_EXPERIMENT}/remapper/Main.cpp")
    target_link_libraries(Nioh1ExtendedInput PRIVATE InputSupport)

    if(MSVC)
        foreach(target InputSupport Nioh1InputProbe Nioh1MouseInputProbe Nioh1ExtendedInput)
            target_compile_options(${target} PRIVATE /W4 /permissive-)
        endforeach()
    endif()
endif()

include(CTest)
if(BUILD_TESTING)
    add_library(EditorCallbackHost STATIC tests/support/EditorCallbackHost.cpp)
    target_include_directories(EditorCallbackHost PUBLIC tests/support)
    target_link_libraries(EditorCallbackHost PUBLIC EditorBridge)
    if(MSVC)
        target_compile_options(EditorCallbackHost PRIVATE /W4 /permissive- /utf-8)
    endif()

    add_executable(MouseInputTest tests/MouseInputTest.cpp)
    target_include_directories(MouseInputTest PRIVATE src/mouse)
    target_compile_features(MouseInputTest PRIVATE cxx_std_17)
    target_compile_options(MouseInputTest PRIVATE
        "$<$<COMPILE_LANG_AND_ID:CXX,MSVC>:/W4;/permissive->")
    add_test(NAME MouseInputTest COMMAND MouseInputTest)

    add_executable(KeyboardCatalogTest tests/KeyboardCatalogTest.cpp)
    target_link_libraries(KeyboardCatalogTest PRIVATE KeyboardCatalog)
    if(MSVC)
        target_compile_options(KeyboardCatalogTest PRIVATE /W4 /permissive- /utf-8)
    endif()
    add_test(NAME KeyboardCatalogTest COMMAND KeyboardCatalogTest
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/codigos.csv")
    add_test(NAME MalformedKeyboardCatalogTest COMMAND ${CMAKE_COMMAND}
        "-DTEST_EXECUTABLE=$<TARGET_FILE:KeyboardCatalogTest>"
        "-DREFERENCE_CSV=${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/codigos.csv"
        "-DINVALID_CSV=${CMAKE_CURRENT_BINARY_DIR}/malformed-catalog.csv"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/VerifyMalformedCatalog.cmake")

    if(NIOH_BUILD_EXPERIMENTS)
        add_executable(ProbeCsvTest tests/ProbeCsvTest.cpp)
        target_include_directories(ProbeCsvTest PRIVATE experiments/mouse-input-probe/standalone)
        target_compile_features(ProbeCsvTest PRIVATE cxx_std_17)
        if(MSVC)
            target_compile_options(ProbeCsvTest PRIVATE /W4 /permissive-)
        endif()
        add_test(NAME ProbeCsvTest COMMAND ProbeCsvTest)
    endif()

    add_executable(EditorCatalogAdapterTest tests/EditorCatalogAdapterTest.cpp)
    target_link_libraries(EditorCatalogAdapterTest PRIVATE EditorCatalogAdapter)
    if(MSVC)
        target_compile_options(EditorCatalogAdapterTest PRIVATE /W4 /permissive- /utf-8)
    endif()
    add_test(NAME EditorCatalogAdapterTest COMMAND EditorCatalogAdapterTest)

    add_executable(EditorCallbackHostTest tests/EditorCallbackHostTest.cpp)
    target_link_libraries(EditorCallbackHostTest PRIVATE EditorCallbackHost)
    if(MSVC)
        target_compile_options(EditorCallbackHostTest PRIVATE /W4 /permissive- /utf-8)
    endif()
    add_test(NAME EditorCallbackHostTest COMMAND EditorCallbackHostTest)

    add_executable(EditorBridgeTest tests/EditorBridgeTest.cpp)
    target_link_libraries(EditorBridgeTest PRIVATE EditorCallbackHost)
    if(MSVC)
        target_compile_options(EditorBridgeTest PRIVATE /W4 /permissive- /utf-8)
    endif()
    add_test(NAME EditorBridgeTest COMMAND EditorBridgeTest)

    add_executable(Nioh1ExtendedInputSdkTest tests/Nioh1ExtendedInputSdkTest.c)
    target_link_libraries(Nioh1ExtendedInputSdkTest PRIVATE Nioh1ExtendedInputSdk)
    target_compile_features(Nioh1ExtendedInputSdkTest PRIVATE c_std_11)
    if(MSVC)
        target_compile_options(Nioh1ExtendedInputSdkTest PRIVATE /W4 /utf-8)
    endif()
    add_test(NAME Nioh1ExtendedInputSdkTest COMMAND Nioh1ExtendedInputSdkTest)

    if(NIOH_BUILD_EXPERIMENTS)
        add_executable(RemapStateTest tests/RemapStateTest.cpp)
        target_include_directories(RemapStateTest PRIVATE "${KEY_ASSIGNMENT_EXPERIMENT}/remapper")
        target_compile_features(RemapStateTest PRIVATE cxx_std_17)
        target_compile_options(RemapStateTest PRIVATE
            "$<$<COMPILE_LANG_AND_ID:CXX,MSVC>:/W4;/permissive->")
        add_test(NAME RemapStateTest COMMAND RemapStateTest)
    endif()

    if(WIN32 AND NIOH_BUILD_EXPERIMENTS)
        add_executable(KeyboardOpenTest tests/KeyboardOpenTest.cpp)
        target_link_libraries(KeyboardOpenTest PRIVATE InputSupport)
        add_test(NAME KeyboardOpenTest COMMAND KeyboardOpenTest)

        add_executable(WindowLifecycleTest tests/WindowLifecycleTest.cpp)
        target_link_libraries(WindowLifecycleTest PRIVATE InputSupport)
        add_test(NAME WindowLifecycleTest COMMAND WindowLifecycleTest)
        set_tests_properties(WindowLifecycleTest PROPERTIES TIMEOUT 20)

        add_executable(WindowMessageFailureTest tests/WindowMessageFailureTest.cpp)
        target_include_directories(WindowMessageFailureTest PRIVATE "${KEY_ASSIGNMENT_EXPERIMENT}/common")
        target_compile_features(WindowMessageFailureTest PRIVATE cxx_std_17)
        target_compile_definitions(WindowMessageFailureTest PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
        target_link_libraries(WindowMessageFailureTest PRIVATE user32 gdi32)
        if(MSVC)
            target_compile_options(WindowMessageFailureTest PRIVATE /W4 /permissive-)
        endif()
        add_test(NAME WindowMessageFailureTest COMMAND WindowMessageFailureTest)
        add_test(NAME WindowCallbackFailureTest COMMAND WindowMessageFailureTest callbacks)
        set_tests_properties(WindowMessageFailureTest WindowCallbackFailureTest PROPERTIES TIMEOUT 20)
    endif()
endif()
