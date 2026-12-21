cmake_minimum_required(VERSION 3.20)
project(Nioh1ExtendedInput_v1 LANGUAGES C CXX)

add_library(KeyboardCatalog STATIC src/catalog/KeyboardCatalog.cpp)
target_include_directories(KeyboardCatalog PUBLIC src/catalog)
target_compile_features(KeyboardCatalog PUBLIC cxx_std_17)

add_library(EditorCatalogAdapter STATIC src/editor/EditorCatalogAdapter.cpp)
target_include_directories(EditorCatalogAdapter PUBLIC src/editor)
target_link_libraries(EditorCatalogAdapter PUBLIC KeyboardCatalog)

add_library(EditorBridge STATIC src/bridge/EditorBridge.cpp)
target_include_directories(EditorBridge PUBLIC src/bridge)
target_link_libraries(EditorBridge PUBLIC EditorCatalogAdapter)

add_library(EditorCallbackHost STATIC src/host/EditorCallbackHost.cpp)
target_include_directories(EditorCallbackHost PUBLIC src/host)
target_link_libraries(EditorCallbackHost PUBLIC EditorBridge)

add_library(Nioh1ExtendedInputSdk STATIC src/sdk/Nioh1ExtendedInputSdk.cpp)
target_include_directories(Nioh1ExtendedInputSdk PUBLIC src/sdk)
target_link_libraries(Nioh1ExtendedInputSdk PRIVATE EditorBridge)
target_compile_features(Nioh1ExtendedInputSdk PRIVATE cxx_std_17)

if(MSVC)
    target_compile_options(KeyboardCatalog PRIVATE /W4 /permissive- /utf-8)
    target_compile_options(EditorCatalogAdapter PRIVATE /W4 /permissive- /utf-8)
    target_compile_options(EditorBridge PRIVATE /W4 /permissive- /utf-8)
    target_compile_options(EditorCallbackHost PRIVATE /W4 /permissive- /utf-8)
    target_compile_options(Nioh1ExtendedInputSdk PRIVATE /W4 /permissive- /utf-8)
endif()

set(KEY_ASSIGNMENT_EXPERIMENT "${CMAKE_CURRENT_SOURCE_DIR}/experiments/directinput-probe")
if(WIN32)
    add_library(InputSupport STATIC
        "${KEY_ASSIGNMENT_EXPERIMENT}/common/Keyboard.cpp"
        "${KEY_ASSIGNMENT_EXPERIMENT}/common/Window.cpp")
    target_include_directories(InputSupport PUBLIC "${KEY_ASSIGNMENT_EXPERIMENT}/common")
    target_compile_features(InputSupport PUBLIC cxx_std_17)
    target_compile_definitions(InputSupport PUBLIC UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX DIRECTINPUT_VERSION=0x0800)
    target_link_libraries(InputSupport PUBLIC dinput8 dxguid user32 gdi32)

    add_executable(Nioh1InputProbe WIN32 "${KEY_ASSIGNMENT_EXPERIMENT}/diagnostic/Main.cpp")
    target_link_libraries(Nioh1InputProbe PRIVATE InputSupport)

    add_executable(Nioh1MouseInputProbe WIN32 experiments/mouse-input-probe/Main.cpp)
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
    add_executable(MouseInputTest tests/MouseInputTest.cpp)
    target_include_directories(MouseInputTest PRIVATE src/mouse)
    target_compile_features(MouseInputTest PRIVATE cxx_std_17)
    add_test(NAME MouseInputTest COMMAND MouseInputTest)

    add_executable(KeyboardCatalogTest tests/KeyboardCatalogTest.cpp)
    target_link_libraries(KeyboardCatalogTest PRIVATE KeyboardCatalog)
    if(MSVC)
        target_compile_options(KeyboardCatalogTest PRIVATE /W4 /permissive- /utf-8)
    endif()
    add_test(NAME KeyboardCatalogTest COMMAND KeyboardCatalogTest
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/codigos.csv")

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

    add_executable(RemapStateTest tests/RemapStateTest.cpp)
    target_include_directories(RemapStateTest PRIVATE "${KEY_ASSIGNMENT_EXPERIMENT}/remapper")
    target_compile_features(RemapStateTest PRIVATE cxx_std_17)
    add_test(NAME RemapStateTest COMMAND RemapStateTest)

    if(WIN32)
        add_executable(KeyboardOpenTest tests/KeyboardOpenTest.cpp)
        target_link_libraries(KeyboardOpenTest PRIVATE InputSupport)
        add_test(NAME KeyboardOpenTest COMMAND KeyboardOpenTest)
    endif()
endif()
