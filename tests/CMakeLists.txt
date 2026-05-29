add_executable(ckpa_tests
  test_runner.cpp
  test_kernel_detection.cpp
  test_launch_detection.cpp
  test_diagnostics.cpp
  test_memory_access.cpp
  test_json_output.cpp
  test_sarif_output.cpp
)

target_include_directories(ckpa_tests PRIVATE ${CMAKE_SOURCE_DIR}/tests)

target_link_libraries(ckpa_tests PRIVATE ckpa_lib)

add_test(NAME ckpa_integration_tests COMMAND ckpa_tests)
