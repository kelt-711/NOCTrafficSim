#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "simtop_config.h"
#include "ConfigInput.h"
#include "sim/Log.h"
#include "sim/SimSys.h"

namespace {

NocSim::LogLevel ParseLogLevel(const std::string& level)
{
    if (level == "detail") {
        return NocSim::LogLevel::DETAIL;
    }
    if (level == "debug") {
        return NocSim::LogLevel::DEBUG;
    }
    if (level == "info") {
        return NocSim::LogLevel::INFO;
    }
    if (level == "warn") {
        return NocSim::LogLevel::WARN;
    }
    if (level == "error") {
        return NocSim::LogLevel::ERROR;
    }
    if (level == "fatal") {
        return NocSim::LogLevel::FATAL;
    }
    if (level == "event") {
        return NocSim::LogLevel::EVENT;
    }
    if (level == "none") {
        return NocSim::LogLevel::NONE;
    }
    throw std::invalid_argument("unknown log level: " + level);
}

struct CommandLineArgs {
    std::vector<std::string> config_overrides;
};

void PrintUsage(const char* program)
{
    LOG_ERROR << "usage: " << program
              << " [-s <simtop.field=value>] [--log-level <detail|debug|info|warn|error|fatal|event|none>]";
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
            NocSim::LoggerManager::ResetLevel(ParseLogLevel(argv[++i]));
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

        auto config = std::make_shared<NocSim::SimTopConfig>();
        auto config_inputs = std::make_shared<NocSim::ConfigInput>();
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

        NocSim::SimSys sim;
        sim.Configure(config);

        sim.Reset();
        sim.Run();
        sim.ReportStat();

        LOG_INFO << "noc_sim skeleton ran " << sim.cycles << " cycles";
    } catch (const std::exception& err) {
        LOG_ERROR << "noc_sim error: " << err.what();
        return 1;
    }
    return 0;
}
