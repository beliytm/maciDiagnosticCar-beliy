#pragma once

/**
 * RetryPolicy.h - Error recovery and retry logic
 * Priority: MEDIUM-HIGH (6/10)
 * 
 * WHY IMPORTANT:
 * - CAN bus is UNSTABLE (interference, packet loss)
 * - Without retry = 50% operations fail
 * - Especially critical for flashing
 */

#include "Logger.h"

#include <functional>
#include <thread>
#include <chrono>
#include <string>

namespace Retry {

/**
 * Backoff strategy for retries
 */
enum class BackoffStrategy {
    FIXED,          // Fixed delay between retries
    LINEAR,         // Linearly increasing delay
    EXPONENTIAL     // Exponentially increasing delay (recommended)
};

/**
 * RetryPolicy - Configurable retry logic
 * 
 * Usage:
 *   RetryPolicy policy(3, BackoffStrategy::EXPONENTIAL);
 *   bool success = policy.execute([&]() {
 *       return adapter->send(frame);
 *   });
 */
class RetryPolicy {
public:
    /**
     * Constructor
     * @param maxAttempts Maximum number of attempts
     * @param strategy Backoff strategy
     * @param initialDelayMs Initial delay in milliseconds
     * @param maxDelayMs Maximum delay cap in milliseconds
     */
    RetryPolicy(uint32_t maxAttempts = 3,
                BackoffStrategy strategy = BackoffStrategy::EXPONENTIAL,
                uint32_t initialDelayMs = 100,
                uint32_t maxDelayMs = 5000)
        : maxAttempts_(maxAttempts)
        , strategy_(strategy)
        , initialDelayMs_(initialDelayMs)
        , maxDelayMs_(maxDelayMs)
        , attemptCount_(0) {}
    
    /**
     * Execute operation with retry
     * @param operation Function returning bool (true = success)
     * @return true if operation succeeded within max attempts
     */
    template<typename Func>
    bool execute(Func operation) {
        return execute(operation, [](bool result) { return !result; });
    }
    
    /**
     * Execute operation with custom retry condition
     * @param operation Function to execute
     * @param shouldRetry Predicate determining if retry is needed
     * @return true if operation succeeded within max attempts
     */
    template<typename Func, typename Predicate>
    bool execute(Func operation, Predicate shouldRetry) {
        reset();
        
        for (uint32_t attempt = 1; attempt <= maxAttempts_; ++attempt) {
            attemptCount_ = attempt;
            
            try {
                auto result = operation();
                
                if (!shouldRetry(result)) {
                    return true; // Success
                }
                
                if (attempt < maxAttempts_) {
                    uint32_t delay = calculateDelay(attempt);
                    LOG_WARN("Retry", "Attempt " + std::to_string(attempt) + 
                             "/" + std::to_string(maxAttempts_) + 
                             " failed, retrying in " + std::to_string(delay) + "ms");
                    std::this_thread::sleep_for(std::chrono::milliseconds(delay));
                }
            } catch (const std::exception& e) {
                LOG_ERROR("Retry", "Exception during attempt",
                          "attempt=" + std::to_string(attempt) + 
                          ",error=" + e.what());
                
                if (attempt < maxAttempts_) {
                    uint32_t delay = calculateDelay(attempt);
                    std::this_thread::sleep_for(std::chrono::milliseconds(delay));
                } else {
                    throw; // Re-throw on last attempt
                }
            }
        }
        
        LOG_ERROR("Retry", "All attempts failed",
                  "attempts=" + std::to_string(maxAttempts_));
        return false;
    }
    
    /**
     * Execute async operation with retry
     * @param operation Function to execute
     * @param onSuccess Callback on success
     * @param onFailure Callback on all attempts failed
     */
    template<typename Func, typename SuccessCallback, typename FailureCallback>
    void executeAsync(Func operation, 
                      SuccessCallback onSuccess, 
                      FailureCallback onFailure) {
        std::thread([=, this]() {
            if (execute(operation)) {
                onSuccess();
            } else {
                onFailure();
            }
        }).detach();
    }
    
    /**
     * Get number of attempts made in last execution
     */
    uint32_t getAttemptCount() const { 
        return attemptCount_; 
    }
    
    /**
     * Get maximum attempts
     */
    uint32_t getMaxAttempts() const {
        return maxAttempts_;
    }
    
    /**
     * Reset attempt counter
     */
    void reset() { 
        attemptCount_ = 0; 
    }
    
    /**
     * Set max attempts
     */
    void setMaxAttempts(uint32_t maxAttempts) {
        maxAttempts_ = maxAttempts;
    }
    
    /**
     * Set strategy
     */
    void setStrategy(BackoffStrategy strategy) {
        strategy_ = strategy;
    }

private:
    /**
     * Calculate delay based on strategy and attempt number
     */
    uint32_t calculateDelay(uint32_t attempt) const {
        uint32_t delay = 0;
        
        switch (strategy_) {
            case BackoffStrategy::FIXED:
                delay = initialDelayMs_;
                break;
                
            case BackoffStrategy::LINEAR:
                delay = initialDelayMs_ * attempt;
                break;
                
            case BackoffStrategy::EXPONENTIAL:
                delay = initialDelayMs_ * (1 << (attempt - 1)); // 2^(n-1)
                break;
        }
        
        // Cap at maximum delay
        return std::min(delay, maxDelayMs_);
    }
    
    uint32_t maxAttempts_;
    BackoffStrategy strategy_;
    uint32_t initialDelayMs_;
    uint32_t maxDelayMs_;
    uint32_t attemptCount_;
};

/**
 * Pre-configured retry policies
 */
namespace Policies {

/**
 * Default policy for CAN communication
 * 3 attempts, exponential backoff, 100ms initial
 */
inline RetryPolicy canDefault() {
    return RetryPolicy(3, BackoffStrategy::EXPONENTIAL, 100, 1000);
}

/**
 * Policy for security unlock
 * 1 retry only (BMW limits attempts)
 */
inline RetryPolicy securityUnlock() {
    return RetryPolicy(1, BackoffStrategy::FIXED, 500, 500);
}

/**
 * Policy for DTC read operations
 * 2 retries, linear backoff
 */
inline RetryPolicy dtcRead() {
    return RetryPolicy(2, BackoffStrategy::LINEAR, 200, 1000);
}

/**
 * Policy for flashing operations
 * 5 retries, exponential backoff (critical operation)
 */
inline RetryPolicy flashing() {
    return RetryPolicy(5, BackoffStrategy::EXPONENTIAL, 500, 10000);
}

} // namespace Policies

} // namespace Retry
