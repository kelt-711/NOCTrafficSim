#pragma once

#include <cstdint>
#include <string>

namespace MeshSim {

struct CoordConfig {
    uint32_t x = 0;
    uint32_t y = 0;
};

struct SimConfig {
    uint32_t mesh_size = 1;
    uint32_t x_link_latency = 1;
    uint32_t y_link_latency = 1;
    uint32_t buffer_depth = 1;
    uint64_t max_cycles = 1;

    std::string routing_algorithm = "xy";

    std::string traffic_pattern = "one_to_one";
    CoordConfig traffic_source;
    CoordConfig traffic_destination;
    uint64_t packet_count = 0;
    uint64_t injection_cycle = 0;
    uint64_t random_seed = 1;

    std::string report_file;
};

} // namespace MeshSim
