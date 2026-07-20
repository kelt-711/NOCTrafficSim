#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "simtop_config.h"
#include "sim/ConfigInput.h"
#include "sim/Log.h"
#include "sim/SimSys.h"

namespace {

MeshSim::LogLevel ParseLogLevel(const std::string& level)
{
    if (level == "detail") {
        return MeshSim::LogLevel::DETAIL;
    }
    if (level == "debug") {
        return MeshSim::LogLevel::DEBUG;
    }
    if (level == "info") {
        return MeshSim::LogLevel::INFO;
    }
    if (level == "warn") {
        return MeshSim::LogLevel::WARN;
    }
    if (level == "error") {
        return MeshSim::LogLevel::ERROR;
    }
    if (level == "fatal") {
        return MeshSim::LogLevel::FATAL;
    }
    if (level == "event") {
        return MeshSim::LogLevel::EVENT;
    }
    if (level == "none") {
        return MeshSim::LogLevel::NONE;
    }
    throw std::invalid_argument("unknown log level: " + level);
}

struct CommandLineArgs {
    std::vector<std::string> config_overrides;
    std::string log_file;
};

void PrintUsage(const char* program)
{
    LOG_ERROR << "usage: " << program
              << " [-s <simtop.field=value>] [--log-level <detail|debug|info|warn|error|fatal|event|none>]"
              << " [--log-file <path>]";
}

CommandLineArgs ParseArgs(int argc, char** argv)
{
    CommandLineArgs args;
    for (int i = 1; i < argc; ++i) {
        const std::string arg(argv[i]);
        if (arg == "-h" || arg == "--help") {
            PrintUsage(argv[0]);
            std::exit(0);
        }
        if (arg == "-s") {
            if (i + 1 >= argc) {
                throw std::invalid_argument("-s requires section.field=value");
            }
            args.config_overrides.emplace_back(argv[++i]);
            continue;
        }
        if (arg == "--log-level") {
            if (i + 1 >= argc) {
                throw std::invalid_argument(arg + " requires a log level");
            }
            MeshSim::LoggerManager::ResetLevel(ParseLogLevel(argv[++i]));
            continue;
        }
        if (arg == "--log-file") {
            if (i + 1 >= argc) {
                throw std::invalid_argument(arg + " requires a file path");
            }
            args.log_file = argv[++i];
            continue;
        }
        throw std::invalid_argument("unknown argument: " + arg);
    }
    return args;
}

} // namespace

int main(int argc, char** argv)
{
    try {
        const CommandLineArgs args = ParseArgs(argc, argv);
        if (!args.log_file.empty()) {
            MeshSim::LoggerManager::FileLoggerRegister(args.log_file, false);
        }

        auto config = std::make_shared<MeshSim::SimTopConfig>();
        auto config_inputs = std::make_shared<MeshSim::ConfigInput>();
        if (!config_inputs->Init(args.config_overrides)) {
            throw std::invalid_argument("repeated config override");
        }
        if (!args.config_overrides.empty()) {
            LOG_ERROR << "Override configurations:";
            for (const auto& override : args.config_overrides) {
                LOG_ERROR << override;
            }
            config->overrideDefaultConfig(config_inputs);
            if (config_inputs->UnuseCheck()) {
                throw std::invalid_argument("unused config override");
            }
        }

        MeshSim::SimSys sim;
        sim.Configure(config);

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
