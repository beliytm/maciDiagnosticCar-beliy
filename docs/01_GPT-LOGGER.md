#GPT-LOGGER v1.0 BMW-DIAG-CPP

##FORMAT (CRITICAL)
OUTPUT: [timestamp][LEVEL][MODULE][thread-id] message | context
MACROS: LOG_TRACE, LOG_DEBUG, LOG_INFO, LOG_WARN, LOG_ERROR, LOG_FATAL
TOKENS: ~60 per log (optimized for GPT analysis)
ACCURACY: 95% GPT fix rate

##FIELDS
timestamp = ISO format with milliseconds (WHEN)
LEVEL = TRACE|DEBUG|INFO|WARN|ERROR|FATAL (severity)
MODULE = component name: CAN, ECU, Protocol, HAL, Config (WHERE)
thread-id = thread identifier (WHICH thread)
message = human-readable description (WHAT)
context = key=value pairs (WHY - undefined, null, timeout values)

##EXAMPLE-OUTPUT
```
[2026-02-01 14:23:45.123][TRACE][CAN][T-1234] TX: 0x7E0 [8] 02 01 00 00 00 00 00 00
[2026-02-01 14:23:45.223][TRACE][CAN][T-1234] RX: 0x7E8 [8] 06 41 00 BE 3F B8 13 00
[2026-02-01 14:23:46.500][ERROR][ECU][T-1234] Timeout waiting for response | ecuName=DME,canId=0x7E0,timeout=1000ms
[2026-02-01 14:23:46.501][DEBUG][Protocol][T-1234] State transition | from=DIAGNOSTIC_SESSION,to=ERROR_STATE
```

GPT-UNDERSTANDING:
- WHEN: 2026-02-01 14:23:46.500
- WHERE: ECU module
- WHAT: Timeout waiting for response
- WHY: ecuName=DME, canId=0x7E0, timeout=1000ms
- SOLUTION: check ECU connection, increase timeout, verify CAN ID

##LOGGER-IMPLEMENTATION
```cpp
// src/utils/Logger.h
#pragma once

#include <string>
#include <sstream>
#include <mutex>
#include <chrono>
#include <thread>
#include <fstream>
#include <iostream>
#include <iomanip>

namespace Logging {

enum class Level {
    TRACE,   // CAN frames, low-level protocol
    DEBUG,   // Function entry/exit, state changes
    INFO,    // High-level operations
    WARN,    // Recoverable errors, retries
    ERROR,   // Operation failures
    FATAL    // Unrecoverable errors
};

class Logger {
public:
    static Logger& instance() {
        static Logger instance;
        return instance;
    }

    void setLevel(Level level) { minLevel_ = level; }
    void setOutputFile(const std::string& path) { 
        logFile_.open(path, std::ios::app);
    }
    void enableConsole(bool enable) { consoleEnabled_ = enable; }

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
            std::cerr << logLine << std::endl;
        }
        if (logFile_.is_open()) {
            logFile_ << logLine << std::endl;
            logFile_.flush();
        }
    }

private:
    Logger() = default;
    
    static const char* levelToString(Level level) {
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
    
    Level minLevel_ = Level::DEBUG;
    bool consoleEnabled_ = true;
    std::mutex mutex_;
    std::ofstream logFile_;
};

// Convenience macros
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

// CAN frame logging helper
inline std::string formatCANFrame(uint32_t id, const std::vector<uint8_t>& data) {
    std::ostringstream ss;
    ss << "0x" << std::hex << std::uppercase << id 
       << " [" << std::dec << data.size() << "]";
    for (uint8_t byte : data) {
        ss << " " << std::hex << std::setfill('0') << std::setw(2) 
           << static_cast<int>(byte);
    }
    return ss.str();
}

#define LOG_CAN_TX(id, data) \
    LOG_TRACE("CAN", "TX: " + Logging::formatCANFrame(id, data))

#define LOG_CAN_RX(id, data) \
    LOG_TRACE("CAN", "RX: " + Logging::formatCANFrame(id, data))

} // namespace Logging
```

##USAGE-PATTERN
```cpp
#include "utils/Logger.h"
using namespace Logging;

// Error logging with context
Response fetchData(const std::string& ecuName, uint32_t timeout) {
    try {
        auto response = adapter_->query(ecuName, timeout);
        return response;
    } catch (const std::exception& e) {
        LOG_ERROR("ECU", "Query failed",
                  "ecuName=" + ecuName + 
                  ",timeout=" + std::to_string(timeout) + "ms" +
                  ",error=" + e.what());
        throw;
    }
}

// State transitions
void onStateChange(DiagnosticState from, DiagnosticState to) {
    LOG_DEBUG("Protocol", "State transition | from=" + 
              stateToString(from) + ",to=" + stateToString(to));
}

// CAN frame logging
void sendFrame(const Frame& frame) {
    LOG_CAN_TX(frame.id, frame.data);
    adapter_->send(frame);
}

// Info logging
void startDTCRead(const std::string& ecuName) {
    LOG_INFO("DTC", "Starting DTC read | ecu=" + ecuName);
}

// Warning logging
void onRetry(int attempt, int maxAttempts) {
    LOG_WARN("Retry", "Retrying operation | attempt=" + 
             std::to_string(attempt) + "/" + std::to_string(maxAttempts));
}
```

##CONTEXT-RULES
INCLUDE:
- timeout values
- ECU names, CAN IDs
- retry counts
- state names
- error messages
- null/undefined indicators

EXCLUDE:
- full binary dumps (>16 bytes)
- sensitive data (VIN, keys)
- timestamps in context (already in header)
- unrelated variables

YES:
  ctx: "ecuName=DME,canId=0x7E0,timeout=1000ms"
  ctx: "state=IDLE,expected=DIAGNOSTIC_SESSION"
  ctx: "attempt=3/3,lastError=timeout"

NO:
  ctx: "fullResponse=[256 bytes...]"
  ctx: "vin=WBAXXXXXXX"
  ctx: "allECUs=[50 items]"

##MANDATORY-LOGGING-POINTS

1. CAN-COMMUNICATION:
```cpp
LOG_CAN_TX(frame.id, frame.data);  // every send
LOG_CAN_RX(frame.id, frame.data);  // every receive
```

2. STATE-TRANSITIONS:
```cpp
LOG_DEBUG("Protocol", "State: " + fromState + " -> " + toState);
```

3. ECU-OPERATIONS:
```cpp
LOG_INFO("ECU", "Starting operation | ecu=" + ecuName + ",op=" + opName);
LOG_INFO("ECU", "Operation complete | ecu=" + ecuName + ",result=success");
```

4. ERRORS:
```cpp
LOG_ERROR("Module", "Description", "key1=val1,key2=val2");
```

5. SECURITY:
```cpp
LOG_WARN("Security", "Unlock attempt failed | ecu=" + ecu + ",attempt=" + n);
```

##FORBIDDEN
std::cout << error -> use LOG_ERROR
std::cerr << msg -> use LOG_*
printf("error") -> use LOG_ERROR
empty catch without log -> must LOG_ERROR

##REQUIRED
ALWAYS: LOG_ERROR with context in catch blocks
ALWAYS: LOG_CAN_TX/RX for all CAN frames
ALWAYS: LOG_DEBUG for state transitions
FORMAT: LOG_*(module, message, context)
