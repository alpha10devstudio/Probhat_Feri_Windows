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
# Phase 04: PROBHAT FERI Bengali Unicode Engine (Engine 01)
# ---------------------------------------------------------------------------
add_library(probhat_feri_engine_provat STATIC
    Engines/ProvatFeri/ProvatConfig.cpp
    Engines/ProvatFeri/KeyMapping.cpp
    Engines/ProvatFeri/Composer.cpp
    Engines/ProvatFeri/ProvatEngine.cpp
)
target_include_directories(probhat_feri_engine_provat PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/Engines/ProvatFeri"
)
target_link_libraries(probhat_feri_engine_provat PUBLIC
    probhat_feri_shared
)

# ---------------------------------------------------------------------------
# Phase 05: BIJOY 52 Engine (Engine 02 — independent from PROBHAT FERI)
# ---------------------------------------------------------------------------
add_library(probhat_feri_engine_bijoy STATIC
    Engines/Bijoy52/BijoyConfig.cpp
    Engines/Bijoy52/KeyMapping.cpp
    Engines/Bijoy52/Composer.cpp
    Engines/Bijoy52/EncodingConverter.cpp
    Engines/Bijoy52/BijoyEngine.cpp
)
target_include_directories(probhat_feri_engine_bijoy PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/Engines/Bijoy52"
)
target_link_libraries(probhat_feri_engine_bijoy PUBLIC
    probhat_feri_shared
)

# ---------------------------------------------------------------------------
# Phase 06: ENGLISH Standard QWERTY Engine (Engine 03)
# ---------------------------------------------------------------------------
add_library(probhat_feri_engine_english STATIC
    Engines/English/EnglishConfig.cpp
    Engines/English/EnglishEngine.cpp
)
target_include_directories(probhat_feri_engine_english PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/Engines/English"
)
target_link_libraries(probhat_feri_engine_english PUBLIC
    probhat_feri_shared
)

# ---------------------------------------------------------------------------
# Phase 03 + Phase 07: Windows IME Foundation & Engine Switching / Hotkeys
#   - probhat_feri_ime_core: portable key/caret/composition/hotkey bridge
#   - probhat_feri_ime: real Windows TSF COM DLL (WIN32 only)
# ---------------------------------------------------------------------------
add_library(probhat_feri_ime_core STATIC
    WindowsIME/TextStore.cpp
    WindowsIME/CompositionManager.cpp
    WindowsIME/Win32HotkeyBackend.cpp
    WindowsIME/TSFIntegration.cpp
)
target_include_directories(probhat_feri_ime_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/WindowsIME"
)
target_link_libraries(probhat_feri_ime_core PUBLIC
    probhat_feri_main_controller
    probhat_feri_engine_provat
    probhat_feri_engine_bijoy
    probhat_feri_engine_english
)

if(WIN32)
    target_sources(probhat_feri_ime_core PRIVATE
        WindowsIME/EditSession.cpp
    )

    add_library(probhat_feri_ime SHARED
        WindowsIME/InputMethodRegistration.cpp
        WindowsIME/TextService.cpp
        WindowsIME/ProbhatFeriIme.def
    )
    set_target_properties(probhat_feri_ime PROPERTIES
        OUTPUT_NAME "ProbhatFeriIme"
    )
    target_link_libraries(probhat_feri_ime PRIVATE
        probhat_feri_ime_core
        probhat_feri_main_controller
        ole32
        oleaut32
        advapi32
        user32
        uuid
    )
endif()

# ---------------------------------------------------------------------------
# Phase 08: Font Management (per-engine collections, scanning, licensing)
# ---------------------------------------------------------------------------
add_library(probhat_feri_font_manager STATIC
    FontManager/FontScanner.cpp
    FontManager/FontFallback.cpp
    FontManager/FontSelector.cpp
    FontManager/FontInstaller.cpp
    FontManager/FontUninstaller.cpp
    FontManager/FontController.cpp
)
target_include_directories(probhat_feri_font_manager PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/FontManager"
)
target_link_libraries(probhat_feri_font_manager PUBLIC
    probhat_feri_shared
)
if(WIN32)
    target_link_libraries(probhat_feri_font_manager PRIVATE
        gdi32
        user32
        advapi32
    )
