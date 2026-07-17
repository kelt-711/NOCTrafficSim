#!/usr/bin/env python3

import pathlib
try:
    import tomllib
except ModuleNotFoundError:
    import toml

    def load_toml(path):
        return toml.load(path)
else:
    def load_toml(path):
        with open(path, "rb") as f:
            return tomllib.load(f)

def coord_expr(value):
    if not isinstance(value, list) or len(value) != 2:
        raise ValueError("coordinate must be a two-element array")
    return f"CoordConfig{{{int(value[0])}U, {int(value[1])}U}}"


def cpp_string(value):
    return '"' + str(value).replace("\\", "\\\\").replace('"', '\\"') + '"'


def write_config(path):
    data = load_toml(path)
    class_name = "MeshConfig"
    config_name = path.stem
    header_name = f"{config_name}.h"

    network = data.get("Network", {})
    routing = data.get("Routing", {})
    traffic = data.get("Traffic", {})
    output = data.get("Output", {})

    h_data = f"""// generated from {path.name}
#pragma once

#include "sim/Config.h"

namespace MeshSim {{

struct {class_name} : public SimConfig {{
    {class_name}();
}};

}} // namespace MeshSim
"""

    cpp_data = f"""// generated from {path.name}
#include "{header_name}"

namespace MeshSim {{

{class_name}::{class_name}()
{{
    mesh_size = {int(network.get("size", 1))}U;
    x_link_latency = {int(network.get("x_link_latency", 1))}U;
    y_link_latency = {int(network.get("y_link_latency", 1))}U;
    buffer_depth = {int(network.get("buffer_depth", 1))}U;
    max_cycles = {int(network.get("max_cycles", 1))}ULL;

    routing_algorithm = {cpp_string(routing.get("algorithm", "xy"))};

    traffic_pattern = {cpp_string(traffic.get("pattern", "one_to_one"))};
    traffic_source = {coord_expr(traffic.get("source", [0, 0]))};
    traffic_destination = {coord_expr(traffic.get("destination", [0, 0]))};
    packet_count = {int(traffic.get("packet_count", 0))}ULL;
    injection_cycle = {int(traffic.get("injection_cycle", 0))}ULL;
    random_seed = {int(traffic.get("random_seed", 1))}ULL;

    report_file = {cpp_string(output.get("report_file", ""))};
}}

}} // namespace MeshSim
"""

    h_path = path.with_suffix(".h")
    cpp_path = path.with_suffix(".cpp")

    if not h_path.exists() or h_path.read_text() != h_data:
        h_path.write_text(h_data)
    if not cpp_path.exists() or cpp_path.read_text() != cpp_data:
        cpp_path.write_text(cpp_data)


def main():
    root = pathlib.Path(__file__).resolve().parents[1]
    toml_paths = sorted((root / "configs").glob("*.toml"))
    if len(toml_paths) != 1:
        raise RuntimeError("mesh_config generation expects exactly one TOML config")
    write_config(toml_paths[0])


if __name__ == "__main__":
    main()
