find_package(Qt6 6.4 REQUIRED COMPONENTS Test)

# The units under test are compiled straight into each test binary. They only
# depend on Qt Core, so the tests stay headless and do not need libmpv.
qt_add_executable(tst_playlistmanager
    tst_playlistmanager.cpp
    ../src/Playlist/PlaylistManager.cpp
    ../src/Playlist/PlaylistManager.h
)
target_include_directories(tst_playlistmanager PRIVATE ../src)
# Qt6::Gui is deliberately NOT linked: it would make QTEST_MAIN instantiate a
# QGuiApplication, which needs a display and fails on headless CI.
target_link_libraries(tst_playlistmanager PRIVATE Qt6::Test)
add_test(NAME playlistmanager COMMAND tst_playlistmanager)

qt_add_executable(tst_settings
    tst_settings.cpp
    ../src/Settings/Settings.cpp
    ../src/Settings/Settings.h
)
target_include_directories(tst_settings PRIVATE ../src)
target_link_libraries(tst_settings PRIVATE Qt6::Test)
add_test(NAME settings COMMAND tst_settings)
