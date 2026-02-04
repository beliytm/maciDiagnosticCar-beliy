#pragma once

/**
 * IAdapter.h - Hardware Abstraction Layer interface
 * All adapters (ICOM, VXDIAG, BimCOM, Mock) MUST implement this interface
 * 
 * Priority: CRITICAL (11/10)
 * - Change adapter without rewriting code
 * - Test without hardware (mock adapters)
 */

#include "../shared/types/Frame.h"

#include <string>
#include <vector>
#include <memory>
#include <functional>

namespace Hardware {

// Re-export for convenience
using Frame = Shared::Frame;
using Response = Shared::Response;

/**
 * Callback types for async operations
 */
using SuccessCallback = std::function<void(const Response&)>;
using ErrorCallback = std::function<void(const std::string&)>;
using ProgressCallback = std::function<void(int percent)>;

/**
 * Adapter capabilities
 */
struct AdapterCapabilities {
    bool supportsCAN;
    bool supportsKLine;
    bool supportsDoIP;
    bool supportsJ2534;
    uint32_t maxBaudRate;
    
    AdapterCapabilities()
        : supportsCAN(true)
        , supportsKLine(false)
        , supportsDoIP(false)
        , supportsJ2534(false)
        , maxBaudRate(500000) {}
};

/**
 * IAdapter - Base interface for all hardware adapters
 * 
 * Implementations:
 * - ICOMAdapter: BMW ICOM / ICOM Next
 * - VXDIAGAdapter: VXDIAG VCX SE
 * - BimCOMAdapter: BimCOM
 * - MockAdapter: Unit testing without hardware
 */
class IAdapter {
public:
    virtual ~IAdapter() = default;
    
    // =========================================================================
    // Connection lifecycle
    // =========================================================================
    
    /**
     * Connect to adapter hardware
     * @return true if connection successful
     */
    virtual bool connect() = 0;
    
    /**
     * Disconnect from adapter
     * @return true if disconnection successful
     */
    virtual bool disconnect() = 0;
    
    /**
     * Check if connected
     */
    virtual bool isConnected() const = 0;
    
    // =========================================================================
    // Synchronous communication
    // =========================================================================
    
    /**
     * Send frame synchronously
     * @param frame Frame to send
     * @return true if sent successfully
     */
    virtual bool send(const Frame& frame) = 0;
    
    /**
     * Receive frame with timeout
     * @param timeoutMs Timeout in milliseconds
     * @return Response containing frame or error
     */
    virtual Response receive(uint32_t timeoutMs) = 0;
    
    /**
     * Send and wait for response (convenience method)
     * @param frame Frame to send
     * @param timeoutMs Timeout in milliseconds
     * @return Response containing reply frame or error
     */
    virtual Response sendAndReceive(const Frame& frame, uint32_t timeoutMs) {
        if (!send(frame)) {
            return Response::error("Send failed");
        }
        return receive(timeoutMs);
    }
    
    // =========================================================================
    // Asynchronous communication
    // =========================================================================
    
    /**
     * Send frame asynchronously
     * @param frame Frame to send
     * @param onSuccess Callback on success
     * @param onError Callback on error
     * @param timeoutMs Timeout in milliseconds
     */
    virtual void sendAsync(const Frame& frame,
                          SuccessCallback onSuccess,
                          ErrorCallback onError,
                          uint32_t timeoutMs = 1000) = 0;
    
    // =========================================================================
    // Adapter information
    // =========================================================================
    
    /**
     * Get adapter name
     */
    virtual std::string getName() const = 0;
    
    /**
     * Get adapter firmware version
     */
    virtual std::string getVersion() const = 0;
    
    /**
     * Get adapter serial number
     */
    virtual std::string getSerialNumber() const = 0;
    
    /**
     * Get adapter capabilities
     */
    virtual AdapterCapabilities getCapabilities() const = 0;
    
    // =========================================================================
    // Protocol support
    // =========================================================================
    
    /**
     * Check if adapter supports a specific protocol
     * @param protocol Protocol name: "CAN", "K-Line", "DoIP", "J2534"
     */
    virtual bool supportsProtocol(const std::string& protocol) const = 0;
    
    /**
     * Get list of supported protocols
     */
    virtual std::vector<std::string> getSupportedProtocols() const = 0;
    
    // =========================================================================
    // Configuration
    // =========================================================================
    
    /**
     * Set CAN baud rate
     * @param baudRate Baud rate (125000, 250000, 500000, 1000000)
     * @return true if set successfully
     */
    virtual bool setBaudRate(uint32_t baudRate) = 0;
    
    /**
     * Get current baud rate
     */
    virtual uint32_t getBaudRate() const = 0;
};

/**
 * Adapter factory for creating adapter instances
 */
class AdapterFactory {
public:
    /**
     * Create adapter instance by type
     * @param type Adapter type: "ICOM", "VXDIAG", "BIMCOM", "MOCK"
     * @return Adapter instance or nullptr if type unknown
     */
    static std::shared_ptr<IAdapter> create(const std::string& type);
    
    /**
     * Get list of available adapter types
     */
    static std::vector<std::string> getAvailableTypes();
};

} // namespace Hardware
