add_executable(
  roy_engine_tests
    test_main.cpp
    test_c_abi.cpp
    test_backend.cpp
    test_frame.cpp
    test_hardware.cpp
    test_model.cpp
    test_pipeline.cpp
)

target_link_libraries(roy_engine_tests PRIVATE roy_engine)

target_include_directories(
  roy_engine_tests
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../src
    ${CMAKE_CURRENT_SOURCE_DIR}
)

add_test(NAME roy_engine_tests COMMAND roy_engine_tests)
