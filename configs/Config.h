#pragma once

#include <cstdint>
#include <cstddef>
#include <cmath>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

#include "ConfigInput.h"

namespace NocSim {

struct CoordConfig {
    uint32_t x = 0;
    uint32_t y = 0;
};

class Config {
protected:
    std::string prefix;
    std::map<std::string, std::function<void(const std::string&)>> dispatcher;

public:
    std::map<std::string, std::function<std::string()>> recorder;

    Config() = default;
    virtual ~Config() = default;

    virtual void overrideDefaultConfig(const std::shared_ptr<ConfigInput>& cfgs) final
    {
        for (auto& cfg : cfgs->cfgMap) {
            const std::string& entry = cfg.first;
            const auto pos = entry.find('=');

            if (pos == std::string::npos || pos == 0 || pos + 1 >= entry.size()) {
                throw std::invalid_argument("invalid config override: " + entry);
            }

            const std::string cfg_name = entry.substr(0, pos);
            const std::string cfg_value = entry.substr(pos + 1);

            if (parseConfig(cfg_name, cfg_value)) {
                ++cfg.second;
            }
        }
    }

    bool parseConfig(const std::string& cfg_name, const std::string& cfg_value)
    {
        if (cfg_name.substr(0, prefix.size()) != prefix) {
            return false;
        }
        if (cfg_name.size() <= prefix.size() || cfg_name[prefix.size()] != '.') {
            throw std::invalid_argument("invalid config name: " + cfg_name);
        }

        const auto it = dispatcher.find(cfg_name.substr(prefix.size() + 1));
        if (it == dispatcher.end()) {
            throw std::invalid_argument("invalid config name: " + cfg_name);
        }
        it->second(cfg_value);
        return true;
    }

    virtual std::string ParseString(const std::string& value) final { return value; }

    virtual uint64_t ParseInteger(const std::string& value) final
    {
        if (value.empty() || value.front() == '-') {
            throw std::invalid_argument("invalid integer config value: " + value);
        }
        size_t parsed = 0;
        const uint64_t result = std::stoull(value, &parsed, 0);
        if (parsed != value.size()) {
            throw std::invalid_argument("invalid integer config value: " + value);
        }
        return result;
    }

    virtual double ParseDouble(const std::string& value) final
    {
        size_t parsed = 0;
        const double result = std::stod(value, &parsed);
        if (parsed != value.size() || !std::isfinite(result)) {
            throw std::invalid_argument("invalid double config value: " + value);
        }
        return result;
    }

    virtual bool ParseBoolean(const std::string& value) final
    {
        if (value == "false") {
            return false;
        }
        if (value == "true") {
            return true;
        }
        throw std::invalid_argument("invalid boolean config value: " + value);
    }

    virtual CoordConfig ParseCoord(const std::string& value) final
    {
        const auto pos = value.find(':');
        if (pos == std::string::npos || pos == 0 || pos + 1 >= value.size()) {
            throw std::invalid_argument("coordinate override must use x:y");
        }
        return CoordConfig{static_cast<uint32_t>(ParseInteger(value.substr(0, pos))),
                           static_cast<uint32_t>(ParseInteger(value.substr(pos + 1)))};
    }

    virtual std::string ParameterToStr(uint64_t parameter) final
    {
        return std::to_string(parameter);
    }

    virtual std::string ParameterToStr(double parameter) final
    {
        return std::to_string(parameter);
    }

    virtual std::string ParameterToStr(bool parameter) final
    {
        return std::to_string(parameter);
    }

    virtual std::string ParameterToStr(const std::string& parameter) final
    {
        return parameter;
    }

    virtual std::string ParameterToStr(const CoordConfig& parameter) final
    {
        std::stringstream oss;
        oss << parameter.x << ":" << parameter.y;
        return oss.str();
    }

    virtual std::string DumpParameters() final
    {
        std::stringstream oss;
        oss << "[" << prefix << "]" << std::endl;
        for (auto& it : recorder) {
            oss << it.first << " ===== ";
            oss << it.second() << std::endl;
        }
        oss << std::endl;
        return oss.str();
    }
};

} // namespace NocSim
