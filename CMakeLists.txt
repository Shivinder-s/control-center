cmake_minimum_required(VERSION 3.21)

project(ControlCenter VERSION 0.1.0 LANGUAGES CXX)

# ── C++ standard ──────────────────────────────────────────────────────────────
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ── Qt automoc / autorcc ──────────────────────────────────────────────────────
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

# ── Windows SDK version (required for GSMTCS / WinRT APIs, Win10 1809+) ───────
set(CMAKE_SYSTEM_VERSION "10.0.17763.0")

# ── Qt6 packages ─────────────────────────────────────────────────────────────
find_package(Qt6 REQUIRED COMPONENTS
    Core
    Gui
    Quick
    QuickControls2
    Network
    Widgets
    Svg
)

qt_standard_project_setup()

# ── Sources ───────────────────────────────────────────────────────────────────
set(CC_SOURCES
    src/main.cpp

    # Backend
    src/backend/AppModel.cpp
    src/backend/SensorPoller.cpp
    src/backend/MediaController.cpp
    src/backend/VolumeController.cpp

    # Plugins
    src/plugins/PluginManager.cpp
)

set(CC_HEADERS
    src/backend/AppModel.h
    src/backend/SensorPoller.h
    src/backend/MediaController.h
    src/backend/VolumeController.h
    src/plugins/IPlugin.h
    src/plugins/PluginManager.h
)

# ── Executable + QML module ───────────────────────────────────────────────────
qt_add_executable(ControlCenter
    ${CC_SOURCES}
    ${CC_HEADERS}
)

qt_add_qml_module(ControlCenter
    URI com.controlcenter.app
    VERSION 1.0
    QML_FILES
        ui/main.qml
        ui/widgets/WidgetCard.qml
        ui/widgets/SensorWidget.qml
        ui/widgets/MediaWidget.qml
        ui/widgets/VolumeWidget.qml
    RESOURCES
        ui/icons/tray.svg
)

# ── MSVC-specific flags ───────────────────────────────────────────────────────
if(MSVC)
    target_compile_options(ControlCenter PRIVATE
        /bigobj          # Required for C++/WinRT heavy template instantiation
        /await           # Enable coroutine support for WinRT async
        /W3              # Warning level
        /wd4996          # Suppress deprecated POSIX name warnings
    )
    target_compile_definitions(ControlCenter PRIVATE
        NOMINMAX                 # Prevent Windows.h from defining min/max macros
        WIN32_LEAN_AND_MEAN      # Trim Windows.h
        VC_EXTRA_LEAN
        UNICODE
        _UNICODE
        # Ensure WinRT headers see the right target version
        WINVER=0x0A00
        _WIN32_WINNT=0x0A00
    )
endif()

# ── Link libraries ────────────────────────────────────────────────────────────
target_link_libraries(ControlCenter PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Network
    Qt6::Widgets
    Qt6::Svg

    # Windows system libraries
    pdh.lib          # Performance Data Helper (CPU / RAM counters)
    ole32.lib        # COM initialisation
    uuid.lib         # COM GUID definitions
    windowsapp.lib   # WinRT umbrella import library (C++/WinRT)
)

# ── Include paths ─────────────────────────────────────────────────────────────
target_include_directories(ControlCenter PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

# ── Install rules (used by windeployqt6 / packaging step) ────────────────────
install(TARGETS ControlCenter
    RUNTIME DESTINATION .
)

# ── App metadata ──────────────────────────────────────────────────────────────
set_target_properties(ControlCenter PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE FALSE
    OUTPUT_NAME "ControlCenter"
)
