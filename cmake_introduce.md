# CMake 入门：以 mesh_interconnect_sim 为例

本文面向刚接触 CMake 的新同事，目的是帮助读者理解 CMake 的基本概念和现代 CMake 的工作方式。`mesh_interconnect_sim` 只是本文使用的讲解样例，用来把 CMake 概念落到真实文件上。

本文不是 `mesh_interconnect_sim` 的项目 README，不负责完整介绍项目功能、仿真模型、运行参数或开发任务。需要了解项目本身时，应阅读 `README.md`；阅读本文时，应重点关注 CMake 如何组织构建、target 如何表达依赖，以及配置文件如何在构建阶段生成 C++ 代码。

阅读完本文后，应当能回答下面几个问题：

- CMake 在编译流程里负责什么。
- `cmake -S . -B build` 和 `cmake --build build` 分别做什么。
- 什么是 target，为什么现代 CMake 围绕 target 组织。
- `PUBLIC`、`PRIVATE`、`INTERFACE` 的区别是什么。
- 本项目如何把 TOML 配置文件生成 C++ 代码并参与编译。

开始前需要准备：

- CMake 3.16 或更新版本。
- 支持 C++17 的编译器，例如 GCC、Clang、Visual Studio 2022 Build Tools 或 MinGW-w64。
- Python 3。Python 用于运行 `tools/gen_configs.py`，把 TOML 配置生成 C++ 代码。

## 1. CMake 是什么

CMake 不是编译器，也不是最终执行编译动作的构建工具。它是一个**构建系统生成器**。

常见构建流程如下：

```bash
cmake -S . -B build
cmake --build build
```

第一步 `cmake -S . -B build` 会读取源码目录下的 `CMakeLists.txt`，在 `build/` 目录里生成真正的构建文件，例如 Makefile、Ninja 文件或 Visual Studio 工程文件。

第二步 `cmake --build build` 会调用实际构建工具去执行编译和链接。

可以把整个流程理解成：

```text
CMakeLists.txt
  -> cmake configure/generate
     -> Makefile / Ninja files / Visual Studio project
        -> compiler / linker
           -> executable / library
```

因此，写 CMakeLists 的核心不是“手动调用编译器”，而是声明项目里有哪些构建目标、这些目标依赖哪些源码和库、需要哪些 include 路径和编译选项。

## 2. 如何阅读这份文档里的项目示例

阅读本文时，不需要先理解 `mesh_interconnect_sim` 的业务逻辑。只需要把它当成一个普通 C++ 工程，用来观察 CMake 如何描述下面几类信息：

- 项目使用什么语言和标准。
- 源码文件如何组成库和可执行文件。
- include 路径、链接关系和编译选项挂在哪些 target 上。
- 构建过程中如何运行脚本生成代码。
- 最终构建产物输出到哪里。

看 CMake 文件时，建议从顶层 `CMakeLists.txt` 开始，再顺着 `add_subdirectory(...)` 进入子目录。每进入一个子目录，都先找 `add_library(...)`、`add_executable(...)` 和 `target_*` 命令，因为这些命令通常决定了这个目录对构建系统的主要贡献。

## 3. 本项目的 CMake 结构

`mesh_interconnect_sim` 的 CMake 结构比较典型：

```text
mesh_interconnect_sim/
├── CMakeLists.txt
├── configs/
│   ├── CMakeLists.txt
│   ├── simtop_config.toml
│   ├── simtop_config.h    # 构建时生成
│   └── simtop_config.cpp  # 构建时生成
├── src/
│   ├── CMakeLists.txt
│   ├── main.cpp
│   ├── include/sim/*.h
│   └── sim/*.cpp
└── tools/
    └── gen_configs.py
```

其中：

- 顶层 `CMakeLists.txt` 负责项目级配置，并把构建流程分发到子目录。
- `configs/CMakeLists.txt` 负责配置代码生成和 `noc_configs` 静态库。
- `src/CMakeLists.txt` 负责仿真框架库 `noc_model` 和可执行文件 `noc_sim`。

顶层 `CMakeLists.txt` 内容如下：

```cmake
cmake_minimum_required(VERSION 3.16)

project(mesh_interconnect_sim VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${PROJECT_BINARY_DIR}/lib)

add_subdirectory(configs)
add_subdirectory(src)
```

