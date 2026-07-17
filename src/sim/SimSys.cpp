#include "sim/SimSys.h"

#include <filesystem>
#include <utility>

#include "sim/Log.h"

namespace MeshSim {

void SimSys::AddModule(std::shared_ptr<SimObj> module)
{
    modules_.push_back(std::move(module));
}

void SimSys::Configure(const SimConfig& config)
{
    config_ = config;
}

void SimSys::Reset()
{
    cycles = 0;
    step_count_ = 0;
    LoggerManager::SetCycles(cycles);
    ++reset_count_;
    for (auto& module : modules_) {
        module->Reset();
    }
}

void SimSys::Step()
{
    LoggerManager::SetCycles(cycles);
    for (auto& module : modules_) {
        module->Work();
    }
    for (auto& module : modules_) {
        module->Xfer();
    }
    ++cycles;
    ++step_count_;
    LoggerManager::SetCycles(cycles);
}

void SimSys::Run()
{
    Run(config_.max_cycles);
}

void SimSys::Run(uint64_t max_cycles)
{
    if (modules_.empty()) {
        return;
    }

    while (cycles < max_cycles) {
        Step();
    }
}

void SimSys::ReportStat()
{
    std::streambuf* old = nullptr;
    if (!config_.report_file.empty()) {
        const std::filesystem::path report_path(config_.report_file);
        if (report_path.has_parent_path()) {
            std::filesystem::create_directories(report_path.parent_path());
        }
        old = reporter_.ReportSetOutStreamFile(config_.report_file);
    }

    Reporter::ReportTitle("SimSys");
    Reporter::ReportVal("cycles", cycles);
    Reporter::ReportVal("steps", step_count_);
    Reporter::ReportVal("resets", reset_count_);
    Reporter::ReportVal("modules", static_cast<uint64_t>(modules_.size()));
    Reporter::ReportVal("configured_max_cycles", config_.max_cycles);
    Reporter::ReportVal("mesh_size", static_cast<uint64_t>(config_.mesh_size));
    Reporter::ReportVal("x_link_latency", static_cast<uint64_t>(config_.x_link_latency));
    Reporter::ReportVal("y_link_latency", static_cast<uint64_t>(config_.y_link_latency));
    Reporter::ReportVal("buffer_depth", static_cast<uint64_t>(config_.buffer_depth));

    for (auto& module : modules_) {
        module->ReportStat();
    }

    reporter_.ReportResetOutStreamCout(old);
}

} // namespace MeshSim
