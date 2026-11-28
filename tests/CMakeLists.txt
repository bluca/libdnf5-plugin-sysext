find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_executable(test_sysext_guard guard_client.cpp ../extension_guard.cpp)
target_compile_features(test_sysext_guard PRIVATE cxx_std_20)
target_link_libraries(test_sysext_guard PRIVATE PkgConfig::SYSEXT_SYSTEMD)
add_test(NAME test_systemd_sysext
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test_sysext.py $<TARGET_FILE:test_sysext_guard>)
set_tests_properties(test_systemd_sysext PROPERTIES TIMEOUT 30)
