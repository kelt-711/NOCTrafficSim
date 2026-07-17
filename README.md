# Mesh Interconnect Simulator Skeleton

This repository is a Phase 0 framework for the mesh interconnect training project. It follows the basic style of `LinxCoreModel`: modules inherit `SimObject`/`SimObj`, cycle execution is split into `Work()` and `Xfer()`, inter-module latency can use `SimQueue`, TOML files are converted to generated C++ config classes at build time, and statistics are emitted through `Reporter`.

## Build

```bash
cmake -S . -B build
cmake --build build
```

## Run

```bash
./build/bin/mesh_sim
```

The current binary uses the generated `MeshConfig` class. With no modules registered, `SimSys` exits without advancing cycles. New employees should implement and register the mesh modules themselves.

## Windows Build and Run

Prerequisites:

- CMake 3.16 or newer.
- Python 3.11 or newer is recommended. Python 3.9 plus the `toml` package also works.
- One C++17 compiler toolchain, such as Visual Studio 2022 Build Tools or MinGW-w64.

Visual Studio Developer PowerShell:

```powershell
# Configure with CMake.
cmake -S . -B build -G "Visual Studio 17 2022" -A x64

# Compile with CMake.
cmake --build build --config Release

# Run.
.\build\bin\Release\mesh_sim.exe
```

MinGW or Ninja:

```powershell
# Configure with CMake.
cmake -S . -B build -G "Ninja"

# Compile with CMake.
cmake --build build

# Run.
.\build\bin\mesh_sim.exe
```

The TOML file is not passed at runtime. CMake runs `tools/gen_configs.py` during the build and generates `configs/mesh_config.h` and `configs/mesh_config.cpp`; `mesh_sim.exe` uses the compiled `MeshConfig` class.

## Current Scope

Provided:

- Minimal `SimObj`, `SimSys`, `SimQueue`, `Reporter` framework under `src/include/sim` and `src/sim`.
- Minimal `tools/gen_configs.py` flow that generates `mesh_config.h/.cpp` from TOML.
- `SimSys` default/configured run loop with cycle and framework stats.
- CMake build.
- A TOML example config.

Student TODO:

- Add `N x N` mesh coordinates and XY routing.
- Add `TrafficGenerator`, `Router`, `Link`, `Network`, and `Stats` modules.
- Model link latency with `SimQueue`.
- Add finite per-port router buffers.
- Add output-port arbitration.
- Add one-to-one, one-to-all, and all-to-all traffic.
- Add CSV/JSON stats outputs.
- Add YX/random-minimal/fault-aware routing.

## Config

See [configs/xy_4x4_one_to_one.toml](configs/xy_4x4_one_to_one.toml). During CMake build, it generates `configs/mesh_config.h` and `configs/mesh_config.cpp`, which are compiled into the binary.
