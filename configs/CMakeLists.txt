find_package(Python3 REQUIRED COMPONENTS Interpreter)

file(GLOB TOML_CONFIGS CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/*.toml"
)

set(GENERATED_CONFIG_FILES)
foreach(TOML_CONFIG ${TOML_CONFIGS})
  get_filename_component(CONFIG_NAME ${TOML_CONFIG} NAME_WE)
  list(APPEND GENERATED_CONFIG_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/${CONFIG_NAME}.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/${CONFIG_NAME}.cpp"
  )
endforeach()

add_custom_command(
  OUTPUT ${GENERATED_CONFIG_FILES}
  COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/gen_configs.py"
  WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
  DEPENDS ${TOML_CONFIGS} "${PROJECT_SOURCE_DIR}/tools/gen_configs.py"
  COMMENT "Generating config C++ files"
  VERBATIM
)

add_library(mesh_configs STATIC ${GENERATED_CONFIG_FILES})
target_include_directories(mesh_configs PUBLIC
  "${PROJECT_SOURCE_DIR}/src/include"
  "${CMAKE_CURRENT_SOURCE_DIR}"
)
