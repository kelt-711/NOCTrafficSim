# Mesh Interconnect Simulator Skeleton

This repository is a Phase 0 framework for the mesh interconnect training project. Modules inherit `SimObject`/`SimObj`, cycle execution is split into `Work()` and `Xfer()`, inter-module latency can use `SimQueue`, TOML files are converted to generated C++ config classes at build time, and statistics are emitted through `Reporter`.

## Build

```bash
cmake -S . -B build
cmake --build build
```

## Run

```bash
./build/bin/noc_sim
```

Log verbosity can be selected at runtime:

```bash
./build/bin/noc_sim --log-level debug
```

Supported levels are `detail`, `debug`, `info`, `warn`, `error`, `fatal`, `event`, and `none`.
Logs can be redirected with the shell:

```bash
./build/bin/noc_sim --log-level debug > results/noc_sim.log
```

TOML defaults can be overridden at runtime with repeated `-s simtop.field=value` options:

```bash
./build/bin/noc_sim -s simtop.mesh_size=8 -s simtop.injection_cycle=10 --log-level debug
```

Coordinate values use `x:y`, for example `-s simtop.traffic_source=0:0`.

The initial test generator supports:

- `one_to_all_each_node`: sources are selected one by one; each source sends one packet to every other node.
- `all_to_all_one_shot`: all sources become active from the same start cycle; each source has one packet for every other node.
- `repeated_all_to_all`: repeats `all_to_all_one_shot`; `simtop.packet_count` selects the repeat count.
- `random_uniform_low`, `random_uniform_high`, or `random_uniform`: each cycle and node independently generates a packet with `simtop.injection_rate`; `simtop.traffic_duration` selects the generation window.
- `repeated_hotspot`: every non-hotspot node repeatedly sends to `simtop.traffic_destination`; `simtop.packet_count` selects the repeat count.

Select the test at runtime:

```bash
./build/bin/noc_sim -s simtop.workload=all_to_all_one_shot --log-level debug
```

Repeated all-to-all example:

```bash
./build/bin/noc_sim -s simtop.workload=repeated_all_to_all -s simtop.packet_count=10 --log-level debug
```

Random uniform examples:

```bash
./build/bin/noc_sim -s simtop.mesh_size=8 -s simtop.workload=random_uniform_low -s simtop.traffic_duration=10000 -s simtop.injection_rate=0.01 -s simtop.random_seed=1 --log-level debug
./build/bin/noc_sim -s simtop.mesh_size=8 -s simtop.workload=random_uniform_high -s simtop.traffic_duration=10000 -s simtop.injection_rate=0.20 -s simtop.random_seed=1 --log-level debug
```

Repeated hotspot example:

```bash
./build/bin/noc_sim -s simtop.mesh_size=8 -s simtop.workload=repeated_hotspot -s simtop.traffic_destination=3:3 -s simtop.packet_count=100 --log-level debug
```

Basic config validation runs before test generation. Invalid mesh size, link latency, max cycles, routing algorithm, workload, coordinates, packet count, traffic duration, or injection rate fail at startup with an error.

During simulation, `SimSys` prints a watchdog line every 10,000 cycles with generated, issued, completed, and inflight packet counts. The run exits when all generated packets have been issued and completed. If no packet is issued or completed for more than 5,000 cycles, the run reports deadlock and exits.

By default, final statistics are printed to stdout. Set `simtop.report_to_file=true` to write the report to `simtop.report_file` instead. In `TestManager` stats, `generated_packets` is the number of packets created by the selected test, `issued_packets` is the number handed to the network, `completed_packets` is the number reported as delivered, and `inflight_packets` is `issued_packets - completed_packets`.

The current binary uses the generated `SimTopConfig` class. With no modules registered, `SimSys` exits without advancing cycles. New employees should implement and register the mesh modules themselves.

## SimQueue

`SimQueue<T>` is the basic latency queue for module-to-module communication. It has one write queue and one read queue. Data written in the current cycle is first placed in the write queue, then moves to the read queue after the configured latency has elapsed in `Work()`.

The default latency is one cycle:

```cpp
NocSim::SimQueue<PacketPtr> q;
q.Write(packet);   // cycle t: write side only
q.Work();          // cycle t + 1: packet becomes readable
```

Latency and capacity can be configured:

```cpp
NocSim::SimQueue<PacketPtr> link_q(3);  // 3-cycle write-to-read latency
link_q.InitMaxSize(2);                  // two-entry total capacity
link_q.SetLatency(5);                   // update default latency
link_q.WriteWithLatency(7, packet);     // per-write latency override
```

Backpressure should be checked before writing. For normal finite buffers, use `Full()` because it considers both the read queue and the write queue:

```cpp
if (!out_q.Full()) {
    out_q.Write(packet);
} else {
    // Stall and keep the packet in the input queue.
}
```

If a specific model wants to allow at most one pending write-side entry per cycle, check the write side explicitly:

```cpp
if (out_q.SizeW() < 1 && !out_q.Full()) {
    out_q.Write(packet);
}
```

The read side is only valid when it is not empty:

```cpp
if (!in_q.Empty()) {
    auto packet = in_q.Read();
}
```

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
.\build\bin\Release\noc_sim.exe
```

MinGW Makefiles:

```powershell
# Create and enter the build directory.
mkdir build
cd build

# Configure with CMake.
cmake -G "MinGW Makefiles" ..

# Compile with MinGW make.
mingw32-make.exe -j

# Run.
.\bin\noc_sim.exe
```

The TOML file is not passed at runtime. CMake runs `tools/gen_configs.py` during the build and generates same-named `.h` and `.cpp` files from the TOML file; `noc_sim.exe` uses the compiled `SimTopConfig` class.

## Current Scope

Provided:

- Minimal `SimObj`, `SimSys`, `SimQueue`, `Reporter` framework under `src/include/sim` and `src/sim`.
- Minimal `tools/gen_configs.py` flow that generates same-named `.h/.cpp` files from TOML.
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

See [configs/simtop_config.toml](configs/simtop_config.toml). During CMake build, it generates `configs/simtop_config.h` and `configs/simtop_config.cpp`, which are compiled into the binary.