逐行看，它做了这些事：

- `cmake_minimum_required(VERSION 3.16)`：要求 CMake 版本至少为 3.16。
- `project(... LANGUAGES CXX)`：声明项目名、版本和使用的语言。
- `CMAKE_CXX_STANDARD 17`：要求使用 C++17。
- `CMAKE_CXX_STANDARD_REQUIRED ON`：如果编译器不支持 C++17，则配置失败。
- `CMAKE_CXX_EXTENSIONS OFF`：尽量使用标准 C++，不默认启用编译器私有扩展。
- `CMAKE_*_OUTPUT_DIRECTORY`：把构建产物统一放到 `build/bin` 和 `build/lib`。
- `add_subdirectory(configs)`、`add_subdirectory(src)`：继续处理子目录里的 `CMakeLists.txt`。

## 4. Target 是现代 CMake 的核心

现代 CMake 最重要的概念是 **target**。target 表示一个构建目标，常见类型包括：

```cmake
add_library(noc_model STATIC ...)
add_executable(noc_sim ...)
```

本项目主要有三个 target：

| Target | 类型 | 作用 |
| --- | --- | --- |
| `noc_configs` | 静态库 | 编译由 TOML 生成的配置代码 |
| `noc_model` | 静态库 | 编译仿真框架代码 |
| `noc_sim` | 可执行文件 | 编译 `main.cpp`，生成最终程序 |

它们的依赖关系是：

```text
noc_sim
  -> noc_model
     -> noc_configs
```

也就是说，最终运行的是 `noc_sim`，它链接 `noc_model`；`noc_model` 又链接 `noc_configs`。

`src/CMakeLists.txt` 中的关键代码如下：

```cmake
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
```

这里有一个很重要的点：`target_link_libraries(noc_sim PRIVATE noc_model)` 不只是把库文件传给链接器。CMake 还会根据 target 之间的依赖关系传播必要的 include 路径、编译定义、编译选项等 target 属性。

因此，现代 CMake 推荐写法是：

- 把 include 路径挂到具体 target 上。
- 把依赖库挂到具体 target 上。
- 把编译选项挂到具体 target 上。
- 尽量避免大量使用全局 include 路径或全局编译选项。

## 5. PUBLIC / PRIVATE / INTERFACE

`PUBLIC`、`PRIVATE`、`INTERFACE` 是新同事最容易混淆的三个关键字。它们描述的是 target 属性如何传播。

| 关键字 | 当前 target 自己使用 | 依赖当前 target 的其他 target 使用 |
| --- | --- | --- |
| `PRIVATE` | 是 | 否 |
| `PUBLIC` | 是 | 是 |
| `INTERFACE` | 否 | 是 |

以本项目为例：

```cmake
target_include_directories(noc_model PUBLIC
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
  "${PROJECT_SOURCE_DIR}/configs"
)

target_link_libraries(noc_model PUBLIC noc_configs)

target_link_libraries(noc_sim PRIVATE noc_model)
```

`noc_model` 的公开头文件位于 `src/include`，并且可能包含生成出来的配置头文件，例如 `simtop_config.h`。因此，使用 `noc_model` 的 target 也需要知道这些 include 路径，所以这里使用 `PUBLIC` 是合理的。

`noc_sim` 链接 `noc_model` 使用 `PRIVATE`，表示 `noc_model` 是 `noc_sim` 自己的实现依赖。由于 `noc_sim` 是最终可执行文件，通常没有其他 target 再依赖它，所以这里使用 `PRIVATE` 即可。

一个简单判断方法：

- 只在当前 `.cpp` 里用到的依赖，通常是 `PRIVATE`。
- 出现在当前 target 公开头文件里的依赖，通常是 `PUBLIC`。
- 只用来给下游传递属性、自己不编译源码的目标，通常用 `INTERFACE`。

## 6. 源码如何被加入构建

`src/CMakeLists.txt` 使用了 `file(GLOB_RECURSE ...)` 自动收集源码：

```cmake
file(GLOB_RECURSE NOC_MODEL_SOURCES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

list(FILTER NOC_MODEL_SOURCES EXCLUDE REGEX ".*/main\\.cpp$")
```

这段逻辑会：

