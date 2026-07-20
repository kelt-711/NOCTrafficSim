#pragma once

#include <string>
#include <unordered_map>
#include <vector>

namespace MeshSim {

struct ConfigInput {
    std::unordered_map<std::string, int> cfgMap;

    bool Init(const std::vector<std::string>& cfgs)
    {
        bool no_repeat = true;
        for (const auto& cfg : cfgs) {
            if (cfgMap.find(cfg) != cfgMap.end()) {
                no_repeat = false;
            }
            cfgMap[cfg] = 0;
        }
        return no_repeat;
    }

    bool UnuseCheck() const
    {
        for (const auto& entry : cfgMap) {
            if (entry.second == 0) {
                return true;
            }
        }
        return false;
    }
};

} // namespace MeshSim
