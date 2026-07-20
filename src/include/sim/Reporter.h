#pragma once

#include <cstdint>
#include <fstream>
#include <iosfwd>
#include <string>

namespace MeshSim {

class Reporter {
public:
    Reporter() = default;

    std::streambuf* ReportSetOutStreamFile(const std::string& file_name);
    void ReportResetOutStreamCout(std::streambuf* old);

    static void ReportTitle(const std::string& title);
    static void ReportVal(const std::string& name, const std::string& value);
    static void ReportVal(const std::string& name, uint64_t value);
    static void ReportVal(const std::string& name, double value);
    static void ReportPct(const std::string& name, uint64_t numerator, uint64_t denominator);
    static void ReportAvg(const std::string& name, uint64_t numerator, uint64_t denominator);

private:
    std::ofstream fout_;
};

} // namespace MeshSim
