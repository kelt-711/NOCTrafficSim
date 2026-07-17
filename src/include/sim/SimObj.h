#pragma once

namespace MeshSim {

class SimSys;

class SimObject {
public:
    virtual ~SimObject() = default;

    virtual void Work() = 0;
    virtual void Xfer() = 0;
    virtual void Reset() = 0;
    virtual void ReportStat() = 0;
    virtual SimSys* GetSim() { return nullptr; }
};

using SimObj = SimObject;

} // namespace MeshSim
