#pragma once

/**
 * ThreadSafeQueue.h - Thread-safe queue for multithreaded communication
 * Priority: HIGH (7/10)
 * 
 * Usage: CAN TX/RX queues, async operation results
 */

#include <queue>
#include <mutex>
#include <condition_variable>
#include <chrono>
#include <optional>

namespace Threading {

/**
 * ThreadSafeQueue - Lock-based thread-safe queue
 * 
 * Thread-safe for multiple producers and consumers.
 * Uses mutex + condition_variable for synchronization.
 */
template<typename T>
class ThreadSafeQueue {
public:
    ThreadSafeQueue() = default;
    
    // Prevent copying
    ThreadSafeQueue(const ThreadSafeQueue&) = delete;
    ThreadSafeQueue& operator=(const ThreadSafeQueue&) = delete;
    
    /**
     * Push item to queue (copy)
     */
    void push(const T& item) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            queue_.push(item);
        }
        cv_.notify_one();
    }
    
    /**
     * Push item to queue (move)
     */
    void push(T&& item) {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            queue_.push(std::move(item));
        }
        cv_.notify_one();
    }
    
    /**
     * Pop item from queue (blocking)
     * Blocks until an item is available
     */
    T pop() {
        std::unique_lock<std::mutex> lock(mutex_);
        cv_.wait(lock, [this] { return !queue_.empty(); });
        
        T item = std::move(queue_.front());
        queue_.pop();
        return item;
    }
    
    /**
     * Try to pop item with timeout
     * @param item Output parameter for the item
     * @param timeoutMs Timeout in milliseconds (0 = non-blocking)
     * @return true if item was popped, false on timeout
     */
    bool tryPop(T& item, uint32_t timeoutMs = 0) {
        std::unique_lock<std::mutex> lock(mutex_);
        
        if (timeoutMs == 0) {
            // Non-blocking
            if (queue_.empty()) {
                return false;
            }
        } else {
            // Wait with timeout
            if (!cv_.wait_for(lock, std::chrono::milliseconds(timeoutMs),
                             [this] { return !queue_.empty(); })) {
                return false;
            }
        }
        
        item = std::move(queue_.front());
        queue_.pop();
        return true;
    }
    
    /**
     * Try to pop item (C++17 optional style)
     * @param timeoutMs Timeout in milliseconds (0 = non-blocking)
     * @return Optional containing item or empty on timeout
     */
    std::optional<T> tryPop(uint32_t timeoutMs = 0) {
        T item;
        if (tryPop(item, timeoutMs)) {
            return item;
        }
        return std::nullopt;
    }
    
    /**
     * Check if queue is empty
     */
    bool empty() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.empty();
    }
    
    /**
     * Get queue size
     */
    size_t size() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return queue_.size();
    }
    
    /**
     * Clear all items from queue
     */
    void clear() {
        std::lock_guard<std::mutex> lock(mutex_);
        while (!queue_.empty()) {
            queue_.pop();
        }
    }

private:
    mutable std::mutex mutex_;
    std::condition_variable cv_;
    std::queue<T> queue_;
};

} // namespace Threading
