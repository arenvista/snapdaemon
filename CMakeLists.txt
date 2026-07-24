cmake_minimum_required(VERSION 3.10)

project(SnapDaemon VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED True)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_compile_options(-Wall -Wextra)

# Core logic shared by the daemon and the unit tests. Keeping the SOCD/config/
# device logic in a library lets the tests link it without pulling in main().
add_library(snapcore STATIC
    src/snaptap.cpp
    src/config.cpp
    src/keynames.cpp
    src/devices.cpp
    src/daemon.cpp
    src/keyboard.cpp
)
target_include_directories(snapcore PUBLIC src)
target_compile_definitions(snapcore PUBLIC SNAPDAEMON_VERSION="${PROJECT_VERSION}")

add_executable(snapdaemon src/main.cpp)
target_link_libraries(snapdaemon PRIVATE snapcore)

# --- Tests ----------------------------------------------------------------
enable_testing()
add_executable(test_snaptap tests/test_snaptap.cpp)
target_link_libraries(test_snaptap PRIVATE snapcore)
add_test(NAME snaptap COMMAND test_snaptap)

# --- Install --------------------------------------------------------------
# Configure with -DCMAKE_INSTALL_PREFIX=/usr for a system install: GNUInstallDirs
# then resolves SYSCONFDIR to /etc, matching the paths baked into the systemd unit.
include(GNUInstallDirs)

# systemd looks for units under <prefix>/lib/systemd/system.
set(SNAPDAEMON_SYSTEMD_DIR "${CMAKE_INSTALL_PREFIX}/lib/systemd/system"
    CACHE PATH "Directory for the systemd service unit")

install(TARGETS snapdaemon RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES config.cfg DESTINATION ${CMAKE_INSTALL_FULL_SYSCONFDIR}/snapdaemon)
install(FILES packaging/snapdaemon.service DESTINATION ${SNAPDAEMON_SYSTEMD_DIR})
install(FILES packaging/99-snapdaemon-uinput.rules
        DESTINATION ${CMAKE_INSTALL_FULL_SYSCONFDIR}/udev/rules.d)