1. 找到 `src/` 目录下所有 `.cpp` 文件。
2. 从列表中排除 `main.cpp`。
3. 剩余源码用于构建静态库 `noc_model`。

`main.cpp` 被单独用于构建可执行文件：

```cmake
add_executable(noc_sim "${CMAKE_CURRENT_SOURCE_DIR}/main.cpp")
```

这种写法的优点是新增普通 `.cpp` 文件时通常不需要手动修改 CMake。

它的缺点是构建入口变化不够显式。在更大型、更严肃的工程中，很多团队更喜欢手动列出源码文件，因为代码评审时能清楚看到“哪些文件被加入了构建”。本项目作为培训项目，使用 `GLOB_RECURSE` 可以接受，但新同事需要知道它不是唯一写法。

## 7. 配置生成：本项目的构建亮点

本项目不是只编译已有 C++ 文件，还会在构建过程中把 TOML 配置文件转换成 C++ 代码。

`configs/CMakeLists.txt` 首先寻找 Python 解释器：

```cmake
find_package(Python3 REQUIRED COMPONENTS Interpreter)
```

然后收集所有 TOML 配置文件：

```cmake
file(GLOB TOML_CONFIGS CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/*.toml"
)
```

接着根据每个 TOML 文件推导出生成文件名：

```cmake
set(GENERATED_CONFIG_FILES)
foreach(TOML_CONFIG ${TOML_CONFIGS})
  get_filename_component(CONFIG_NAME ${TOML_CONFIG} NAME_WE)
  list(APPEND GENERATED_CONFIG_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/${CONFIG_NAME}.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/${CONFIG_NAME}.cpp"
  )
endforeach()
```

例如 `configs/simtop_config.toml` 会对应生成：

```text
configs/simtop_config.h
configs/simtop_config.cpp
```

真正的生成动作由 `add_custom_command` 描述：

```cmake
add_custom_command(
  OUTPUT ${GENERATED_CONFIG_FILES}
  COMMAND ${Python3_EXECUTABLE} "${PROJECT_SOURCE_DIR}/tools/gen_configs.py"
  WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
  DEPENDS ${TOML_CONFIGS} "${PROJECT_SOURCE_DIR}/tools/gen_configs.py"
  COMMENT "Generating config C++ files"
  VERBATIM
)
```

这段配置表达的是：

- 输出文件是 `${GENERATED_CONFIG_FILES}`。
- 生成命令是调用 `tools/gen_configs.py`。
- 工作目录是项目根目录。
- 如果 TOML 文件或生成脚本变化，就需要重新生成。
- `VERBATIM` 要求 CMake 正确处理命令参数转义，建议保留。

最后，生成出来的代码被编译成静态库：

```cmake
add_library(noc_configs STATIC ${GENERATED_CONFIG_FILES})
target_include_directories(noc_configs PUBLIC
  "${PROJECT_SOURCE_DIR}/src/include"
  "${CMAKE_CURRENT_SOURCE_DIR}"
)
```

这就是典型的“构建时生成代码”流程：

```text
configs/*.toml
  -> tools/gen_configs.py
     -> configs/*_config.h / configs/*_config.cpp
        -> noc_configs
           -> noc_model
              -> noc_sim
```

这个例子很适合用来说明：CMake 不只是描述 C++ 编译，也可以描述生成文件、文件依赖和构建顺序。

## 8. 常用变量解释

本项目里出现了几个常见 CMake 变量：

| 变量 | 含义 |
| --- | --- |
| `PROJECT_SOURCE_DIR` | 顶层项目源码目录，本项目中通常是 `mesh_interconnect_sim/` |
| `PROJECT_BINARY_DIR` | 顶层构建目录，本项目中通常是 `mesh_interconnect_sim/build/` |
| `CMAKE_CURRENT_SOURCE_DIR` | 当前正在处理的 `CMakeLists.txt` 所在目录 |
| `Python3_EXECUTABLE` | `find_package(Python3 ...)` 找到的 Python 解释器路径 |
| `CMAKE_RUNTIME_OUTPUT_DIRECTORY` | 可执行文件输出目录 |
| `CMAKE_ARCHIVE_OUTPUT_DIRECTORY` | 静态库输出目录 |
| `CMAKE_LIBRARY_OUTPUT_DIRECTORY` | 动态库输出目录 |

