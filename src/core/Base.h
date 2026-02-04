#pragma once

/**
 * Base.h - Core module interface definitions
 * All modules MUST implement IModule interface
 */

#include <string>
#include <vector>
#include <memory>

namespace Core {

/**
 * Result of module execution
 */
struct ModuleResult {
    bool success;
    std::string message;
    std::vector<uint8_t> data;
    
    static ModuleResult ok(const std::string& msg = "") {
        return {true, msg, {}};
    }
    
    static ModuleResult ok(const std::vector<uint8_t>& data, const std::string& msg = "") {
        return {true, msg, data};
    }
    
    static ModuleResult error(const std::string& msg) {
        return {false, msg, {}};
    }
};

/**
 * IModule - Base interface for all modules
 * 
 * Contract:
 * - initialize(): setup only, NO business logic
 * - execute(): main work, NO global state mutation
 * - shutdown(): cleanup, safe to call multiple times (idempotent)
 * - getDependencies(): return {} if none
 */
class IModule {
public:
    virtual ~IModule() = default;
    
    // Identification
    virtual std::string getName() const = 0;
    virtual std::string getVersion() const = 0;
    
    // Lifecycle
    virtual bool initialize() = 0;
    virtual ModuleResult execute() = 0;
    virtual void shutdown() = 0;
    
    // Dependencies
    virtual std::vector<std::string> getDependencies() const = 0;
};

using ModulePtr = std::shared_ptr<IModule>;

} // namespace Core
