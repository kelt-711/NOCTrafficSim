file(GLOB_RECURSE NOC_MODEL_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

list(FILTER NOC_MODEL_SOURCES EXCLUDE REGEX ".*/main\\.cpp$")

add_library(noc_model STATIC ${NOC_MODEL_SOURCES})
target_include_directories(noc_model PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
  "${PROJECT_SOURCE_DIR}/configs"
)
target_link_libraries(noc_model PUBLIC noc_configs)

target_compile_options(noc_model PRIVATE
  -Wall
  -Wextra
  -Wpedantic
)

add_executable(noc_sim "${CMAKE_CURRENT_SOURCE_DIR}/main.cpp")
target_include_directories(noc_sim PRIVATE
  "${PROJECT_SOURCE_DIR}/configs"
)
target_link_libraries(noc_sim PRIVATE noc_model)
