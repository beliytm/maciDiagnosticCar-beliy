#pragma once

/**
 * ECUDefinition.h - ECU definition structure
 * Loaded from config/ecus.json
 */

#include <string>
#include <vector>
#include <cstdint>

namespace Shared {

/**
 * Protocol parameters for ECU communication
 */
struct ProtocolParams {
    uint32_t securityLevel;         // 0x01, 0x03, 0x11, etc
    uint32_t diagnosticSession;     // 0x01 default, 0x03 extended
    uint32_t testerPresentIntervalMs; // Usually 2000ms
    uint32_t responseTimeoutMs;     // Response timeout
    uint32_t p2ServerMax;           // P2 timing
    uint32_t p2StarServerMax;       // P2* timing (extended)
    
    ProtocolParams()
        : securityLevel(0x01)
        , diagnosticSession(0x03)
        , testerPresentIntervalMs(2000)
        , responseTimeoutMs(1000)
        , p2ServerMax(50)
        , p2StarServerMax(5000) {}
};

/**
 * ECUDefinition - Complete ECU specification
 */
struct ECUDefinition {
    std::string name;               // "DME", "DDE", "KOMBI", etc
    std::string description;        // Human-readable name
    uint32_t canIdRequest;          // CAN ID for requests (e.g., 0x7E0)
    uint32_t canIdResponse;         // CAN ID for responses (e.g., 0x7E8)
    std::vector<std::string> protocols; // "KWP2000", "UDS", "DS2"
    std::string dtcFormat;          // "BMW_SPECIFIC", "ISO14229"
    bool supportsCoding;
    bool supportsFlashing;
    bool supportsAdaptation;
    ProtocolParams protocolParams;
    
    ECUDefinition()
        : canIdRequest(0)
        , canIdResponse(0)
        , dtcFormat("ISO14229")
        , supportsCoding(false)
        , supportsFlashing(false)
        , supportsAdaptation(false) {}
    
    /**
     * Check if ECU supports a specific protocol
     */
    bool supportsProtocol(const std::string& protocol) const {
        for (const auto& p : protocols) {
            if (p == protocol) return true;
        }
        return false;
    }
    
    /**
     * Get primary protocol (first in list)
     */
    std::string getPrimaryProtocol() const {
        return protocols.empty() ? "UDS" : protocols[0];
    }
};

} // namespace Shared
