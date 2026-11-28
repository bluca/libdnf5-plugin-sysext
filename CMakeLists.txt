cmake_minimum_required(VERSION 3.24)
project(libdnf5-plugin-sysext LANGUAGES CXX)

include(GNUInstallDirs)
include(CTest)
find_package(PkgConfig REQUIRED)
pkg_check_modules(DNF5 REQUIRED IMPORTED_TARGET libdnf5)
pkg_check_modules(SYSEXT_SYSTEMD REQUIRED IMPORTED_TARGET libsystemd>=257)

add_library(systemd_sysext_plugin MODULE systemd-sysext.cpp extension_guard.cpp)
set_target_properties(systemd_sysext_plugin PROPERTIES PREFIX "" OUTPUT_NAME "systemd-sysext" CXX_VISIBILITY_PRESET hidden)
target_compile_features(systemd_sysext_plugin PRIVATE cxx_std_20)
target_link_libraries(systemd_sysext_plugin PRIVATE PkgConfig::DNF5 PkgConfig::SYSEXT_SYSTEMD)

install(TARGETS systemd_sysext_plugin LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}/libdnf5/plugins")
install(FILES "00-systemd-sysext.conf" DESTINATION "${CMAKE_INSTALL_SYSCONFDIR}/dnf/libdnf5-plugins")

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
