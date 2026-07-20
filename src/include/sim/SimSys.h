#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "simtop_config.h"
#include "sim/Reporter.h"
#include "sim/SimObj.h"

namespace MeshSim {

class TestManager;

class SimSys {
public:
    uint64_t cycles = 0;

    void AddModule(std::shared_ptr<SimObj> module);
    void Configure(std::shared_ptr<SimTopConfig> config);
    void Reset();
    void Step();
    void Run();
    void Run(uint64_t max_cycles);
    void ReportStat();

    const SimTopConfig& GetConfig() const { return *config_; }
    uint64_t GetCycle() const { return cycles; }
    uint64_t GetStepCount() const { return step_count_; }
    bool IsDone() const { return config_ != nullptr && cycles >= config_->max_cycles; }
    Reporter* GetRpt() { return &reporter_; }
    std::shared_ptr<TestManager> GetTestManager() { return test_manager_; }

private:
    std::vector<std::shared_ptr<SimObj>> modules_;
    Reporter reporter_;
    std::shared_ptr<SimTopConfig> config_;
    std::shared_ptr<TestManager> test_manager_;
    uint64_t step_count_ = 0;
    uint64_t reset_count_ = 0;
};

} // namespace MeshSim
