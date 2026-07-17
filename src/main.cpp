#include <stdexcept>

#include "mesh_config.h"
#include "sim/Log.h"
#include "sim/SimSys.h"

int main()
{
    try {
        MeshSim::SimSys sim;
        sim.Configure(MeshSim::MeshConfig());

        sim.Reset();
        sim.Run();
        sim.ReportStat();

        LOG_INFO << "mesh_sim skeleton ran " << sim.cycles << " cycles";
    } catch (const std::exception& err) {
        LOG_ERROR << "mesh_sim error: " << err.what();
        return 1;
    }
    return 0;
}
