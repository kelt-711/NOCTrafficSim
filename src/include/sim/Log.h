#pragma once

#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>

namespace MeshSim {

class TTYCmd {
public:
    explicit TTYCmd(int code) : code_(code) {}
    std::string Str() const { return "\033[" + std::to_string(code_) + "m"; }

private:
    int code_ = 0;
};

#define TTY_COLOR(n, ...) MeshSim::TTYCmd(n), ##__VA_ARGS__, MeshSim::TTYCmd(0)
#define TTY_RED(...) TTY_COLOR(31, __VA_ARGS__)
#define TTY_GREEN(...) TTY_COLOR(32, __VA_ARGS__)
#define TTY_YELLOW(...) TTY_COLOR(33, __VA_ARGS__)
#define TTY_BLUE(...) TTY_COLOR(34, __VA_ARGS__)
#define TTY_MAGENTA(...) TTY_COLOR(35, __VA_ARGS__)
#define TTY_CYAN(...) TTY_COLOR(36, __VA_ARGS__)
#define TTY_WHITE(...) TTY_COLOR(37, __VA_ARGS__)

enum class LogLevel {
    DETAIL = 0,
    DEBUG,
    INFO,
    WARN,
    ERROR,
    FATAL,
    EVENT,
    NONE,
};

inline const char* LogLevelName(LogLevel level)
{
    switch (level) {
    case LogLevel::DETAIL:
        return "DETAIL";
    case LogLevel::DEBUG:
        return "DEBUG";
    case LogLevel::INFO:
        return "INFO";
    case LogLevel::WARN:
        return "WARN";
    case LogLevel::ERROR:
        return "ERROR";
    case LogLevel::FATAL:
        return "FATAL";
    case LogLevel::EVENT:
        return "EVENT";
    case LogLevel::NONE:
        return "NONE";
    }
    return "UNKNOWN";
}

class StdLogger {
public:
    StdLogger& Log(TTYCmd&& cmd)
    {
        std::cout << cmd.Str();
        return *this;
    }

    template <typename T>
    StdLogger& Log(T&& value)
    {
        std::cout << std::forward<T>(value);
        return *this;
    }

private:
    StdLogger(const StdLogger&) = delete;
    StdLogger& operator=(const StdLogger&) = delete;

public:
    StdLogger() = default;
};

class FileLogger {
public:
    FileLogger(const std::string& filepath, bool append)
    {
        if (append) {
            ofs_.open(filepath, std::ios_base::app);
        } else {
            ofs_.open(filepath);
        }
    }

    FileLogger& Log(TTYCmd&&)
    {
        return *this;
    }

    template <typename T>
    FileLogger& Log(T&& value)
    {
        ofs_ << std::forward<T>(value);
        return *this;
    }

private:
    FileLogger(const FileLogger&) = delete;
    FileLogger& operator=(const FileLogger&) = delete;

    std::ofstream ofs_;
};

class LoggerManager {
public:
    LogLevel level = LogLevel::INFO;
    bool std_enabled = true;
    uint64_t log_cycles = 0;

    static LoggerManager& GetManager()
    {
        static LoggerManager manager;
        return manager;
    }

    static void ResetLevel(LogLevel new_level)
    {
        GetManager().level = new_level;
    }

    static void SetCycles(uint64_t cycles)
    {
        GetManager().log_cycles = cycles;
    }

    static void StdLoggerEnable(bool enabled)
    {
        GetManager().std_enabled = enabled;
    }

    static void FileLoggerRegister(const std::string& filepath, bool append)
    {
        GetManager().file_loggers.emplace(filepath, std::make_unique<FileLogger>(filepath, append));
    }

    static void FileLoggerUnregister(const std::string& filepath)
    {
        GetManager().file_loggers.erase(filepath);
    }

    template <typename T>
    void Log(LogLevel msg_level, T&& text, T&& rich_text)
    {
        std::lock_guard<std::mutex> lock(log_mutex);
        if (msg_level >= level && std_enabled) {
            std_logger.Log(std::forward<T>(rich_text));
            std::cout.flush();
        }
        for (auto& entry : file_loggers) {
            entry.second->Log(text);
        }
    }

private:
    LoggerManager() = default;
    LoggerManager(const LoggerManager&) = delete;
    LoggerManager& operator=(const LoggerManager&) = delete;

    std::mutex log_mutex;
    StdLogger std_logger;
    std::unordered_map<std::string, std::unique_ptr<FileLogger>> file_loggers;
};

constexpr uint32_t LOG_CYCLE_WIDTH = 7;
constexpr uint32_t LOG_LEVEL_WIDTH = 7;
constexpr uint32_t LOG_TAG_WIDTH = 16;

class Logger {
public:
    Logger(LogLevel level, const char* func, int line)
        : level_(level), enable_log_(LoggerManager::GetManager().level <= level)
    {
        if (enable_log_) {
            WritePrefix(nullptr, nullptr, func, line);
        }
    }

