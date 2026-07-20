cmake_minimum_required(VERSION 3.21)

project(RePlayer
    VERSION 1.0.0
    DESCRIPTION "Modern media player powered by libmpv"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

option(REPLAYER_BUILD_TESTS "Build the Qt Test suite" OFF)

# ---------------------------------------------------------------------------
# Dependencies
# ---------------------------------------------------------------------------
find_package(Qt6 6.4 REQUIRED COMPONENTS
    Widgets
    OpenGLWidgets
    Svg
)

# TextToSpeech ships as a separate module and is missing from some distro
# packages. Subtitle TTS is optional so a missing module must not break the
# build for everyone else.
find_package(Qt6 6.4 QUIET COMPONENTS TextToSpeech)
if(Qt6TextToSpeech_FOUND)
    set(REPLAYER_HAVE_TTS ON)
else()
    set(REPLAYER_HAVE_TTS OFF)
    message(STATUS "Qt6 TextToSpeech not found - subtitle TTS will be disabled")
endif()

find_package(Libmpv REQUIRED)

# ---------------------------------------------------------------------------
# Sources
# ---------------------------------------------------------------------------
set(REPLAYER_SOURCES
    src/main.cpp

    src/Core/Application.h
    src/Core/Application.cpp

    src/Playback/PlaybackEngine.h
    src/Playback/PlaybackEngine.cpp
    src/Playback/VideoWidget.h
    src/Playback/VideoWidget.cpp

    src/Playlist/PlaylistManager.h
    src/Playlist/PlaylistManager.cpp

    src/Subtitle/SubtitleManager.h
    src/Subtitle/SubtitleManager.cpp

    src/Audio/AudioManager.h
    src/Audio/AudioManager.cpp

    src/Settings/Settings.h
    src/Settings/Settings.cpp

    src/Theme/ThemeManager.h
    src/Theme/ThemeManager.cpp

    src/TTS/TtsManager.h
    src/TTS/TtsManager.cpp

    src/Platform/NativeWindow.h
    src/Platform/NativeWindow.cpp

    src/UI/MainWindow.h
    src/UI/MainWindow.cpp
    src/UI/TitleBar.h
    src/UI/TitleBar.cpp
    src/UI/ControlBar.h
    src/UI/ControlBar.cpp
    src/UI/SeekBar.h
    src/UI/SeekBar.cpp
    src/UI/PlaylistSidebar.h
    src/UI/PlaylistSidebar.cpp
    src/UI/SettingsDialog.h
    src/UI/SettingsDialog.cpp

    src/WindowsIntegration/FileAssociations.h
    src/WindowsIntegration/FileAssociations.cpp

    resources/resources.qrc
)

# The Windows resource script embeds replayer.ico, which is a binary asset that
# may be absent from a fresh checkout. Only compile it when the icon is there.
if(WIN32 AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/resources/replayer.ico")
    list(APPEND REPLAYER_SOURCES resources/app.rc)
elseif(WIN32)
    message(STATUS "resources/replayer.ico missing - building without app icon")
endif()

qt_add_executable(RePlayer WIN32 MACOSX_BUNDLE ${REPLAYER_SOURCES})

target_include_directories(RePlayer PRIVATE src)

target_link_libraries(RePlayer PRIVATE
    Qt6::Widgets
    Qt6::OpenGLWidgets
    Qt6::Svg
    Libmpv::Libmpv
)

if(REPLAYER_HAVE_TTS)
    target_link_libraries(RePlayer PRIVATE Qt6::TextToSpeech)
    target_compile_definitions(RePlayer PRIVATE REPLAYER_HAVE_TTS)
endif()

if(WIN32)
    target_link_libraries(RePlayer PRIVATE dwmapi user32 shell32 advapi32)
    target_compile_definitions(RePlayer PRIVATE
        NOMINMAX
        WIN32_LEAN_AND_MEAN
        UNICODE
        _UNICODE
    )
endif()

if(APPLE)
    set_target_properties(RePlayer PROPERTIES
        MACOSX_BUNDLE_BUNDLE_NAME "RePlayer"
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.replayer.RePlayer"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    )
endif()

if(MSVC)
    target_compile_options(RePlayer PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(RePlayer PRIVATE -Wall -Wextra)
endif()

# ---------------------------------------------------------------------------
# Deploy helpers
# ---------------------------------------------------------------------------
if(WIN32)
    if(LIBMPV_RUNTIME_DLL)
        add_custom_command(TARGET RePlayer POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${LIBMPV_RUNTIME_DLL}" "$<TARGET_FILE_DIR:RePlayer>"
            COMMENT "Copying libmpv runtime DLL"
        )
    endif()

    find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${Qt6_DIR}/../../../bin")
    if(WINDEPLOYQT_EXECUTABLE)
        add_custom_command(TARGET RePlayer POST_BUILD
            COMMAND "${WINDEPLOYQT_EXECUTABLE}" --no-translations
                    "$<TARGET_FILE:RePlayer>"
            COMMENT "Running windeployqt"
        )
    endif()
endif()

if(REPLAYER_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

install(TARGETS RePlayer
    RUNTIME DESTINATION bin
    BUNDLE  DESTINATION .
)
