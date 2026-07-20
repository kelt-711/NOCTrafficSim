file(GLOB_RECURSE MESH_MODEL_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

list(FILTER MESH_MODEL_SOURCES EXCLUDE REGEX ".*/main\\.cpp$")

add_library(mesh_model STATIC ${MESH_MODEL_SOURCES})
target_include_directories(mesh_model PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
  "${PROJECT_SOURCE_DIR}/configs"
)
target_link_libraries(mesh_model PUBLIC mesh_configs)

target_compile_options(mesh_model PRIVATE
  -Wall
  -Wextra
  -Wpedantic
)

add_executable(noc_sim "${CMAKE_CURRENT_SOURCE_DIR}/main.cpp")
target_include_directories(noc_sim PRIVATE
  "${PROJECT_SOURCE_DIR}/configs"
)
target_link_libraries(noc_sim PRIVATE mesh_model)
