#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace MeshSim {

enum class PacketStatus {
    Created,
    Issued,
    Completed,
    Failed,
    Timeout,
};

inline const char* PacketStatusName(PacketStatus status)
{
    switch (status) {
    case PacketStatus::Created:
        return "created";
    case PacketStatus::Issued:
        return "issued";
    case PacketStatus::Completed:
        return "completed";
    case PacketStatus::Failed:
        return "failed";
    case PacketStatus::Timeout:
        return "timeout";
    }
    return "unknown";
}

struct Packet {
    uint64_t id = 0;
    uint32_t src = 0;
    uint32_t dst = 0;
    uint64_t create_cycle = 0;
    uint64_t ready_cycle = 0;
    uint64_t issue_cycle = 0;
    uint64_t complete_cycle = 0;
    uint32_t hop_count = 0;
    PacketStatus status = PacketStatus::Created;
    std::string test_name;
    std::vector<uint32_t> path;
};

} // namespace MeshSim
