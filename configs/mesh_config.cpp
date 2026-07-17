// generated from xy_4x4_one_to_one.toml
#include "mesh_config.h"

namespace MeshSim {

MeshConfig::MeshConfig()
{
    mesh_size = 4U;
    x_link_latency = 1U;
    y_link_latency = 1U;
    buffer_depth = 8U;
    max_cycles = 100ULL;

    routing_algorithm = "xy";

    traffic_pattern = "one_to_one";
    traffic_source = CoordConfig{0U, 0U};
    traffic_destination = CoordConfig{3U, 3U};
    packet_count = 1ULL;
    injection_cycle = 0ULL;
    random_seed = 1ULL;

    report_file = "results/xy_4x4_one_to_one.report";
}

} // namespace MeshSim
