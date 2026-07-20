#pragma once

#include <cassert>
#include <cstdint>
#include <deque>
#include <limits>
#include <utility>

#include "sim/SimObj.h"

namespace NocSim {

template <class T>
class SimQueue : public SimObj {
public:
    SimQueue() = default;
    explicit SimQueue(uint64_t latency) : latency_(NormalizeLatency(latency)) {}
    SimQueue(uint64_t latency, uint64_t max_size)
        : max_size_(NormalizeSize(max_size)), latency_(NormalizeLatency(latency))
    {
    }

    void SetLatency(uint64_t latency)
    {
        latency_ = NormalizeLatency(latency);
    }

    void SetWriteDelay(uint64_t latency)
    {
        SetLatency(latency);
    }

    uint64_t GetLatency() const { return latency_; }

    void InitMaxSize(uint64_t size)
    {
        max_size_ = NormalizeSize(size);
    }

    void SetMaxSize(uint64_t size)
    {
        InitMaxSize(size);
    }

    void Work() override
    {
        if (stall_) {
            return;
        }

        for (auto& delay : delay_q_) {
            if (delay > 0) {
                --delay;
            }
        }

        while (!write_q_.empty() && read_q_.size() < max_size_ &&
               (delay_q_.empty() || delay_q_.front() == 0)) {
            read_q_.push_back(std::move(write_q_.front()));
            write_q_.pop_front();
            if (!delay_q_.empty()) {
                delay_q_.pop_front();
            }
        }
    }

    void Xfer() override {}

    void Reset() override
    {
        write_q_.clear();
        read_q_.clear();
        delay_q_.clear();
        stall_ = false;
    }

    void ReportStat() override {}

    template <typename... Args>
    void Write(Args&&... args)
    {
        WriteWithLatency(latency_, std::forward<Args>(args)...);
    }

    template <typename... Args>
    void WriteWithLatency(uint64_t latency, Args&&... args)
    {
        assert(!Full());
        write_q_.emplace_back(std::forward<Args>(args)...);
        delay_q_.push_back(NormalizeLatency(latency));
    }

    template <typename... Args>
    void WriteWithExtraDelay(uint64_t extra_delay, Args&&... args)
    {
        WriteWithLatency(SaturatingAdd(latency_, extra_delay), std::forward<Args>(args)...);
    }

    T Read()
    {
        assert(!read_q_.empty());
        T value = std::move(read_q_.front());
        read_q_.pop_front();
        return value;
    }

    const T& Front() const
    {
        assert(!read_q_.empty());
        return read_q_.front();
    }

    void Pop()
    {
        assert(!read_q_.empty());
        read_q_.pop_front();
    }

    bool Empty() const { return read_q_.empty(); }
    bool WRBothEmpty() const { return read_q_.empty() && write_q_.empty(); }
    bool Full() const { return Size() + SizeW() >= max_size_; }
    bool Full(uint64_t reserve) const { return Size() + SizeW() + reserve >= max_size_; }
    uint64_t Size() const { return static_cast<uint64_t>(read_q_.size()); }
    uint64_t SizeW() const { return static_cast<uint64_t>(write_q_.size()); }
    uint64_t MaxSize() const { return max_size_; }

    bool GetStall() const { return stall_; }
    void SetStall() { stall_ = true; }
    void UnsetStall() { stall_ = false; }

private:
    static uint64_t NormalizeLatency(uint64_t latency)
    {
        return latency == 0 ? 1 : latency;
    }

    static uint64_t NormalizeSize(uint64_t size)
    {
        return size == 0 ? 1 : size;
    }

    static uint64_t SaturatingAdd(uint64_t lhs, uint64_t rhs)
    {
        const uint64_t max = std::numeric_limits<uint64_t>::max();
        return max - lhs < rhs ? max : lhs + rhs;
    }

    uint64_t max_size_ = 4096;
    std::deque<T> write_q_;
    std::deque<T> read_q_;
    std::deque<uint64_t> delay_q_;
    uint64_t latency_ = 1;
    bool stall_ = false;
};

} // namespace NocSim