需要特别注意 `PROJECT_SOURCE_DIR` 和 `CMAKE_CURRENT_SOURCE_DIR` 的区别：

- 在顶层 `CMakeLists.txt` 中，它们通常相同。
- 在 `configs/CMakeLists.txt` 中，`CMAKE_CURRENT_SOURCE_DIR` 是 `configs/`。
- 在 `src/CMakeLists.txt` 中，`CMAKE_CURRENT_SOURCE_DIR` 是 `src/`。

写子目录 CMake 时，应优先使用 `CMAKE_CURRENT_SOURCE_DIR` 表达“当前目录下的文件”，使用 `PROJECT_SOURCE_DIR` 表达“项目根目录下的文件”。

## 9. 为什么推荐 out-of-source build

本项目推荐这样构建：

```bash
cmake -S . -B build
cmake --build build
```

这种方式叫 **out-of-source build**，意思是构建产物放在源码目录之外的独立构建目录里。

它的好处包括：

- 源码目录保持干净。
- 中间文件、缓存文件和最终产物集中放在 `build/`。
- 需要重新配置时，可以删除 `build/` 后重新生成。
- 可以同时维护多个构建目录，例如 `build-debug`、`build-release`、`build-clang`。

常见用法：

```bash
cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build-debug

cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release
```

构建完成后，本项目可执行文件通常位于：

```bash
./build/bin/noc_sim
```

## 10. Debug / Release 与生成器差异

CMake 支持不同生成器。不同生成器选择 Debug/Release 的方式不完全一样。

对于 Makefile、Ninja 这类**单配置生成器**，通常在配置阶段指定：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

或：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

对于 Visual Studio 这类**多配置生成器**，通常在构建阶段指定：

```bash
cmake -S . -B build -G "Visual Studio 17 2022"
cmake --build build --config Release
```

这是一个常见答疑点：`CMAKE_BUILD_TYPE` 对 Visual Studio 这类多配置生成器通常不起主要作用，实际构建配置由 `--config` 选择。

## 11. Configure、Generate、Build 的区别

日常使用中，大家经常把 `cmake -S . -B build` 简称为“配置 CMake”。更准确地说，它包含两个阶段：

- Configure：执行 `CMakeLists.txt`，检查编译器、查找依赖、计算变量和 target。
- Generate：根据 configure 的结果生成后端构建文件，例如 Makefile 或 Ninja 文件。

然后 `cmake --build build` 才是 Build 阶段：

- 编译 `.cpp`。
- 运行必要的自定义命令，例如本项目里的配置代码生成。
- 链接静态库和可执行文件。

因此，如果只改了 `.cpp` 文件，通常只需要重新执行：

```bash
cmake --build build
```

如果改了 `CMakeLists.txt`，大多数生成器会自动触发重新配置；手动重新执行下面命令也可以：

```bash
cmake -S . -B build
```

## 12. 新增代码时应该怎么改 CMake

本项目当前使用 `GLOB_RECURSE` 自动收集 `src/` 下的 `.cpp` 文件，所以一般新增实现文件时不需要修改 `src/CMakeLists.txt`：

```text
src/sim/NewModule.cpp
src/include/sim/NewModule.h
```

只要文件放在 `src/` 下，`NewModule.cpp` 通常会自动加入 `noc_model`。

但有几类变化仍然需要改 CMake：

- 新增一个可执行程序，需要新的 `add_executable(...)`。
- 新增一个独立库，需要新的 `add_library(...)`。
- 新增第三方依赖，需要 `find_package(...)` 和 `target_link_libraries(...)`。
- 新增 include 根目录，需要 `target_include_directories(...)`。
- 新增编译宏或编译选项，需要 `target_compile_definitions(...)` 或 `target_compile_options(...)`。
- 新增测试，需要 `enable_testing()` 和 `add_test(...)`。

一个重要习惯是：新增配置时优先思考“这个属性属于哪个 target”，而不是直接加全局配置。

## 13. 从这个示例可以学到的工程取舍

作为 CMake 入门示例，当前构建脚本足够清晰，但也有一些可以用于理解工程习惯的点。

