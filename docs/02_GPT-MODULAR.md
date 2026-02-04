#GPT-MODULAR v1.0 BMW-DIAG-CPP

##PURPOSE
defines: modular project structure, module contracts, registry
NOT-defines: naming (see 00_GPT-RULES), logging (see 01_GPT-LOGGER)
PRIORITY: 00_GPT-RULES > 02_GPT-MODULAR

##PRINCIPLES (CRITICAL)
- each module = independent plugin (.dll/.so)
- remove module = system still works
- modules communicate ONLY via core/Registry
- NO direct module-to-module includes
- core = STABLE (rarely changes)
- modules = EXPENDABLE (replaceable)

##STRUCTURE
```
maciDiagnostic-beliy/
├── .cursorignore           # Cursor auto-ignore
├── .gptignore              # Universal GPT ignore
├── _ref/                   # GPT-no-read (reference only)
│   └── setup.md
├── docs/
│   ├── 00_GPT-RULES.md
│   ├── 01_GPT-LOGGER.md
│   ├── 02_GPT-MODULAR.md
│   ├── 03_PROJECT-CONTEXT.md
│   └── 04_DEV-STANDARDS.md
├── src/
│   ├── core/
│   │   ├── Base.h          # IModule interface
│   │   ├── Registry.h/.cpp # Module lifecycle
│   │   ├── HAL.h           # Hardware abstraction
│   │   └── StateMachine.h/.cpp
│   ├── modules/
│   │   ├── dtc/
│   │   │   └── DTCModule.h/.cpp
│   │   ├── coding/
│   │   │   └── CodingModule.h/.cpp
│   │   ├── flashing/
│   │   │   └── FlashingModule.h/.cpp
│   │   └── livedata/
│   │       └── LiveDataModule.h/.cpp
│   ├── hardware/
│   │   ├── IAdapter.h      # Adapter interface
│   │   ├── ICOMAdapter.h/.cpp
│   │   ├── VXDIAGAdapter.h/.cpp
│   │   ├── BimCOMAdapter.h/.cpp
│   │   └── MockAdapter.h/.cpp
│   ├── protocol/
│   │   ├── UDS.h/.cpp      # ISO-14229
│   │   ├── KWP2000.h/.cpp
│   │   └── DS2.h/.cpp
│   ├── shared/
│   │   ├── types/
│   │   │   ├── Frame.h
│   │   │   ├── Response.h
│   │   │   └── ECUDefinition.h
│   │   └── interfaces/
│   │       └── IProtocol.h
│   ├── config/
│   │   ├── Constants.h
│   │   ├── ConfigManager.h/.cpp
│   │   └── ECUDatabase.h/.cpp
│   ├── utils/
│   │   ├── Logger.h
│   │   ├── ThreadSafeQueue.h
│   │   └── RetryPolicy.h/.cpp
│   └── main.cpp
├── tests/
│   ├── unit/
│   │   ├── LoggerTest.cpp
│   │   ├── StateMachineTest.cpp
│   │   └── MockAdapterTest.cpp
│   └── integration/
│       └── CANCommunicationTest.cpp
├── config/
│   ├── adapters.json
│   ├── ecus.json
│   └── settings.json
├── logs/
│   └── .gitkeep
└── CMakeLists.txt
```

##MODULE-CONTRACT (CRITICAL)
every module MUST implement IModule:
```cpp
// src/core/Base.h
#pragma once

#include <string>
#include <vector>
#include <memory>

namespace Core {

struct ModuleResult {
    bool success;
    std::string message;
    std::vector<uint8_t> data;
};

class IModule {
public:
    virtual ~IModule() = default;
    
    // Identification
    virtual std::string getName() const = 0;
    virtual std::string getVersion() const = 0;
    
    // Lifecycle
    virtual bool initialize() = 0;      // setup only, NO business logic
    virtual ModuleResult execute() = 0; // main work
    virtual void shutdown() = 0;        // cleanup, idempotent
    
    // Dependencies
    virtual std::vector<std::string> getDependencies() const = 0;
};

using ModulePtr = std::shared_ptr<IModule>;

} // namespace Core
```

RULES:
- initialize() = only setup, NO business logic
- execute() = NO global state mutation
- shutdown() = safe to call multiple times
- getDependencies() = return {} if none

