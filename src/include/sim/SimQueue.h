#pragma once

#include <cassert>
#include <cstdint>
#include <deque>
#include <utility>

#include "sim/SimObj.h"

namespace MeshSim {

template <class T>
class SimQueue : public SimObj {
public:
    SimQueue() = default;

    void SetLatency(uint32_t latency)
    {
        latency_ = latency == 0 ? 1 : latency;
    }

    void InitMaxSize(uint32_t size)
    {
        max_size_ = size == 0 ? 1 : size;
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
        assert(!Full());
        write_q_.emplace_back(std::forward<Args>(args)...);
        delay_q_.push_back(latency_);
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
    bool Full(uint32_t reserve) const { return Size() + SizeW() + reserve >= max_size_; }
    uint32_t Size() const { return static_cast<uint32_t>(read_q_.size()); }
    uint32_t SizeW() const { return static_cast<uint32_t>(write_q_.size()); }
    uint32_t MaxSize() const { return max_size_; }

    bool GetStall() const { return stall_; }
    void SetStall() { stall_ = true; }
    void UnsetStall() { stall_ = false; }

private:
    uint32_t max_size_ = 4096;
    std::deque<T> write_q_;
    std::deque<T> read_q_;
    std::deque<uint32_t> delay_q_;
    uint32_t latency_ = 1;
    bool stall_ = false;
};

} // namespace MeshSim
