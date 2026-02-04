#pragma once

/**
 * ECUDatabase.h - ECU Definition Database
 * Priority: CRITICAL (9/10)
 * 
 * WHY CRITICAL:
 * - E/F/G series have DOZENS of ECUs with different protocols
 * - Without database = hardcode everywhere
 * - Adding new models 50x faster
 * 
 * Loads ECU definitions from config/ecus.json
 */

#include "../shared/types/ECUDefinition.h"
#include "../utils/Logger.h"

#include <string>
#include <vector>
#include <map>
#include <fstream>
#include <memory>

// Forward declare nlohmann::json to avoid header dependency
// In implementation, include <nlohmann/json.hpp>

namespace Config {

/**
 * ECUDatabase - Manages ECU definitions loaded from JSON
 */
class ECUDatabase {
public:
    /**
     * Get singleton instance
     */
    static ECUDatabase& instance() {
        static ECUDatabase instance;
        return instance;
    }
    
    // Prevent copying
    ECUDatabase(const ECUDatabase&) = delete;
    ECUDatabase& operator=(const ECUDatabase&) = delete;
    
    /**
     * Load ECU definitions from JSON file
     * @param filepath Path to ecus.json
     * @return true if loaded successfully
     */
    bool loadFromFile(const std::string& filepath);
    
    /**
     * Get ECU definition by name
     * @param name ECU name (e.g., "DME", "KOMBI")
     * @return ECU definition or empty if not found
     */
    Shared::ECUDefinition getECU(const std::string& name) const {
        auto it = ecus_.find(name);
        if (it != ecus_.end()) {
            return it->second;
        }
        LOG_WARN("ECUDatabase", "ECU not found: " + name);
        return Shared::ECUDefinition();
    }
    
    /**
     * Check if ECU exists in database
     */
    bool hasECU(const std::string& name) const {
        return ecus_.find(name) != ecus_.end();
    }
    
    /**
     * Get all ECU definitions
     */
    std::vector<Shared::ECUDefinition> getAllECUs() const {
        std::vector<Shared::ECUDefinition> result;
        result.reserve(ecus_.size());
        for (const auto& [name, ecu] : ecus_) {
            result.push_back(ecu);
        }
        return result;
    }
    
    /**
     * Get ECUs by protocol support
     */
    std::vector<Shared::ECUDefinition> getECUsByProtocol(const std::string& protocol) const {
        std::vector<Shared::ECUDefinition> result;
        for (const auto& [name, ecu] : ecus_) {
            if (ecu.supportsProtocol(protocol)) {
                result.push_back(ecu);
            }
        }
        return result;
    }
    
    /**
     * Get ECUs that support flashing
     */
    std::vector<Shared::ECUDefinition> getFlashableECUs() const {
        std::vector<Shared::ECUDefinition> result;
        for (const auto& [name, ecu] : ecus_) {
            if (ecu.supportsFlashing) {
                result.push_back(ecu);
            }
        }
        return result;
    }
    
    /**
     * Get ECUs that support coding
     */
    std::vector<Shared::ECUDefinition> getCodableECUs() const {
        std::vector<Shared::ECUDefinition> result;
        for (const auto& [name, ecu] : ecus_) {
            if (ecu.supportsCoding) {
                result.push_back(ecu);
            }
        }
        return result;
    }
    
    /**
     * Check if ECU supports flashing
     */
    bool ecuSupportsFlashing(const std::string& name) const {
        auto ecu = getECU(name);
        return ecu.supportsFlashing;
    }
    
    /**
     * Check if ECU supports coding
     */
    bool ecuSupportsCoding(const std::string& name) const {
        auto ecu = getECU(name);
        return ecu.supportsCoding;
    }
    
    /**
     * Register custom ECU definition (for new models)
     */
    void registerECU(const Shared::ECUDefinition& definition) {
        ecus_[definition.name] = definition;
        LOG_INFO("ECUDatabase", "ECU registered: " + definition.name);
    }
    
    /**
     * Get number of ECUs in database
     */
    size_t size() const {
        return ecus_.size();
    }
    
    /**
     * Clear all ECU definitions
     */
    void clear() {
        ecus_.clear();
    }

private:
    ECUDatabase() = default;
    
    std::map<std::string, Shared::ECUDefinition> ecus_;
};

} // namespace Config