    Logger(LogLevel level, const char* unit, const char* stage, const char* func, int line)
        : level_(level), enable_log_(LoggerManager::GetManager().level <= level)
    {
        if (enable_log_) {
            WritePrefix(unit, stage, func, line);
        }
    }

    ~Logger()
    {
        if (enable_log_) {
            Log("\n");
            LoggerManager::GetManager().Log(level_, ss_.str(), ss_rich_.str());
        }
    }

    Logger& Log(TTYCmd&& cmd)
    {
        ss_rich_ << cmd.Str();
        return *this;
    }

    template <typename T>
    Logger& Log(T&& value)
    {
        ss_ << std::forward<T>(value);
        ss_rich_ << std::forward<T>(value);
        return *this;
    }

    template <typename T>
    Logger& operator<<(T&& value)
    {
        if (enable_log_) {
            Log(std::forward<T>(value));
        }
        return *this;
    }

    template <typename... Args>
    Logger& operator()(Args&&... args)
    {
        if (enable_log_) {
            LogArgs(std::forward<Args>(args)...);
        }
        return *this;
    }

private:
    void WritePrefix(const char* unit, const char* stage, const char* func, int line)
    {
        const uint64_t cycles = LoggerManager::GetManager().log_cycles;
        ss_ << "[C:" << std::left << std::setw(LOG_CYCLE_WIDTH) << cycles << "]";
        ss_ << "[" << std::setw(LOG_LEVEL_WIDTH) << LogLevelName(level_) << "]";
        ss_rich_ << ss_.str();

        if (unit != nullptr && stage != nullptr) {
            std::ostringstream tag;
            tag << unit << "." << stage;
            ss_ << "[" << std::setw(LOG_TAG_WIDTH) << tag.str() << "]";
            ss_rich_ << "[" << std::setw(LOG_TAG_WIDTH) << tag.str() << "]";
        }

        ss_ << "[" << func << ":" << line << "] ";
        ss_rich_ << "[" << func << ":" << line << "] ";
    }

    void LogArgs() {}

    template <typename T, typename... Rest>
    void LogArgs(T&& first, Rest&&... rest)
    {
        Log(std::forward<T>(first));
        LogArgs(std::forward<Rest>(rest)...);
    }

    std::stringstream ss_;
    std::stringstream ss_rich_;
    LogLevel level_ = LogLevel::ERROR;
    bool enable_log_ = false;
};

} // namespace MeshSim

#define LOG_LEVEL(lvl) \
    if (MeshSim::LoggerManager::GetManager().level <= (lvl)) MeshSim::Logger((lvl), __func__, __LINE__)

#define LOG_DETAIL LOG_LEVEL(MeshSim::LogLevel::DETAIL)
#define LOG_DEBUG LOG_LEVEL(MeshSim::LogLevel::DEBUG)
#define LOG_DE LOG_DEBUG
#define LOG_INFO LOG_LEVEL(MeshSim::LogLevel::INFO)
#define LOG_WARN LOG_LEVEL(MeshSim::LogLevel::WARN)
#define LOG_ERROR LOG_LEVEL(MeshSim::LogLevel::ERROR)
#define LOG_FATAL LOG_LEVEL(MeshSim::LogLevel::FATAL)
#define LOG_EVENT LOG_LEVEL(MeshSim::LogLevel::EVENT)

#define LOG_LEVEL_M(lvl, unit, stage) \
    if (MeshSim::LoggerManager::GetManager().level <= (lvl)) MeshSim::Logger((lvl), (unit), (stage), __func__, __LINE__)

#define LOG_DETAIL_M(unit, stage) LOG_LEVEL_M(MeshSim::LogLevel::DETAIL, unit, stage)
#define LOG_DEBUG_M(unit, stage) LOG_LEVEL_M(MeshSim::LogLevel::DEBUG, unit, stage)
#define LOG_INFO_M(unit, stage) LOG_LEVEL_M(MeshSim::LogLevel::INFO, unit, stage)
#define LOG_WARN_M(unit, stage) LOG_LEVEL_M(MeshSim::LogLevel::WARN, unit, stage)
#define LOG_ERROR_M(unit, stage) LOG_LEVEL_M(MeshSim::LogLevel::ERROR, unit, stage)
#define LOG_FATAL_M(unit, stage) LOG_LEVEL_M(MeshSim::LogLevel::FATAL, unit, stage)
#define LOG_EVENT_M(unit, stage) LOG_LEVEL_M(MeshSim::LogLevel::EVENT, unit, stage)