endif()

# ---------------------------------------------------------------------------
# Phase 09: Settings System (general, layout, font, hotkey, JSON persistence)
# ---------------------------------------------------------------------------
add_library(probhat_feri_settings STATIC
    Settings/GeneralSettings.cpp
    Settings/LayoutSettings.cpp
    Settings/FontSettings.cpp
    Settings/HotkeySettings.cpp
    Settings/UserPreferences.cpp
    Settings/StartupManager.cpp
    Settings/SettingsController.cpp
)
target_include_directories(probhat_feri_settings PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/Settings"
)
target_link_libraries(probhat_feri_settings PUBLIC
    probhat_feri_shared
    probhat_feri_main_controller
    probhat_feri_engine_bijoy
    probhat_feri_font_manager
)
if(WIN32)
    target_link_libraries(probhat_feri_settings PRIVATE
        advapi32
        shell32
        ole32
        uuid
    )
endif()

# ---------------------------------------------------------------------------
# Phase 10: User Interface
#   - probhat_feri_ui_core: portable bilingual ViewModel & strings
#   - probhat_feri_app: native Win32 settings & tray EXE (ProbhatFeri.exe)
# ---------------------------------------------------------------------------
add_library(probhat_feri_ui_core STATIC
    Resources/Languages/UiStrings.cpp
    Resources/UI/AppViewModel.cpp
    Resources/UI/AppLifecycle.cpp
)
target_include_directories(probhat_feri_ui_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Languages"
    "${CMAKE_CURRENT_SOURCE_DIR}/Resources/UI"
)
target_link_libraries(probhat_feri_ui_core PUBLIC
    probhat_feri_settings
)

if(WIN32)
    add_executable(probhat_feri_app WIN32
        Resources/UI/FloatingBarWindow.cpp
        Resources/UI/DesktopWindow.cpp
        Resources/UI/Main.cpp
        Resources/UI/ProbhatFeri.rc
    )
    set_target_properties(probhat_feri_app PROPERTIES
        OUTPUT_NAME "ProbhatFeri"
    )
    target_link_libraries(probhat_feri_app PRIVATE
        probhat_feri_ui_core
        comctl32
        gdi32
        user32
        shell32
        ole32
        uuid
        advapi32
    )
endif()

# ---------------------------------------------------------------------------
# Phase 12: Install / Staging Rules (excludes PDBs & unauthorized fonts)
# ---------------------------------------------------------------------------
if(WIN32)
    install(TARGETS probhat_feri_app probhat_feri_ime
        RUNTIME DESTINATION bin
        LIBRARY DESTINATION bin
    )
    install(FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/Configuration/EngineConfig.json"
        "${CMAKE_CURRENT_SOURCE_DIR}/Configuration/FontConfig.json"
        "${CMAKE_CURRENT_SOURCE_DIR}/Configuration/HotkeyConfig.json"
        DESTINATION Configuration
    )
    install(FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/Installer/FontLicense/FONT_LICENSES.md"
        DESTINATION licenses
    )
    install(FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/Installer/IMERegistration/register-ime.ps1"
        "${CMAKE_CURRENT_SOURCE_DIR}/Installer/IMERegistration/unregister-ime.ps1"
        "${CMAKE_CURRENT_SOURCE_DIR}/Installer/FontInstallation/install-fonts.ps1"
        "${CMAKE_CURRENT_SOURCE_DIR}/Installer/Dependencies/check-dependencies.ps1"
        "${CMAKE_CURRENT_SOURCE_DIR}/Installer/Uninstaller/uninstall-cleanup.ps1"
        DESTINATION scripts
    )
    # Verified redistributable open-source fonts ONLY (never SutonnyMJ or unverified Nikosh)
    install(DIRECTORY
        "${CMAKE_CURRENT_SOURCE_DIR}/FontManager/ProvatFeriFonts/NotoSansBengali"
        "${CMAKE_CURRENT_SOURCE_DIR}/FontManager/ProvatFeriFonts/HindSiliguri"
        "${CMAKE_CURRENT_SOURCE_DIR}/FontManager/EnglishFonts/Inter"
        "${CMAKE_CURRENT_SOURCE_DIR}/FontManager/EnglishFonts/Roboto"
        DESTINATION fonts
    )
