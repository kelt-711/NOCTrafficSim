#pragma once

#include <cstdint>
#include <fstream>
#include <iosfwd>
#include <string>

namespace NocSim {

constexpr int REPORT_TOTAL_WIDTH = 60;
constexpr int REPORT_NAME_WIDTH = 50;
constexpr int REPORT_VAL_WIDTH = 10;
constexpr int REPORT_PCT_WIDTH = 7;

class Reporter {
public:
    static constexpr int float_prec = 2;
    static constexpr int base_percent = 100;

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

} // namespace NocSim
