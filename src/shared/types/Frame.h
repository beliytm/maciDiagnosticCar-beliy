#pragma once

/**
 * Frame.h - Universal frame structure for all protocols
 * Used for CAN, K-Line, DoIP communication
 */

#include <cstdint>
#include <vector>
#include <string>
#include <sstream>
#include <iomanip>

namespace Shared {

/**
 * Frame - Universal data frame structure
 */
struct Frame {
    uint32_t id;                    // CAN ID or address
    std::vector<uint8_t> data;      // Payload
    uint32_t timestampMs;           // For logging/debugging
    std::string protocol;           // "CAN", "K-Line", "DoIP"
    
    Frame() : id(0), timestampMs(0), protocol("CAN") {}
    
    Frame(uint32_t frameId, std::vector<uint8_t> frameData, 
          const std::string& proto = "CAN")
        : id(frameId)
        , data(std::move(frameData))
        , timestampMs(0)
        , protocol(proto) {}
    
    /**
     * Format frame for logging
     * Example: "0x7E0 [8] 02 01 00 00 00 00 00 00"
     */
    std::string toString() const {
        std::ostringstream ss;
        ss << "0x" << std::hex << std::uppercase << id 
           << " [" << std::dec << data.size() << "]";
        for (uint8_t byte : data) {
            ss << " " << std::hex << std::setfill('0') << std::setw(2) 
               << static_cast<int>(byte);
        }
        return ss.str();
    }
    
    /**
     * Check if frame is empty
     */
    bool empty() const {
        return data.empty();
    }
    
    /**
     * Get data size
     */
    size_t size() const {
        return data.size();
    }
};

/**
 * Response - Communication result wrapper
 */
struct Response {
    bool success;
    Frame frame;
    std::string errorMessage;
    uint32_t responseTimeMs;
    
    Response() : success(false), responseTimeMs(0) {}
    
    Response(bool ok, const Frame& f, const std::string& error = "")
        : success(ok)
        , frame(f)
        , errorMessage(error)
        , responseTimeMs(0) {}
    
    /**
     * Check if response is successful
     */
    bool ok() const { return success; }
    
    /**
     * Create success response
     */
    static Response ok(const Frame& frame) {
        return Response(true, frame);
    }
    
    /**
     * Create error response
     */
    static Response error(const std::string& message) {
        Response r;
        r.success = false;
        r.errorMessage = message;
        return r;
    }
    
    /**
     * Create timeout response
     */
    static Response timeout() {
        return error("Timeout waiting for response");
    }
};

} // namespace Shared
