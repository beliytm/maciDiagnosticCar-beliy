#pragma once

/**
 * MockAdapter.h - Mock adapter for unit testing
 * Simulates hardware responses without actual device
 */

#include "IAdapter.h"
#include "../utils/Logger.h"

#include <queue>
#include <mutex>

namespace Hardware {

/**
 * MockAdapter - Testing adapter without hardware
 * 
 * Usage:
 *   MockAdapter adapter;
 *   adapter.expectRequest({0x7E0, {0x02, 0x01, 0x00}});
 *   adapter.willRespond(Response::ok({0x7E8, {0x06, 0x41, 0x00}}));
 *   
 *   adapter.send(request);
 *   auto response = adapter.receive(1000);
 *   
 *   adapter.verify(); // Throws if expectations not met
 */
class MockAdapter : public IAdapter {
public:
    MockAdapter() : connected_(false), baudRate_(500000) {}
    
    // =========================================================================
    // Test setup methods
    // =========================================================================
    
    /**
     * Set expected request frame
     */
    void expectRequest(const Frame& frame) {
        std::lock_guard<std::mutex> lock(mutex_);
        expectedRequests_.push(frame);
    }
    
    /**
     * Set response to return
     */
    void willRespond(const Response& response) {
        std::lock_guard<std::mutex> lock(mutex_);
        scheduledResponses_.push(response);
    }
    
    /**
     * Verify all expectations were met
     * @throws std::runtime_error if expectations not met
     */
    void verify() {
        std::lock_guard<std::mutex> lock(mutex_);
        
        if (!expectedRequests_.empty()) {
            throw std::runtime_error("MockAdapter: " + 
                std::to_string(expectedRequests_.size()) + 
                " expected requests not received");
        }
        
        if (!scheduledResponses_.empty()) {
            throw std::runtime_error("MockAdapter: " + 
                std::to_string(scheduledResponses_.size()) + 
                " scheduled responses not consumed");
        }
    }
    
    /**
     * Reset all expectations
     */
    void reset() {
        std::lock_guard<std::mutex> lock(mutex_);
        while (!expectedRequests_.empty()) expectedRequests_.pop();
        while (!scheduledResponses_.empty()) scheduledResponses_.pop();
        receivedFrames_.clear();
    }
    
    /**
     * Get all received frames (for verification)
     */
    std::vector<Frame> getReceivedFrames() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return receivedFrames_;
    }
    
    // =========================================================================
    // IAdapter implementation
    // =========================================================================
    
    bool connect() override {
        connected_ = true;
        LOG_INFO("MockAdapter", "Connected");
        return true;
    }
    
    bool disconnect() override {
        connected_ = false;
        LOG_INFO("MockAdapter", "Disconnected");
        return true;
    }
    
    bool isConnected() const override {
        return connected_;
    }
    
    bool send(const Frame& frame) override {
        if (!connected_) {
            LOG_ERROR("MockAdapter", "Send failed - not connected", "");
            return false;
        }
        
        std::lock_guard<std::mutex> lock(mutex_);
        
        LOG_CAN_TX(frame.id, frame.data);
        receivedFrames_.push_back(frame);
        
        // If we have expected requests, validate
        if (!expectedRequests_.empty()) {
            auto expected = expectedRequests_.front();
            expectedRequests_.pop();
            
            if (frame.id != expected.id || frame.data != expected.data) {
                LOG_WARN("MockAdapter", "Unexpected request | expected=" + 
                         expected.toString() + ",received=" + frame.toString());
            }
        }
        
        return true;
    }
    
    Response receive(uint32_t timeoutMs) override {
        if (!connected_) {
            return Response::error("Not connected");
        }
        
        std::lock_guard<std::mutex> lock(mutex_);
        
        if (scheduledResponses_.empty()) {
            return Response::timeout();
        }
        
        auto response = scheduledResponses_.front();
        scheduledResponses_.pop();
        
        if (response.ok()) {
            LOG_CAN_RX(response.frame.id, response.frame.data);
        }
        
        return response;
    }
    
    void sendAsync(const Frame& frame,
                   SuccessCallback onSuccess,
                   ErrorCallback onError,
                   uint32_t timeoutMs) override {
        if (!send(frame)) {
            if (onError) onError("Send failed");
            return;
        }
        
        auto response = receive(timeoutMs);
        if (response.ok()) {
            if (onSuccess) onSuccess(response);
        } else {
            if (onError) onError(response.errorMessage);
        }
    }
    
    std::string getName() const override { 
        return "MockAdapter"; 
    }
    
    std::string getVersion() const override { 
        return "1.0.0"; 
    }
    
    std::string getSerialNumber() const override { 
        return "MOCK-001"; 
    }
    
    AdapterCapabilities getCapabilities() const override {
        AdapterCapabilities caps;
        caps.supportsCAN = true;
        caps.supportsKLine = true;
        caps.supportsDoIP = true;
        caps.supportsJ2534 = true;
        caps.maxBaudRate = 1000000;
        return caps;
    }
    
    bool supportsProtocol(const std::string& protocol) const override {
        return true; // Mock supports everything
    }
    
    std::vector<std::string> getSupportedProtocols() const override {
        return {"CAN", "K-Line", "DoIP", "J2534"};
    }
    
    bool setBaudRate(uint32_t baudRate) override {
        baudRate_ = baudRate;
        return true;
    }
    
    uint32_t getBaudRate() const override {
        return baudRate_;
    }

private:
    mutable std::mutex mutex_;
    bool connected_;
    uint32_t baudRate_;
    
    std::queue<Frame> expectedRequests_;
    std::queue<Response> scheduledResponses_;
    std::vector<Frame> receivedFrames_;
};

} // namespace Hardware
