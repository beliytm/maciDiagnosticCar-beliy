#pragma once

/**
 * Logger.h - Unified Logging System
 * Priority: CRITICAL (12/10)
 * 
 * Format: [timestamp][LEVEL][MODULE][thread-id] message | context
 * 
 * WHY CRITICAL:
 * - Diagnose problems 10x faster
 * - See full flow: UI → C++ → CAN → ECU
 * - ~60 tokens per log (optimized for GPT analysis)
 */

#include <string>
#include <sstream>
#include <mutex>
#include <chrono>
#include <thread>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <vector>
#include <cstdint>
#include <functional>

namespace Logging {

/**
 * Log severity levels
 */
enum class Level {
    TRACE,   // CAN frames, low-level protocol details
    DEBUG,   // Function entry/exit, state changes
    INFO,    // High-level operations (DTC read started, etc)
    WARN,    // Recoverable errors, retries
    ERROR,   // Operation failures
    FATAL    // Unrecoverable errors
};

/**
 * Convert level to string
 */
inline const char* levelToString(Level level) {
    switch (level) {
        case Level::TRACE: return "TRACE";
        case Level::DEBUG: return "DEBUG";
        case Level::INFO:  return "INFO";
        case Level::WARN:  return "WARN";
        case Level::ERROR: return "ERROR";
        case Level::FATAL: return "FATAL";
        default: return "UNKNOWN";
    }
}

/**
 * UI callback type for log panel updates
 * Parameters: level, logLine (formatted string)
 */
using LogCallback = std::function<void(Level, const std::string&)>;

/**
 * Logger - Thread-safe, timestamped, module-tagged logging
 * 
 * Output format:
 * [2026-02-01 14:23:45.123][TRACE][CAN][T-1234] TX: 0x7E0 [8] 02 01 00...
 */
class Logger {
public:
    static Logger& instance() {
        static Logger instance;
        return instance;
    }
    
    // Prevent copying
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    
    /**
     * Set minimum log level
     */
    void setLevel(Level level) { 
        minLevel_ = level; 
    }
    
    /**
     * Get current log level
     */
    Level getLevel() const {
        return minLevel_;
    }
    
    /**
     * Set output file path
     */
    void setOutputFile(const std::string& path) {
        std::lock_guard<std::mutex> lock(mutex_);
        if (logFile_.is_open()) {
            logFile_.close();
        }
        logFile_.open(path, std::ios::app);
        logFilePath_ = path;
    }
    
    /**
     * Enable/disable console output
     */
    void enableConsole(bool enable) { 
        consoleEnabled_ = enable; 
    }
    
    /**
     * Set UI callback for log panel updates
     * @param callback Function to call when new log is added
     */
    void setUICallback(LogCallback callback) {
        std::lock_guard<std::mutex> lock(mutex_);
        uiCallback_ = callback;
    }
    
    /**
     * Remove UI callback
     */
    void removeUICallback() {
        std::lock_guard<std::mutex> lock(mutex_);
        uiCallback_ = nullptr;
    }
    
    /**
     * Main log function
     * @param level Log level
     * @param module Module name (CAN, ECU, Protocol, etc)
     * @param message Log message
     * @param context Optional context (key=value pairs)
     */
    void log(Level level, const std::string& module,
             const std::string& message, const std::string& context = "") {
        if (level < minLevel_) return;
        
        std::lock_guard<std::mutex> lock(mutex_);
        
        auto now = std::chrono::system_clock::now();
        auto time = std::chrono::system_clock::to_time_t(now);
        auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
            now.time_since_epoch()) % 1000;
        
        std::ostringstream ss;
        ss << "[" << std::put_time(std::localtime(&time), "%Y-%m-%d %H:%M:%S")
           << "." << std::setfill('0') << std::setw(3) << ms.count() << "]"
           << "[" << levelToString(level) << "]"
           << "[" << module << "]"
           << "[T-" << std::this_thread::get_id() << "] "
           << message;
        
        if (!context.empty()) {
            ss << " | " << context;
        }
        
        std::string logLine = ss.str();
        
        if (consoleEnabled_) {
            // Use different colors for different levels (ANSI codes)
            std::ostream& out = (level >= Level::ERROR) ? std::cerr : std::cout;
            out << logLine << std::endl;
        }
        
        if (logFile_.is_open()) {
            logFile_ << logLine << std::endl;
            logFile_.flush();
        }
        
        // Notify UI callback if set
        if (uiCallback_) {
            uiCallback_(level, logLine);
        }
    }
    
    /**
     * Flush log file
     */
    void flush() {
        std::lock_guard<std::mutex> lock(mutex_);
        if (logFile_.is_open()) {
            logFile_.flush();
        }
    }

private:
    Logger() : minLevel_(Level::DEBUG), consoleEnabled_(true), uiCallback_(nullptr) {}
    
    ~Logger() {
        if (logFile_.is_open()) {
            logFile_.close();
        }
    }
    
    Level minLevel_;
    bool consoleEnabled_;
    std::mutex mutex_;
    std::ofstream logFile_;
    std::string logFilePath_;
    LogCallback uiCallback_;
};

// =============================================================================
// Convenience macros
// =============================================================================

#define LOG_TRACE(module, msg) \
    Logging::Logger::instance().log(Logging::Level::TRACE, module, msg)

#define LOG_DEBUG(module, msg) \
    Logging::Logger::instance().log(Logging::Level::DEBUG, module, msg)

#define LOG_INFO(module, msg) \
    Logging::Logger::instance().log(Logging::Level::INFO, module, msg)

#define LOG_WARN(module, msg) \
    Logging::Logger::instance().log(Logging::Level::WARN, module, msg)

#define LOG_ERROR(module, msg, ctx) \
    Logging::Logger::instance().log(Logging::Level::ERROR, module, msg, ctx)

#define LOG_FATAL(module, msg, ctx) \
    Logging::Logger::instance().log(Logging::Level::FATAL, module, msg, ctx)

// =============================================================================
// CAN frame logging helpers
// =============================================================================

/**
 * Format CAN frame for logging
 * Example: "0x7E0 [8] 02 01 00 00 00 00 00 00"
 */
inline std::string formatCANFrame(uint32_t id, const std::vector<uint8_t>& data) {
    std::ostringstream ss;
    ss << "0x" << std::hex << std::uppercase << id 
       << " [" << std::dec << data.size() << "]";
    for (uint8_t byte : data) {
        ss << " " << std::hex << std::setfill('0') << std::setw(2) 
           << std::uppercase << static_cast<int>(byte);
    }
    return ss.str();
}

#define LOG_CAN_TX(id, data) \
    LOG_TRACE("CAN", "TX: " + Logging::formatCANFrame(id, data))

#define LOG_CAN_RX(id, data) \
    LOG_TRACE("CAN", "RX: " + Logging::formatCANFrame(id, data))

} // namespace Logging