##MODULE-EXAMPLE
```cpp
// src/modules/dtc/DTCModule.h
#pragma once

#include "core/Base.h"
#include "hardware/IAdapter.h"
#include "config/ECUDatabase.h"
#include "utils/Logger.h"

namespace Modules {

class DTCModule : public Core::IModule {
public:
    DTCModule(std::shared_ptr<Hardware::IAdapter> adapter,
              std::shared_ptr<Config::ECUDatabase> ecuDb);
    
    // IModule implementation
    std::string getName() const override { return "DTCModule"; }
    std::string getVersion() const override { return "1.0.0"; }
    
    bool initialize() override;
    Core::ModuleResult execute() override;
    void shutdown() override;
    
    std::vector<std::string> getDependencies() const override {
        return {"HALModule", "ProtocolModule"};
    }
    
    // Module-specific
    std::vector<DTC> readDTCs(const std::string& ecuName);
    bool clearDTCs(const std::string& ecuName);

private:
    std::shared_ptr<Hardware::IAdapter> adapter_;
    std::shared_ptr<Config::ECUDatabase> ecuDb_;
    bool initialized_ = false;
};

} // namespace Modules
```

##REGISTRY-IMPLEMENTATION
```cpp
// src/core/Registry.h
#pragma once

#include "Base.h"
#include "utils/Logger.h"
#include <map>
#include <set>
#include <stdexcept>

namespace Core {

class Registry {
public:
    static Registry& instance() {
        static Registry instance;
        return instance;
    }
    
    void registerModule(ModulePtr module) {
        auto name = module->getName();
        if (modules_.count(name)) {
            throw std::runtime_error("Module already registered: " + name);
        }
        detectCircularDeps(module);
        modules_[name] = module;
        LOG_INFO("Registry", "Module registered: " + name);
    }
    
    ModulePtr getModule(const std::string& name) {
        auto it = modules_.find(name);
        return it != modules_.end() ? it->second : nullptr;
    }
    
    bool initializeAll() {
        auto order = resolveDependencies();
        for (const auto& name : order) {
            auto& module = modules_[name];
            try {
                if (module->initialize()) {
                    initialized_.insert(name);
                    LOG_INFO("Registry", "Module initialized: " + name);
                } else {
                    LOG_ERROR("Registry", "Module init failed", "module=" + name);
                }
            } catch (const std::exception& e) {
                LOG_ERROR("Registry", "Module init exception",
                          "module=" + name + ",error=" + e.what());
            }
        }
        return !initialized_.empty();
    }
    
    void shutdownAll() {
        // Reverse order
        std::vector<std::string> order(initialized_.rbegin(), initialized_.rend());
        for (const auto& name : order) {
            modules_[name]->shutdown();
            LOG_INFO("Registry", "Module shutdown: " + name);
        }
        initialized_.clear();
    }

private:
    Registry() = default;
    
    std::vector<std::string> resolveDependencies() {
        std::set<std::string> visited;
        std::vector<std::string> order;
        
        std::function<void(const std::string&)> visit = [&](const std::string& name) {
            if (visited.count(name)) return;
            visited.insert(name);
            
            auto it = modules_.find(name);
            if (it != modules_.end()) {
                for (const auto& dep : it->second->getDependencies()) {
                    visit(dep);
                }
                order.push_back(name);
            }
        };
        
        for (const auto& [name, _] : modules_) {
            visit(name);
        }
        return order;
    }
    
    void detectCircularDeps(ModulePtr module) {
        // Implement circular dependency detection
        // Throw if cycle detected
    }
    
    std::map<std::string, ModulePtr> modules_;
    std::set<std::string> initialized_;
};

} // namespace Core
```

##FAILURE-BOUNDARIES
registry:
  - duplicate name -> throw exception
  - init failure -> log + skip module
  - circular dependency -> prevent registration

module:
  - invalid config -> fail fast in initialize()
  - runtime error -> catch + log + return error result
  - missing dependency -> skip or wait

main:
  - bootstrap failure -> exit code 1
  - missing modules -> warn + continue

RULE: errors stay within boundary, never crash entire system

##PLUGIN-LOADING
```cpp
// Dynamic loading for modules as plugins
// Windows: LoadLibrary, GetProcAddress
// Linux/macOS: dlopen, dlsym

#ifdef _WIN32
    #include <windows.h>
    #define LOAD_LIB(path) LoadLibraryA(path)
    #define GET_FUNC(lib, name) GetProcAddress(lib, name)
    #define CLOSE_LIB(lib) FreeLibrary(lib)
#else
    #include <dlfcn.h>
    #define LOAD_LIB(path) dlopen(path, RTLD_NOW)
    #define GET_FUNC(lib, name) dlsym(lib, name)
    #define CLOSE_LIB(lib) dlclose(lib)
#endif

// Plugin entry point (each module DLL exports this)
extern "C" {
    Core::IModule* createModule();
    void destroyModule(Core::IModule* module);
}
```

##FORBIDDEN
- direct module-to-module #include
- modify core during module development
- circular dependencies
- global state in modules
- business logic in initialize()
- skip shutdown()

##REQUIRED
- all modules implement IModule
- register via Registry::registerModule()
- log lifecycle events
- handle errors within module
- declare dependencies via getDependencies()
