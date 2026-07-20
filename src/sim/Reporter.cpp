#include "sim/Reporter.h"

#include <iomanip>
#include <iostream>

namespace MeshSim {

std::streambuf* Reporter::ReportSetOutStreamFile(const std::string& file_name)
{
    fout_.open(file_name);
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
    std::cout << "\n[" << title << "]\n";
}

void Reporter::ReportVal(const std::string& name, const std::string& value)
{
    std::cout << std::left << std::setw(42) << name << value << '\n';
}

void Reporter::ReportVal(const std::string& name, uint64_t value)
{
    std::cout << std::left << std::setw(42) << name << value << '\n';
}

void Reporter::ReportVal(const std::string& name, double value)
{
    std::cout << std::left << std::setw(42) << name << std::fixed << std::setprecision(2) << value << '\n';
}

void Reporter::ReportPct(const std::string& name, uint64_t numerator, uint64_t denominator)
{
    const double pct = denominator == 0 ? 0.0 : static_cast<double>(numerator) * 100.0 / denominator;
    std::cout << std::left << std::setw(42) << name << std::fixed << std::setprecision(2) << pct << "%\n";
}

void Reporter::ReportAvg(const std::string& name, uint64_t numerator, uint64_t denominator)
{
    const double avg = denominator == 0 ? 0.0 : static_cast<double>(numerator) / denominator;
    ReportVal(name, avg);
}

} // namespace MeshSim
