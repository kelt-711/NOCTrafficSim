#include "sim/Reporter.h"

#include <iomanip>
#include <iostream>

namespace NocSim {

std::streambuf* Reporter::ReportSetOutStreamFile(const std::string& file_name)
{
    if (fout_.is_open()) {
        fout_.close();
    }
    fout_.open(file_name, std::ios::out | std::ios::trunc);
    if (!fout_) {
        return nullptr;
    }
    return std::cout.rdbuf(fout_.rdbuf());
}

void Reporter::ReportResetOutStreamCout(std::streambuf* old)
{
    if (old != nullptr) {
        std::cout.rdbuf(old);
    }
    if (fout_.is_open()) {
        fout_.close();
    }
}

void Reporter::ReportTitle(const std::string& title)
{
    const int fill_width = REPORT_TOTAL_WIDTH - static_cast<int>(title.length());
    const int left_width = fill_width / float_prec;
    const int right_width = fill_width - left_width;
    std::cout << std::string(left_width, '=') << title << std::string(right_width, '=') << '\n';
}

void Reporter::ReportVal(const std::string& name, const std::string& value)
{
    std::cout << std::left << std::setw(REPORT_NAME_WIDTH - 1) << std::setfill('.') << name << ':';
    std::cout << std::right << std::setw(REPORT_VAL_WIDTH) << std::setfill(' ') << value << '\n';
}

void Reporter::ReportVal(const std::string& name, uint64_t value)
{
    std::cout << std::left << std::setw(REPORT_NAME_WIDTH - 1) << std::setfill('.') << name << ':';
    std::cout << std::right << std::setw(REPORT_VAL_WIDTH) << std::setfill(' ') << std::dec << value << '\n';
}

void Reporter::ReportVal(const std::string& name, double value)
{
    std::cout << std::left << std::setw(REPORT_NAME_WIDTH - 1) << std::setfill('.') << name << ':';
    std::cout << std::right << std::setw(REPORT_VAL_WIDTH) << std::setfill(' ') << std::fixed
              << std::setprecision(float_prec) << value << '\n';
}

void Reporter::ReportPct(const std::string& name, uint64_t numerator, uint64_t denominator)
{
    std::cout << std::left << std::setw(REPORT_NAME_WIDTH - 1) << std::setfill('.') << name << ':';
    std::cout << std::right << std::setw(REPORT_VAL_WIDTH) << std::setfill(' ');
    if (denominator == 0) {
        std::cout << "inf%\n";
        return;
    }
    const double pct = static_cast<double>(numerator) * base_percent / static_cast<double>(denominator);
    std::cout << std::fixed << std::setprecision(float_prec) << pct << "%\n";
}

void Reporter::ReportAvg(const std::string& name, uint64_t numerator, uint64_t denominator)
{
    const double avg = denominator == 0 ? 0.0 : static_cast<double>(numerator) / denominator;
    ReportVal(name, avg);
}

} // namespace NocSim
