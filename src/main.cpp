#include <iostream>
#include <stdexcept>

#include "mesh_config.h"
#include "sim/SimSys.h"

int main()
{
    try {
        MeshSim::SimSys sim;
        sim.Configure(MeshSim::MeshConfig());

        sim.Reset();
        sim.Run();
        sim.ReportStat();

        std::cout << "mesh_sim skeleton ran " << sim.cycles << " cycles\n";
    } catch (const std::exception& err) {
        std::cerr << "mesh_sim error: " << err.what() << '\n';
        return 1;
    }
    return 0;
}
