cmake_minimum_required(VERSION 3.20)

project(ProbhatFeriWindows
    VERSION 0.1.0
    DESCRIPTION "PROBHAT FERI WINDOWS - Native Windows Input Method Editor (IME)"
    LANGUAGES CXX
)

# ---------------------------------------------------------------------------
# Global C++20 configuration
# ---------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(PROBHAT_FERI_BUILD_TESTS "Build PROBHAT FERI unit and integration tests" ON)

# ---------------------------------------------------------------------------
# Compiler & Windows SDK configuration
# ---------------------------------------------------------------------------
add_library(probhat_feri_build_options INTERFACE)

if(MSVC)
    target_compile_options(probhat_feri_build_options INTERFACE
        /W4
        /permissive-
        /utf-8
        /EHsc
    )
    target_compile_definitions(probhat_feri_build_options INTERFACE
        UNICODE
        _UNICODE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
        _WIN32_WINNT=0x0A00
        WINVER=0x0A00
    )
    # Generate PDB symbols for developer debugging without embedding into user installer
    target_compile_options(probhat_feri_build_options INTERFACE
        $<$<CONFIG:Debug>:/Zi>
        $<$<CONFIG:RelWithDebInfo>:/Zi>
    )
else()
    target_compile_options(probhat_feri_build_options INTERFACE
        -Wall
        -Wextra
        -Wpedantic
    )
endif()

# ---------------------------------------------------------------------------
# Phase 01: Shared pure C++20 contracts (OS-independent headers)
# ---------------------------------------------------------------------------
add_library(probhat_feri_shared INTERFACE)
target_include_directories(probhat_feri_shared INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/Shared"
)
target_link_libraries(probhat_feri_shared INTERFACE
    probhat_feri_build_options
)
target_sources(probhat_feri_shared INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/Shared/CommonTypes.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Shared/InputEvent.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Shared/OutputEvent.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Shared/EngineInterface.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Shared/FontInterface.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/Shared/EncodingInterface.h"
)

# ---------------------------------------------------------------------------
# Phase 02: Main Controller (OS-independent core coordinator)
# ---------------------------------------------------------------------------
add_library(probhat_feri_main_controller STATIC
    MainController/StateManager.cpp
    MainController/EngineManager.cpp
    MainController/HotkeyManager.cpp
    MainController/InputRouter.cpp
    MainController/Controller.cpp
)
target_include_directories(probhat_feri_main_controller PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/MainController"
)
target_link_libraries(probhat_feri_main_controller PUBLIC
    probhat_feri_shared
)

# ---------------------------------------------------------------------------
# Subsequent phase targets will be added incrementally here as implemented:
#   Phase 03: WindowsIME/ (TSF COM DLL - WIN32 only)
#   Phase 04: Engines/ProvatFeri/
#   Phase 05: Engines/Bijoy52/
#   Phase 06: Engines/English/
#   Phase 08: FontManager/
#   Phase 09: Settings/
#   Phase 10: Desktop UI
#   Phase 12: Installer (PROBHAT-FERI-Setup.exe / PROBHAT-FERI.msi)
# ---------------------------------------------------------------------------

# ---------------------------------------------------------------------------
# Tests (CTest)
# ---------------------------------------------------------------------------
if(PROBHAT_FERI_BUILD_TESTS)
    enable_testing()

    add_executable(foundation_interface_tests
        Tests/IntegrationTests/FoundationInterfaceTests.cpp
    )
    target_link_libraries(foundation_interface_tests PRIVATE
        probhat_feri_shared
    )

    add_test(
        NAME FoundationInterfaceTests
        COMMAND foundation_interface_tests
    )

    add_executable(main_controller_tests
        Tests/IntegrationTests/MainControllerTests.cpp
    )
    target_link_libraries(main_controller_tests PRIVATE
        probhat_feri_main_controller
    )

    add_test(
        NAME MainControllerTests
        COMMAND main_controller_tests
    )
endif()
