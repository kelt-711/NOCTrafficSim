#pragma once

#include <cstdint>
#include <deque>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "simtop_config.h"
#include "sim/Packet.h"

namespace NocSim {

class SimSys;

struct GeneratedTest {
    std::string name;
    std::vector<std::shared_ptr<Packet>> packets;
};

class TestGenerator {
public:
    virtual ~TestGenerator() = default;
    virtual GeneratedTest Generate(const SimTopConfig& config) = 0;
};

class OneToAllEachNodeGenerator : public TestGenerator {
public:
    GeneratedTest Generate(const SimTopConfig& config) override;
};

class AllToAllOneShotGenerator : public TestGenerator {
public:
    GeneratedTest Generate(const SimTopConfig& config) override;
};

class RepeatedAllToAllGenerator : public TestGenerator {
public:
    GeneratedTest Generate(const SimTopConfig& config) override;
};

class RandomUniformGenerator : public TestGenerator {
public:
    GeneratedTest Generate(const SimTopConfig& config) override;
};

class RepeatedHotspotGenerator : public TestGenerator {
public:
    GeneratedTest Generate(const SimTopConfig& config) override;
};

class TestManager {
public:
    TestManager(SimSys* sim, std::shared_ptr<const SimTopConfig> config);

    void Reset();
    void ReportStat() const;

    std::shared_ptr<Packet> GetCurrentNodePacket(uint32_t node_id);
    void ReportCurrentNodePacketCompleted(const std::shared_ptr<Packet>& packet, uint32_t node_id);

    uint64_t GeneratedPacketCount() const { return generated_packets_; }
    uint64_t IssuedPacketCount() const { return issued_packets_; }
    uint64_t CompletedPacketCount() const { return completed_packets_; }
    uint64_t InflightPacketCount() const { return static_cast<uint64_t>(issued_by_id_.size()); }
    uint64_t LastProgressCycle() const { return last_progress_cycle_; }
    bool IsComplete() const;
    bool IsDeadlocked(uint64_t cycle) const;
    void ReportWatchdog(uint64_t cycle) const;

private:
    void Generate();
    void BuildPendingQueues();
    void AdvanceOneToAllSource();
    std::unique_ptr<TestGenerator> MakeGenerator() const;

    SimSys* sim_ = nullptr;
    std::shared_ptr<const SimTopConfig> config_;
    GeneratedTest generated_test_;
    std::vector<std::deque<std::shared_ptr<Packet>>> pending_by_node_;
    std::unordered_map<uint64_t, std::shared_ptr<Packet>> issued_by_id_;
    std::vector<uint64_t> completed_by_node_;
    uint64_t generated_packets_ = 0;
    uint64_t issued_packets_ = 0;
    uint64_t completed_packets_ = 0;
    uint64_t last_progress_cycle_ = 0;
    uint32_t active_one_to_all_source_ = 0;
};

} // namespace NocSim
