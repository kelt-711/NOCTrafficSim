cmake_minimum_required(VERSION 3.16)

project(mesh_interconnect_sim VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/lib)

find_package(Python3 REQUIRED COMPONENTS Interpreter)

file(GLOB TOML_CONFIGS CONFIGURE_DEPENDS configs/*.toml)
set(GENERATED_CONFIG_FILES)
foreach(TOML_CONFIG ${TOML_CONFIGS})
  get_filename_component(CONFIG_DIR ${TOML_CONFIG} DIRECTORY)
  get_filename_component(CONFIG_NAME ${TOML_CONFIG} NAME_WE)
  list(APPEND GENERATED_CONFIG_FILES
    ${CONFIG_DIR}/${CONFIG_NAME}.h
    ${CONFIG_DIR}/${CONFIG_NAME}.cpp
  )
endforeach()

add_custom_command(
  OUTPUT ${GENERATED_CONFIG_FILES}
  COMMAND ${Python3_EXECUTABLE} ${PROJECT_SOURCE_DIR}/tools/gen_configs.py
  WORKING_DIRECTORY ${PROJECT_SOURCE_DIR}
  DEPENDS ${TOML_CONFIGS} ${PROJECT_SOURCE_DIR}/tools/gen_configs.py
  COMMENT "Generating config C++ files"
  VERBATIM
)

add_library(mesh_configs STATIC ${GENERATED_CONFIG_FILES})
target_include_directories(mesh_configs PUBLIC src/include configs)

add_library(mesh_model STATIC
  src/sim/Reporter.cpp
  src/sim/SimSys.cpp
  src/sim/TestManager.cpp
)

target_include_directories(mesh_model PUBLIC src/include configs)
target_link_libraries(mesh_model PUBLIC mesh_configs)

target_compile_options(mesh_model PRIVATE
  -Wall
  -Wextra
  -Wpedantic
)

add_executable(mesh_sim src/main.cpp)
target_include_directories(mesh_sim PRIVATE configs)
target_link_libraries(mesh_sim PRIVATE mesh_model)
