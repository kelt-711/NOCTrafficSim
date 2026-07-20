#include "sim/SimSys.h"

#include <filesystem>
#include <utility>

#include "sim/Log.h"
#include "sim/TestManager.h"

namespace NocSim {

void SimSys::AddModule(std::shared_ptr<SimObj> module)
{
    modules_.push_back(std::move(module));
}

void SimSys::Configure(std::shared_ptr<SimTopConfig> config)
{
    config_ = std::move(config);
    test_manager_ = std::make_shared<TestManager>(this, config_);
}

void SimSys::Reset()
{
    cycles = 0;
    step_count_ = 0;
    LoggerManager::SetCycles(cycles);
    ++reset_count_;
    if (test_manager_ != nullptr) {
        test_manager_->Reset();
    }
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
    Run(config_->max_cycles);
}

void SimSys::Run(uint64_t max_cycles)
{
    if (modules_.empty()) {
        return;
    }

    while (cycles < max_cycles) {
        if (test_manager_ != nullptr && test_manager_->IsComplete()) {
            LOG_INFO << "test complete at cycle=" << cycles
                     << " issued=" << test_manager_->IssuedPacketCount()
                     << " completed=" << test_manager_->CompletedPacketCount();
            break;
        }

        Step();

        if (test_manager_ != nullptr && cycles % 10000 == 0) {
            test_manager_->ReportWatchdog(cycles);
        }

        if (test_manager_ != nullptr && test_manager_->IsComplete()) {
            LOG_INFO << "test complete at cycle=" << cycles
                     << " issued=" << test_manager_->IssuedPacketCount()
                     << " completed=" << test_manager_->CompletedPacketCount();
            break;
        }

        if (test_manager_ != nullptr && test_manager_->IsDeadlocked(cycles)) {
            LOG_ERROR << "test deadlock detected at cycle=" << cycles
                      << " issued=" << test_manager_->IssuedPacketCount()
                      << " completed=" << test_manager_->CompletedPacketCount()
                      << " last_progress_cycle=" << test_manager_->LastProgressCycle();
            break;
        }
    }
}

void SimSys::ReportStat()
{
    std::streambuf* old = nullptr;
    if (!config_->report_file.empty()) {
        const std::filesystem::path report_path(config_->report_file);
        if (report_path.has_parent_path()) {
            std::filesystem::create_directories(report_path.parent_path());
        }
        old = reporter_.ReportSetOutStreamFile(config_->report_file);
    }

    Reporter::ReportTitle("SimSys");
    Reporter::ReportVal("cycles", cycles);
    Reporter::ReportVal("steps", step_count_);
    Reporter::ReportVal("resets", reset_count_);
    Reporter::ReportVal("modules", static_cast<uint64_t>(modules_.size()));
    Reporter::ReportVal("configured_max_cycles", config_->max_cycles);
    Reporter::ReportVal("mesh_size", static_cast<uint64_t>(config_->mesh_size));
    Reporter::ReportVal("x_link_latency", static_cast<uint64_t>(config_->x_link_latency));
    Reporter::ReportVal("y_link_latency", static_cast<uint64_t>(config_->y_link_latency));
    Reporter::ReportVal("buffer_depth", static_cast<uint64_t>(config_->buffer_depth));

    if (test_manager_ != nullptr) {
        test_manager_->ReportStat();
    }

    for (auto& module : modules_) {
        module->ReportStat();
    }

    reporter_.ReportResetOutStreamCout(old);
}

} // namespace NocSim
