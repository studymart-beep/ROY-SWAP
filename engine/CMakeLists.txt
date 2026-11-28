set(ROY_ENGINE_SOURCES
    src/c_api.cpp
    src/config.cpp
    src/engine.cpp
    src/error.cpp
    src/frame.cpp
    src/hardware.cpp
    src/metrics.cpp
    src/model.cpp
    src/pipeline.cpp
    src/processing_backend.cpp
    src/quality.cpp
    src/sha256.cpp
)

add_library(roy_engine STATIC ${ROY_ENGINE_SOURCES})

target_include_directories(
  roy_engine
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
  PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_features(roy_engine PUBLIC cxx_std_20)

if(WIN32)
  target_link_libraries(roy_engine PUBLIC psapi)
endif()

set_target_properties(
  roy_engine
  PROPERTIES
    CXX_STANDARD 20
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
)

# The public C ABI is plain C-compatible declarations. Compiling the header as
# C verifies that no C++ types leak through the boundary.
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/c_abi_compile_check.c
     "#include \"roy/roy_engine.h\"\nint main(void) { return (int)roy_engine_abi_version(); }\n")
add_library(roy_engine_c_abi_check OBJECT ${CMAKE_CURRENT_BINARY_DIR}/c_abi_compile_check.c)
target_include_directories(roy_engine_c_abi_check PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
