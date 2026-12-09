add_executable(host_tests
  host/main.cpp
  host/test_string.cpp
  host/test_checksum.cpp
  host/test_path.cpp
)
target_include_directories(host_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/host)
target_compile_features(host_tests PRIVATE cxx_std_17)

add_test(NAME host_tests COMMAND host_tests)

add_custom_target(check
  COMMAND ${CMAKE_CTEST_COMMAND} --output-on-failure
  DEPENDS host_tests
  WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)
