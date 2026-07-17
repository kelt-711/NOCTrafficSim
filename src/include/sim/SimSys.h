#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "sim/Config.h"
#include "sim/Reporter.h"
#include "sim/SimObj.h"

namespace MeshSim {

class SimSys {
public:
    uint64_t cycles = 0;

    void AddModule(std::shared_ptr<SimObj> module);
    void Configure(const SimConfig& config);
    void Reset();
    void Step();
    void Run();
    void Run(uint64_t max_cycles);
    void ReportStat();

    const SimConfig& GetConfig() const { return config_; }
    uint64_t GetCycle() const { return cycles; }
    uint64_t GetStepCount() const { return step_count_; }
    bool IsDone() const { return cycles >= config_.max_cycles; }
    Reporter* GetRpt() { return &reporter_; }

private:
    std::vector<std::shared_ptr<SimObj>> modules_;
    Reporter reporter_;
    SimConfig config_;
    uint64_t step_count_ = 0;
    uint64_t reset_count_ = 0;
};

} // namespace MeshSim
