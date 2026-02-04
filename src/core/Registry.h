#pragma once

/**
 * Registry.h - Module lifecycle manager
 * Singleton pattern for global module registration and management
 */

#include "Base.h"
#include "../utils/Logger.h"

#include <map>
#include <set>
#include <functional>
#include <stdexcept>

namespace Core {

class Registry {
public:
    static Registry& instance() {
        static Registry instance;
        return instance;
    }
    
    // Prevent copying
    Registry(const Registry&) = delete;
    Registry& operator=(const Registry&) = delete;
    
    /**
     * Register a module
     * @throws std::runtime_error if module already registered or circular dependency
     */
    void registerModule(ModulePtr module) {
        auto name = module->getName();
        
        if (modules_.count(name)) {
            throw std::runtime_error("Module already registered: " + name);
        }
        
        detectCircularDeps(module);
        modules_[name] = module;
        
        LOG_INFO("Registry", "Module registered: " + name);
    }
    
    /**
     * Get module by name
     * @return Module pointer or nullptr if not found
     */
    ModulePtr getModule(const std::string& name) {
        auto it = modules_.find(name);
        return it != modules_.end() ? it->second : nullptr;
    }
    
    /**
     * Get module by name with type cast
     */
    template<typename T>
    std::shared_ptr<T> getModule(const std::string& name) {
        return std::dynamic_pointer_cast<T>(getModule(name));
    }
    
    /**
     * Initialize all registered modules in dependency order
     * @return true if at least one module initialized successfully
     */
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
    
    /**
     * Shutdown all modules in reverse order
     */
    void shutdownAll() {
        std::vector<std::string> order(initialized_.rbegin(), initialized_.rend());
        
        for (const auto& name : order) {
            try {
                modules_[name]->shutdown();
                LOG_INFO("Registry", "Module shutdown: " + name);
            } catch (const std::exception& e) {
                LOG_ERROR("Registry", "Module shutdown exception",
                          "module=" + name + ",error=" + e.what());
            }
        }
        
        initialized_.clear();
    }
    
    /**
     * Check if module is initialized
     */
    bool isInitialized(const std::string& name) const {
        return initialized_.count(name) > 0;
    }
    
    /**
     * Get list of all registered module names
     */
    std::vector<std::string> getRegisteredModules() const {
        std::vector<std::string> names;
        names.reserve(modules_.size());
        for (const auto& [name, _] : modules_) {
            names.push_back(name);
        }
        return names;
    }

private:
    Registry() = default;
    
    /**
     * Resolve dependencies using topological sort
     */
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
    
    /**
     * Detect circular dependencies
     * @throws std::runtime_error if cycle detected
     */
    void detectCircularDeps(ModulePtr module) {
        std::set<std::string> visited;
        std::set<std::string> inStack;
        
        std::function<void(const std::string&, std::vector<std::string>&)> check = 
            [&](const std::string& name, std::vector<std::string>& path) {
                if (inStack.count(name)) {
                    std::string cycle;
                    for (const auto& n : path) {
                        cycle += n + " -> ";
                    }
                    cycle += name;
                    throw std::runtime_error("Circular dependency: " + cycle);
                }
                
                if (visited.count(name)) return;
                
                visited.insert(name);
                inStack.insert(name);
                path.push_back(name);
                
                auto it = modules_.find(name);
                if (it != modules_.end()) {
                    for (const auto& dep : it->second->getDependencies()) {
                        check(dep, path);
                    }
                }
                
                path.pop_back();
                inStack.erase(name);
            };
        
        std::vector<std::string> path;
        check(module->getName(), path);
    }
    
    std::map<std::string, ModulePtr> modules_;
    std::set<std::string> initialized_;
};

} // namespace Core