第一，`configs/*_config.h` 和 `configs/*_config.cpp` 是生成文件，但当前生成在源码目录 `configs/` 下。团队需要明确生成文件是否提交到仓库。如果不提交生成物，就要确保首次构建时生成流程可靠；如果提交生成物，就要避免手写修改生成文件。

第二，`file(GLOB_RECURSE ...)` 简洁，但大型项目可维护性一般。它减少了新增文件时修改 CMake 的成本，也降低了代码评审中发现“新增文件是否进入构建”的显式程度。

第三，`target_compile_options(noc_model PRIVATE -Wall -Wextra -Wpedantic)` 目前只作用于 `noc_model`，不作用于 `noc_configs` 和 `noc_sim`。这可以用来讲 target 粒度：编译选项挂在哪里，就只影响哪里以及按可见性传播到哪里。

第四，当前项目还没有测试 target。如果后续加入单元测试，可以自然引入：

```cmake
enable_testing()
add_test(NAME some_test COMMAND some_test_binary)
```

第五，本项目没有安装导出逻辑，例如 `install(...)`、`export(...)`、`find_package` 配套配置等。对于内部训练项目这没问题；如果未来要作为可复用库发布，就需要补充安装和包配置。

## 14. CMake Cache 和 -D 参数

执行下面命令时：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
```

`-D` 后面的内容是在配置阶段传给 CMake 的变量。很多这类变量会被写入 `build/CMakeCache.txt`，后续再次执行 `cmake -S . -B build` 时，CMake 会继续使用缓存里的值。

这解释了一个常见现象：有时修改命令行参数后，构建目录仍然表现得像旧配置。原因可能是旧值还在 `CMakeCache.txt` 中。遇到这种情况，可以：

```bash
# 重新指定变量
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