endif()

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

    add_executable(windows_ime_core_tests
        Tests/IntegrationTests/WindowsImeCoreTests.cpp
    )
    target_link_libraries(windows_ime_core_tests PRIVATE
        probhat_feri_ime_core
    )

    add_test(
        NAME WindowsImeCoreTests
        COMMAND windows_ime_core_tests
    )

    add_executable(provat_feri_engine_tests
        Tests/ProvatFeriTests/ProvatFeriEngineTests.cpp
    )
    target_link_libraries(provat_feri_engine_tests PRIVATE
        probhat_feri_engine_provat
        probhat_feri_main_controller
    )

    add_test(
        NAME ProvatFeriEngineTests
        COMMAND provat_feri_engine_tests
    )

    add_executable(bijoy52_engine_tests
        Tests/Bijoy52Tests/Bijoy52EngineTests.cpp
    )
    target_link_libraries(bijoy52_engine_tests PRIVATE
        probhat_feri_engine_bijoy
        probhat_feri_engine_provat
        probhat_feri_main_controller
    )

    add_test(
        NAME Bijoy52EngineTests
        COMMAND bijoy52_engine_tests
    )

    add_executable(english_engine_tests
        Tests/EnglishTests/EnglishEngineTests.cpp
    )
    target_link_libraries(english_engine_tests PRIVATE
        probhat_feri_engine_english
        probhat_feri_engine_bijoy
        probhat_feri_engine_provat
        probhat_feri_main_controller
    )

    add_test(
        NAME EnglishEngineTests
        COMMAND english_engine_tests
    )

    add_executable(engine_switching_tests
        Tests/IntegrationTests/EngineSwitchingTests.cpp
    )
    target_link_libraries(engine_switching_tests PRIVATE
        probhat_feri_ime_core
    )

    add_test(
        NAME EngineSwitchingTests
        COMMAND engine_switching_tests
    )

    add_executable(font_manager_tests
        Tests/FontTests/FontManagerTests.cpp
    )
    target_link_libraries(font_manager_tests PRIVATE
        probhat_feri_font_manager
    )

    add_test(
        NAME FontManagerTests
        COMMAND font_manager_tests
    )

    add_executable(settings_tests
        Tests/IntegrationTests/SettingsTests.cpp
    )
    target_link_libraries(settings_tests PRIVATE
        probhat_feri_settings
    )

    add_test(
        NAME SettingsTests
        COMMAND settings_tests
    )

    add_executable(ui_viewmodel_tests
        Tests/IntegrationTests/UiViewModelTests.cpp
    )
    target_link_libraries(ui_viewmodel_tests PRIVATE
        probhat_feri_ui_core
    )

    add_test(
        NAME UiViewModelTests
        COMMAND ui_viewmodel_tests
    )

    add_executable(end_to_end_benchmark_tests
        Tests/IntegrationTests/EndToEndBenchmarkTests.cpp
    )
    target_link_libraries(end_to_end_benchmark_tests PRIVATE
        probhat_feri_ime_core
        probhat_feri_ui_core
    )

    add_test(
        NAME EndToEndBenchmarkTests
        COMMAND end_to_end_benchmark_tests
    )
endif()
