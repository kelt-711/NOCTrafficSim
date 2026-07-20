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


def cpp_string(value):
    return '"' + str(value).replace("\\", "\\\\").replace('"', '\\"') + '"'


def class_name_from_toml(data):
    if len(data.keys()) != 1:
        raise ValueError("config TOML must contain exactly one section")
    section = next(iter(data.keys()))
    return section, f"{section}Config"


def gen_field_line(name, value):
    if isinstance(value, str):
        return f"    std::string {name} = {cpp_string(value)};\n"
    if isinstance(value, bool):
        return f"    bool {name} = {'true' if value else 'false'};\n"
    if isinstance(value, int):
        return f"    uint64_t {name} = {int(value)};\n"
    if isinstance(value, float):
        return f"    double {name} = {value};\n"
    if isinstance(value, list):
        if len(value) != 2 or not all(isinstance(item, int) for item in value):
            raise ValueError(f"{name} must be a two-integer coordinate array")
        return f"    CoordConfig {name} = CoordConfig{{{int(value[0])}U, {int(value[1])}U}};\n"
    raise ValueError(f"unsupported config value for {name}: {value!r}")


def parse_suffix(value):
    if isinstance(value, str):
        return "String"
    if isinstance(value, bool):
        return "Boolean"
    if isinstance(value, int):
        return "Integer"
    if isinstance(value, float):
        return "Double"
    if isinstance(value, list):
        return "Coord"
    raise ValueError(f"unsupported config value: {value!r}")


def gen_dispatch_line(name, value):
    return f'        {{"{name}", [&](const std::string& v) {{ {name} = Parse{parse_suffix(value)}(v); }}}},\n'


def gen_record_line(name):
    return f'        {{"{name}", [&]() {{ return "{name} = " + ParameterToStr({name}); }}}},\n'


def write_config(path):
    data = load_toml(path)
    section, class_name = class_name_from_toml(data)
    cfgs = data[section]
    config_name = path.stem
    header_name = f"{config_name}.h"

    h_data = f"""// generated from {path.name}
#pragma once

#include <cstdint>
#include <string>

#include "Config.h"

namespace NocSim {{

struct {class_name} : public Config {{
    {class_name}();
"""
    for key, value in cfgs.items():
        h_data += gen_field_line(key, value)
    h_data += f"""}};\n\n}} // namespace NocSim\n"""

    cpp_data = f"""// generated from {path.name}
#include "{header_name}"

namespace NocSim {{

{class_name}::{class_name}()
{{
    Config::prefix = "{section.lower()}";
    Config::dispatcher = {{
"""
    for key, value in cfgs.items():
        cpp_data += gen_dispatch_line(key, value)
    cpp_data += """    };

    Config::recorder = {
"""
    for key in cfgs:
        cpp_data += gen_record_line(key)
    cpp_data += f"""    }};\n}}\n\n}} // namespace NocSim\n"""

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
