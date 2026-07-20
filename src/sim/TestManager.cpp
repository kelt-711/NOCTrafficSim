#include "sim/TestManager.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <random>
#include <stdexcept>
#include <utility>

#include "sim/Log.h"
#include "sim/Reporter.h"
#include "sim/SimSys.h"

namespace NocSim {

namespace {

constexpr uint64_t kDeadlockNoProgressCycles = 5000;

uint32_t NodeCount(const SimTopConfig& config)
{
    return config.mesh_size * config.mesh_size;
}

bool IsRandomUniformTraffic(const std::string& traffic_pattern)
{
    return traffic_pattern == "random_uniform_low" ||
           traffic_pattern == "random_uniform_high" ||
           traffic_pattern == "random_uniform";
}

bool IsSupportedTrafficPattern(const std::string& traffic_pattern)
{
    return traffic_pattern == "one_to_all_each_node" ||
           traffic_pattern == "all_to_all_one_shot" ||
           traffic_pattern == "repeated_all_to_all" ||
           traffic_pattern == "repeated_hotspot" ||
           IsRandomUniformTraffic(traffic_pattern);
}

void ValidateCoord(const SimTopConfig& config, const CoordConfig& coord, const std::string& name)
{
    if (coord.x >= config.mesh_size || coord.y >= config.mesh_size) {
        throw std::invalid_argument(name + " is outside mesh");
    }
}

uint32_t CoordToNodeId(const SimTopConfig& config, const CoordConfig& coord)
{
    ValidateCoord(config, coord, "coordinate");
    return coord.y * config.mesh_size + coord.x;
}

void ValidateConfig(const SimTopConfig& config)
{
    if (config.mesh_size == 0) {
        throw std::invalid_argument("mesh_size must be greater than 0");
    }
    if (config.mesh_size > std::numeric_limits<uint16_t>::max()) {
        throw std::invalid_argument("mesh_size is too large");
    }
    if (config.x_link_latency == 0) {
        throw std::invalid_argument("x_link_latency must be greater than 0");
    }
    if (config.y_link_latency == 0) {
        throw std::invalid_argument("y_link_latency must be greater than 0");
    }
    if (config.buffer_depth == 0) {
        throw std::invalid_argument("buffer_depth must be greater than 0");
    }
    if (config.max_cycles == 0) {
        throw std::invalid_argument("max_cycles must be greater than 0");
    }
    if (config.routing_algorithm != "xy") {
        throw std::invalid_argument("unsupported routing_algorithm: " + config.routing_algorithm);
    }
    if (!IsSupportedTrafficPattern(config.traffic_pattern)) {
        throw std::invalid_argument("unsupported traffic pattern for TestManager: " + config.traffic_pattern);
    }

    ValidateCoord(config, config.traffic_source, "traffic_source");
    ValidateCoord(config, config.traffic_destination, "traffic_destination");

    if (config.packet_count == 0) {
        throw std::invalid_argument("packet_count must be greater than 0");
    }
    if (config.traffic_duration == 0) {
        throw std::invalid_argument("traffic_duration must be greater than 0");
    }
    if (!std::isfinite(config.injection_rate) ||
        config.injection_rate < 0.0 ||
        config.injection_rate > 1.0) {
        throw std::invalid_argument("injection_rate must be in [0.0, 1.0]");
    }

    const uint32_t nodes = NodeCount(config);
    if ((IsRandomUniformTraffic(config.traffic_pattern) ||
         config.traffic_pattern == "repeated_hotspot") &&
        nodes < 2) {
        throw std::invalid_argument(config.traffic_pattern + " requires at least two nodes");
    }
}

} // namespace

GeneratedTest OneToAllEachNodeGenerator::Generate(const SimTopConfig& config)
{
    if (config.mesh_size == 0) {
        throw std::invalid_argument("mesh_size must be greater than 0");
    }
    // Test
    GeneratedTest test;
    test.name = "one_to_all_each_node";

    const uint32_t nodes = NodeCount(config);
    uint64_t next_id = 0;
    test.packets.reserve(static_cast<size_t>(nodes) * (nodes > 0 ? nodes - 1 : 0));

    for (uint32_t src = 0; src < nodes; ++src) {
        const uint64_t source_round_start = config.injection_cycle + static_cast<uint64_t>(src) * (nodes - 1);
        uint64_t source_packet_index = 0;
        for (uint32_t dst = 0; dst < nodes; ++dst) {
            if (src == dst) {
                continue;
            }

            auto packet = std::make_shared<Packet>();
            packet->id = next_id++;
            packet->src = src;
            packet->dst = dst;
            packet->create_cycle = config.injection_cycle;
            packet->ready_cycle = source_round_start + source_packet_index;
            packet->test_name = test.name;
            packet->path.push_back(src);
            LOG_DEBUG << "generate packet id=" << packet->id << " test=" << packet->test_name
                      << " round_src=" << src << " src=" << packet->src << " dst=" << packet->dst
                      << " ready_cycle=" << packet->ready_cycle;
            test.packets.push_back(std::move(packet));
            ++source_packet_index;
        }
    }

    return test;
}

GeneratedTest AllToAllOneShotGenerator::Generate(const SimTopConfig& config)
{
    if (config.mesh_size == 0) {
        throw std::invalid_argument("mesh_size must be greater than 0");
    }

    GeneratedTest test;
    test.name = "all_to_all_one_shot";

    const uint32_t nodes = NodeCount(config);
    uint64_t next_id = 0;
    test.packets.reserve(static_cast<size_t>(nodes) * (nodes > 0 ? nodes - 1 : 0));

    for (uint32_t src = 0; src < nodes; ++src) {
        uint64_t source_packet_index = 0;
        for (uint32_t dst = 0; dst < nodes; ++dst) {
            if (src == dst) {
                continue;
            }

            auto packet = std::make_shared<Packet>();
            packet->id = next_id++;
            packet->src = src;
            packet->dst = dst;
            packet->create_cycle = config.injection_cycle;
            packet->ready_cycle = config.injection_cycle + source_packet_index;
            packet->test_name = test.name;
            packet->path.push_back(src);
            LOG_DEBUG << "generate packet id=" << packet->id << " test=" << packet->test_name
                      << " src=" << packet->src << " dst=" << packet->dst
                      << " ready_cycle=" << packet->ready_cycle;
            test.packets.push_back(std::move(packet));
            ++source_packet_index;
        }
    }

    return test;
}

GeneratedTest RepeatedAllToAllGenerator::Generate(const SimTopConfig& config)
{
    if (config.mesh_size == 0) {
        throw std::invalid_argument("mesh_size must be greater than 0");
    }
    if (config.packet_count == 0) {
        throw std::invalid_argument("packet_count must be greater than 0 for repeated_all_to_all");
    }

    GeneratedTest test;
    test.name = "repeated_all_to_all";

    const uint32_t nodes = NodeCount(config);
    const uint64_t packets_per_round = static_cast<uint64_t>(nodes) * (nodes > 0 ? nodes - 1 : 0);
    uint64_t next_id = 0;
    test.packets.reserve(static_cast<size_t>(packets_per_round * config.packet_count));

    for (uint64_t repeat = 0; repeat < config.packet_count; ++repeat) {
        const uint64_t round_start =
            config.injection_cycle + repeat * static_cast<uint64_t>(nodes > 0 ? nodes - 1 : 0);
        for (uint32_t src = 0; src < nodes; ++src) {
            uint64_t source_packet_index = 0;
            for (uint32_t dst = 0; dst < nodes; ++dst) {
                if (src == dst) {
                    continue;
                }

                auto packet = std::make_shared<Packet>();
                packet->id = next_id++;
                packet->src = src;
                packet->dst = dst;
                packet->create_cycle = round_start;
                packet->ready_cycle = round_start + source_packet_index;
                packet->test_name = test.name;
                packet->path.push_back(src);
                LOG_DEBUG << "generate packet id=" << packet->id << " test=" << packet->test_name
                          << " repeat=" << repeat << " src=" << packet->src
                          << " dst=" << packet->dst << " ready_cycle=" << packet->ready_cycle;
                test.packets.push_back(std::move(packet));
                ++source_packet_index;
            }
        }
    }

    return test;
}

GeneratedTest RandomUniformGenerator::Generate(const SimTopConfig& config)
{
    if (config.mesh_size == 0) {
        throw std::invalid_argument("mesh_size must be greater than 0");
    }
    if (config.traffic_duration == 0) {
        throw std::invalid_argument("traffic_duration must be greater than 0 for random uniform traffic");
    }
    if (config.injection_rate < 0.0 || config.injection_rate > 1.0) {
        throw std::invalid_argument("injection_rate must be in [0.0, 1.0] for random uniform traffic");
    }

    const uint32_t nodes = NodeCount(config);
    if (nodes < 2) {
        throw std::invalid_argument("random uniform traffic requires at least two nodes");
    }

    GeneratedTest test;
    test.name = config.traffic_pattern;

    std::mt19937_64 rng(config.random_seed);
    std::bernoulli_distribution inject(config.injection_rate);
    std::uniform_int_distribution<uint32_t> dst_index_dist(0, nodes - 2);

    uint64_t next_id = 0;
    for (uint64_t offset = 0; offset < config.traffic_duration; ++offset) {
        const uint64_t cycle = config.injection_cycle + offset;
        for (uint32_t src = 0; src < nodes; ++src) {
            if (!inject(rng)) {
                continue;
            }

            uint32_t dst = dst_index_dist(rng);
            if (dst >= src) {
                ++dst;
            }

            auto packet = std::make_shared<Packet>();
            packet->id = next_id++;
            packet->src = src;
            packet->dst = dst;
            packet->create_cycle = cycle;
            packet->ready_cycle = cycle;
            packet->test_name = test.name;
            packet->path.push_back(src);
            LOG_DEBUG << "generate packet id=" << packet->id << " test=" << packet->test_name
                      << " src=" << packet->src << " dst=" << packet->dst
                      << " ready_cycle=" << packet->ready_cycle;
            test.packets.push_back(std::move(packet));
        }
    }

    return test;
}

GeneratedTest RepeatedHotspotGenerator::Generate(const SimTopConfig& config)
{
    if (config.mesh_size == 0) {
        throw std::invalid_argument("mesh_size must be greater than 0");
    }
    if (config.packet_count == 0) {
        throw std::invalid_argument("packet_count must be greater than 0 for repeated_hotspot");
    }

    const uint32_t nodes = NodeCount(config);
    if (nodes < 2) {
        throw std::invalid_argument("repeated_hotspot requires at least two nodes");
    }

    GeneratedTest test;
    test.name = "repeated_hotspot";

    const uint32_t hotspot = CoordToNodeId(config, config.traffic_destination);
    uint64_t next_id = 0;
    test.packets.reserve(static_cast<size_t>((nodes - 1) * config.packet_count));

    for (uint64_t repeat = 0; repeat < config.packet_count; ++repeat) {
        const uint64_t cycle = config.injection_cycle + repeat;
        for (uint32_t src = 0; src < nodes; ++src) {
            if (src == hotspot) {
                continue;
            }

            auto packet = std::make_shared<Packet>();
            packet->id = next_id++;
            packet->src = src;
            packet->dst = hotspot;
            packet->create_cycle = cycle;
            packet->ready_cycle = cycle;
            packet->test_name = test.name;
            packet->path.push_back(src);
            LOG_DEBUG << "generate packet id=" << packet->id << " test=" << packet->test_name
                      << " repeat=" << repeat << " src=" << packet->src
                      << " dst=" << packet->dst << " ready_cycle=" << packet->ready_cycle;
            test.packets.push_back(std::move(packet));
        }
    }

    return test;
}

TestManager::TestManager(SimSys* sim, std::shared_ptr<const SimTopConfig> config)
    : sim_(sim), config_(std::move(config))
{
    Generate();
    Reset();
}

void TestManager::Generate()
{
    ValidateConfig(*config_);
    auto generator = MakeGenerator();
    generated_test_ = generator->Generate(*config_);
    generated_packets_ = static_cast<uint64_t>(generated_test_.packets.size());

    LOG_ERROR << "test manager generated " << generated_packets_ << " packets for test "
              << generated_test_.name;
}

std::unique_ptr<TestGenerator> TestManager::MakeGenerator() const
{
    if (config_->traffic_pattern == "one_to_all_each_node") {
        return std::make_unique<OneToAllEachNodeGenerator>();
    }
    if (config_->traffic_pattern == "all_to_all_one_shot") {
        return std::make_unique<AllToAllOneShotGenerator>();
    }
    if (config_->traffic_pattern == "repeated_all_to_all") {
        return std::make_unique<RepeatedAllToAllGenerator>();
    }
    if (IsRandomUniformTraffic(config_->traffic_pattern)) {
        return std::make_unique<RandomUniformGenerator>();
    }
    if (config_->traffic_pattern == "repeated_hotspot") {
        return std::make_unique<RepeatedHotspotGenerator>();
    }

    throw std::invalid_argument("unsupported traffic pattern for TestManager: " + config_->traffic_pattern);
}

void TestManager::Reset()
{
    issued_by_id_.clear();
    issued_packets_ = 0;
    completed_packets_ = 0;
    last_progress_cycle_ = sim_ == nullptr ? 0 : sim_->GetCycle();
    active_one_to_all_source_ = 0;
    completed_by_node_.assign(NodeCount(*config_), 0);
    BuildPendingQueues();
}

void TestManager::BuildPendingQueues()
{
    pending_by_node_.clear();
    pending_by_node_.resize(NodeCount(*config_));

    for (const auto& original : generated_test_.packets) {
        auto packet = std::make_shared<Packet>(*original);
        packet->status = PacketStatus::Created;
        if (packet->src >= pending_by_node_.size()) {
            throw std::invalid_argument("generated packet source is outside mesh");
        }
        pending_by_node_[packet->src].push_back(std::move(packet));
    }
}

std::shared_ptr<Packet> TestManager::GetCurrentNodePacket(uint32_t node_id)
{
    if (node_id >= pending_by_node_.size()) {
        throw std::invalid_argument("node_id is outside mesh");
    }

    if (generated_test_.name == "one_to_all_each_node" && node_id != active_one_to_all_source_) {
        return nullptr;
    }

    auto& queue = pending_by_node_[node_id];
    if (queue.empty()) {
        return nullptr;
    }

    const uint64_t cycle = sim_ == nullptr ? 0 : sim_->GetCycle();
    auto packet = queue.front();
    if (packet->ready_cycle > cycle) {
        return nullptr;
    }

    queue.pop_front();
    packet->status = PacketStatus::Issued;
    packet->issue_cycle = cycle;
    issued_by_id_[packet->id] = packet;
    ++issued_packets_;
    last_progress_cycle_ = cycle;

    LOG_INFO << "issue packet id=" << packet->id << " test=" << packet->test_name
             << " src=" << packet->src << " dst=" << packet->dst << " cycle=" << cycle;

    return packet;
}

void TestManager::ReportCurrentNodePacketCompleted(const std::shared_ptr<Packet>& packet, uint32_t node_id)
{
    if (packet == nullptr) {
        throw std::invalid_argument("completed packet must not be null");
    }
    if (node_id >= completed_by_node_.size()) {
        throw std::invalid_argument("node_id is outside mesh");
    }

    const auto issued = issued_by_id_.find(packet->id);
    if (issued == issued_by_id_.end()) {
        throw std::invalid_argument("completed packet was not issued by TestManager");
    }

    const uint64_t cycle = sim_ == nullptr ? 0 : sim_->GetCycle();
    packet->status = PacketStatus::Completed;
    packet->complete_cycle = cycle;
    if (packet->path.empty() || packet->path.back() != node_id) {
        packet->path.push_back(node_id);
    }

    ++completed_packets_;
    ++completed_by_node_[node_id];
    issued_by_id_.erase(issued);
    last_progress_cycle_ = cycle;

    LOG_INFO << "complete packet id=" << packet->id << " at node=" << node_id
             << " cycle=" << cycle;

    AdvanceOneToAllSource();
}

void TestManager::AdvanceOneToAllSource()
{
    if (generated_test_.name != "one_to_all_each_node") {
        return;
    }

    while (active_one_to_all_source_ < pending_by_node_.size() &&
           pending_by_node_[active_one_to_all_source_].empty()) {
        const bool source_has_inflight =
            std::any_of(issued_by_id_.begin(), issued_by_id_.end(),
                        [this](const auto& entry) {
                            return entry.second->src == active_one_to_all_source_;
                        });
        if (source_has_inflight) {
            return;
        }
        ++active_one_to_all_source_;
    }
}

bool TestManager::IsComplete() const
{
    return issued_packets_ == generated_packets_ &&
           completed_packets_ == generated_packets_ &&
           issued_by_id_.empty();
}

bool TestManager::IsDeadlocked(uint64_t cycle) const
{
    return !IsComplete() &&
           generated_packets_ > 0 &&
           cycle > last_progress_cycle_ &&
           cycle - last_progress_cycle_ > kDeadlockNoProgressCycles;
}

void TestManager::ReportWatchdog(uint64_t cycle) const
{
    LOG_INFO << "watchdog cycle=" << cycle
             << " generated=" << generated_packets_
             << " issued=" << issued_packets_
             << " completed=" << completed_packets_
             << " inflight=" << InflightPacketCount()
             << " cycles_since_progress=" << (cycle >= last_progress_cycle_ ? cycle - last_progress_cycle_ : 0);
}

void TestManager::ReportStat() const
{
    Reporter::ReportTitle("TestManager");
    Reporter::ReportVal("test_name", generated_test_.name);
    Reporter::ReportVal("generated_packets", generated_packets_);
    Reporter::ReportVal("issued_packets", issued_packets_);
    Reporter::ReportVal("completed_packets", completed_packets_);
    Reporter::ReportVal("inflight_packets", static_cast<uint64_t>(issued_by_id_.size()));
    Reporter::ReportVal("last_progress_cycle", last_progress_cycle_);
    Reporter::ReportVal("active_one_to_all_source", static_cast<uint64_t>(active_one_to_all_source_));
}

} // namespace NocSim