# 或者删除构建目录，重新生成一份干净配置
rm -rf build
cmake -S . -B build
```

需要区分两类参数：

- `cmake -S . -B build -D...`：配置阶段参数，用来影响 CMake 如何生成构建系统。
- `cmake --build build -- ...`：传给底层构建工具的参数，是否可用取决于 Make、Ninja 或其他生成器。

对新同事来说，先记住一点即可：如果修改的是 CMake 配置，例如构建类型、编译器、工具链或依赖路径，优先想到配置阶段和 `CMakeCache.txt`；如果只是重新编译源码，通常只需要 `cmake --build build`。

## 15. 后续自学方向

前面的内容足够支撑新同事读懂本项目的 CMake。继续学习时，可以按下面几个方向扩展。它们不是本项目当前必须掌握的内容，但在更大的 C++ 工程里很常见。

### 15.1 install 和 export

前面讲的 `add_library(...)`、`add_executable(...)` 解决的是“如何在当前构建目录里编译出目标”。如果一个库要被安装到系统目录、SDK 目录或发布包里，就需要学习：

```cmake
install(TARGETS mylib ...)
install(FILES ...)
install(DIRECTORY ...)
```

如果希望其他项目通过 `find_package(mylib)` 使用这个库，还需要学习 export 和 package config：

```cmake
install(EXPORT ...)
export(...)
configure_package_config_file(...)
```

可以先理解一个目标：让库的头文件、库文件和 CMake target 信息一起被安装出去，使下游项目不需要手动写 include 路径和库路径。

### 15.2 find_package 和包管理

`find_package(...)` 用来查找外部依赖，例如：

```cmake
find_package(Python3 REQUIRED COMPONENTS Interpreter)
find_package(Threads REQUIRED)
```

找到依赖后，现代 CMake 通常会提供 imported target，例如：

```cmake
target_link_libraries(my_target PRIVATE Threads::Threads)
```

常见包管理方式包括系统包管理器、vcpkg、Conan，或公司内部 SDK。无论依赖来自哪里，CMake 侧最重要的是尽量使用依赖方提供的 target，而不是手写一堆 include 路径和库文件路径。

### 15.3 FetchContent 和 ExternalProject

有些项目会在配置或构建阶段拉取第三方源码。CMake 常见方式包括：

```cmake
include(FetchContent)
FetchContent_Declare(...)
FetchContent_MakeAvailable(...)
```

`FetchContent` 更适合把第三方 CMake 项目并入当前构建；`ExternalProject` 更像独立构建外部项目。入门时不需要急着使用它们，但看到相关代码时，应先判断第三方依赖是“并入当前构建”还是“作为外部工程单独构建”。

### 15.4 CTest

CMake 自带测试入口 CTest。最小用法是：

```cmake
enable_testing()
add_executable(unit_test ...)
add_test(NAME unit_test COMMAND unit_test)
```

然后执行：

```bash
ctest --test-dir build
```

在更完整的工程里，还会涉及测试标签、超时、并行测试、失败输出、覆盖率和 CI 集成。对新同事来说，先理解 `add_test(...)` 是把一个可执行命令注册成测试即可。

### 15.5 toolchain file 和交叉编译

交叉编译指的是“在当前机器上构建给另一种平台运行的程序”，例如在 x86 Linux 上构建 ARM Linux 程序。CMake 通常通过 toolchain file 描述目标平台和编译器：

```bash
cmake -S . -B build-arm -DCMAKE_TOOLCHAIN_FILE=cmake/arm-toolchain.cmake
```

toolchain file 里常见内容包括：

```cmake
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR arm)
set(CMAKE_C_COMPILER arm-linux-gnueabihf-gcc)
set(CMAKE_CXX_COMPILER arm-linux-gnueabihf-g++)
```

学习这个主题时，要重点区分构建机、目标机、编译器、sysroot 和依赖库查找路径。

### 15.6 Presets

较新的 CMake 项目常用 `CMakePresets.json` 固化配置命令，避免每个人手写不同参数：

```json
{
  "version": 3,
  "configurePresets": [
    {
      "name": "debug",
      "generator": "Ninja",
      "binaryDir": "build-debug",
      "cacheVariables": {
        "CMAKE_BUILD_TYPE": "Debug"
      }
    }
  ]
}
```

使用方式是：

```bash
cmake --preset debug
cmake --build --preset debug
```

当项目配置参数变多时，Presets 比文档里散落多条命令更容易维护。

### 15.7 生成器表达式

生成器表达式是在 generate 阶段求值的特殊表达式，常见形式是 `$<...>`。例如按构建类型设置编译定义：

```cmake
target_compile_definitions(my_target PRIVATE
  $<$<CONFIG:Debug>:ENABLE_DEBUG_CHECKS>
)
```

它很强大，也容易降低可读性。看到生成器表达式时，先确认它是在为不同配置、不同编译器、不同平台或不同依赖方生成不同属性。

### 15.8 阅读顺序建议

后续自学不建议一次性铺开。比较实用的顺序是：

1. 先熟悉 `find_package`、imported target 和常见依赖链接方式。
2. 再学习 CTest，把测试接入构建和 CI。
3. 如果项目要发布给别人使用，再学习 `install`、`export` 和 package config。
4. 如果团队需要统一构建命令，再学习 `CMakePresets.json`。
5. 如果涉及嵌入式、异构平台或 SDK，再学习 toolchain file 和交叉编译。
6. 最后再深入 FetchContent、ExternalProject 和生成器表达式。

## 16. 常用 CMake 命令速查

在项目根目录下执行：

```bash
# 配置并生成构建系统
cmake -S . -B build

# 构建
cmake --build build

# 显示更详细的编译命令，便于观察 include 路径、编译选项和链接命令
cmake --build build --verbose

# 构建 Debug 版本，适用于 Makefile/Ninja 等单配置生成器
cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build-debug

# 构建 Release 版本，适用于 Makefile/Ninja 等单配置生成器
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release

# Visual Studio 多配置生成器示例
cmake -S . -B build -G "Visual Studio 17 2022"
cmake --build build --config Release

# 验证构建产物可以执行
./build/bin/noc_sim
```

如果构建目录里的缓存状态混乱，最直接的处理方式是删除构建目录后重新配置：

```bash
rm -rf build
cmake -S . -B build
cmake --build build
```

想确认配置生成流程是否被执行，可以观察构建输出中的：

```text
Generating config C++ files
```

也可以查看 `configs/` 目录下是否生成了与 TOML 同名的 `.h` 和 `.cpp` 文件，例如：

```text
configs/simtop_config.toml
  -> configs/simtop_config.h
  -> configs/simtop_config.cpp
```

这里运行 `noc_sim` 只是为了确认 CMake 已经成功生成并编译出可执行文件。程序参数、仿真行为和训练任务不是本文重点，应该回到 `README.md` 中查看。
