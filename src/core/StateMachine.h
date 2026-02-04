#pragma once

/**
 * StateMachine.h - Protocol state machine for BMW diagnostics
 * Manages diagnostic session states and transitions
 */

#include "../utils/Logger.h"

#include <string>
#include <map>
#include <vector>
#include <set>
#include <functional>
#include <mutex>

namespace Core {

/**
 * Diagnostic session states
 * BMW protocols are STRICTLY state-based
 */
enum class DiagnosticState {
    IDLE,                       // Initial state
    TESTER_PRESENT,             // Keeping session alive
    DIAGNOSTIC_SESSION,         // Extended diagnostic session active
    SECURITY_ACCESS_PENDING,    // Waiting for security seed/key
    SECURITY_ACCESS_GRANTED,    // Security unlocked
    READING_DTC,                // Reading diagnostic trouble codes
    CLEARING_DTC,               // Clearing DTCs
    READING_DATA,               // Reading live data
    CODING,                     // ECU coding in progress
    FLASHING,                   // ECU programming in progress
    ERROR_STATE                 // Error occurred, recovery needed
};

/**
 * Convert state to string for logging
 */
inline std::string stateToString(DiagnosticState state) {
    switch (state) {
        case DiagnosticState::IDLE: return "IDLE";
        case DiagnosticState::TESTER_PRESENT: return "TESTER_PRESENT";
        case DiagnosticState::DIAGNOSTIC_SESSION: return "DIAGNOSTIC_SESSION";
        case DiagnosticState::SECURITY_ACCESS_PENDING: return "SECURITY_ACCESS_PENDING";
        case DiagnosticState::SECURITY_ACCESS_GRANTED: return "SECURITY_ACCESS_GRANTED";
        case DiagnosticState::READING_DTC: return "READING_DTC";
        case DiagnosticState::CLEARING_DTC: return "CLEARING_DTC";
        case DiagnosticState::READING_DATA: return "READING_DATA";
        case DiagnosticState::CODING: return "CODING";
        case DiagnosticState::FLASHING: return "FLASHING";
        case DiagnosticState::ERROR_STATE: return "ERROR_STATE";
        default: return "UNKNOWN";
    }
}

/**
 * State machine callback type
 */
using StateCallback = std::function<void()>;

/**
 * StateMachine - Manages diagnostic protocol state transitions
 * Thread-safe implementation
 */
class StateMachine {
public:
    StateMachine() {
        initTransitionTable();
    }
    
    /**
     * Attempt state transition
     * @return true if transition allowed and completed
     */
    bool transitionTo(DiagnosticState newState) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        if (!canTransitionInternal(currentState_, newState)) {
            LOG_WARN("StateMachine", "Invalid transition | from=" + 
                     stateToString(currentState_) + ",to=" + stateToString(newState));
            return false;
        }
        
        // Call exit callback
        auto exitIt = exitCallbacks_.find(currentState_);
        if (exitIt != exitCallbacks_.end()) {
            exitIt->second();
        }
        
        DiagnosticState oldState = currentState_;
        currentState_ = newState;
        
        LOG_DEBUG("StateMachine", "State transition | from=" + 
                  stateToString(oldState) + ",to=" + stateToString(newState));
        
        // Call enter callback
        auto enterIt = enterCallbacks_.find(newState);
        if (enterIt != enterCallbacks_.end()) {
            enterIt->second();
        }
        
        return true;
    }
    
    /**
     * Get current state
     */
    DiagnosticState getCurrentState() const {
        std::lock_guard<std::mutex> lock(mutex_);
        return currentState_;
    }
    
    /**
     * Check if transition is allowed
     */
    bool canTransition(DiagnosticState from, DiagnosticState to) const {
        std::lock_guard<std::mutex> lock(mutex_);
        return canTransitionInternal(from, to);
    }
    
    /**
     * Get allowed transitions from current state
     */
    std::vector<DiagnosticState> getAllowedTransitions() const {
        std::lock_guard<std::mutex> lock(mutex_);
        
        auto it = transitionTable_.find(currentState_);
        if (it != transitionTable_.end()) {
            return std::vector<DiagnosticState>(it->second.begin(), it->second.end());
        }
        return {};
    }
    
    /**
     * Register callback for entering a state
     */
    void onEnterState(DiagnosticState state, StateCallback callback) {
        std::lock_guard<std::mutex> lock(mutex_);
        enterCallbacks_[state] = std::move(callback);
    }
    
    /**
     * Register callback for exiting a state
     */
    void onExitState(DiagnosticState state, StateCallback callback) {
        std::lock_guard<std::mutex> lock(mutex_);
        exitCallbacks_[state] = std::move(callback);
    }
    
    /**
     * Reset to initial state
     */
    void reset() {
        std::lock_guard<std::mutex> lock(mutex_);
        currentState_ = DiagnosticState::IDLE;
        LOG_INFO("StateMachine", "State machine reset to IDLE");
    }
    
    /**
     * Force transition to error state
     */
    void setError() {
        std::lock_guard<std::mutex> lock(mutex_);
        currentState_ = DiagnosticState::ERROR_STATE;
        LOG_ERROR("StateMachine", "Forced to ERROR_STATE", 
                  "previousState=" + stateToString(currentState_));
    }

private:
    bool canTransitionInternal(DiagnosticState from, DiagnosticState to) const {
        // TESTER_PRESENT can be sent from any state
        if (to == DiagnosticState::TESTER_PRESENT) {
            return from != DiagnosticState::IDLE && from != DiagnosticState::ERROR_STATE;
        }
        
        // ERROR_STATE -> IDLE (reset) is always allowed
        if (from == DiagnosticState::ERROR_STATE && to == DiagnosticState::IDLE) {
            return true;
        }
        
        auto it = transitionTable_.find(from);
        if (it == transitionTable_.end()) {
            return false;
        }
        
        return it->second.count(to) > 0;
    }
    
    /**
     * Initialize BMW-specific state transition rules
     */
    void initTransitionTable() {
        // IDLE -> DIAGNOSTIC_SESSION (via 0x10 0x03)
        transitionTable_[DiagnosticState::IDLE] = {
            DiagnosticState::DIAGNOSTIC_SESSION
        };
        
        // DIAGNOSTIC_SESSION -> SECURITY_ACCESS or reading operations
        transitionTable_[DiagnosticState::DIAGNOSTIC_SESSION] = {
            DiagnosticState::SECURITY_ACCESS_PENDING,
            DiagnosticState::READING_DTC,
            DiagnosticState::READING_DATA,
            DiagnosticState::IDLE,
            DiagnosticState::ERROR_STATE
        };
        
        // SECURITY_ACCESS_PENDING -> GRANTED or fail
        transitionTable_[DiagnosticState::SECURITY_ACCESS_PENDING] = {
            DiagnosticState::SECURITY_ACCESS_GRANTED,
            DiagnosticState::DIAGNOSTIC_SESSION,
            DiagnosticState::ERROR_STATE
        };
        
        // SECURITY_ACCESS_GRANTED -> privileged operations
        transitionTable_[DiagnosticState::SECURITY_ACCESS_GRANTED] = {
            DiagnosticState::CODING,
            DiagnosticState::FLASHING,
            DiagnosticState::CLEARING_DTC,
            DiagnosticState::READING_DATA,
            DiagnosticState::DIAGNOSTIC_SESSION,
            DiagnosticState::ERROR_STATE
        };
        
        // Reading operations -> back to session or error
        transitionTable_[DiagnosticState::READING_DTC] = {
            DiagnosticState::DIAGNOSTIC_SESSION,
            DiagnosticState::ERROR_STATE
        };
        
        transitionTable_[DiagnosticState::CLEARING_DTC] = {
            DiagnosticState::DIAGNOSTIC_SESSION,
            DiagnosticState::SECURITY_ACCESS_GRANTED,
            DiagnosticState::ERROR_STATE
        };
        
        transitionTable_[DiagnosticState::READING_DATA] = {
            DiagnosticState::DIAGNOSTIC_SESSION,
            DiagnosticState::SECURITY_ACCESS_GRANTED,
            DiagnosticState::ERROR_STATE
        };
        
        // Coding/Flashing -> back to security granted or session
        transitionTable_[DiagnosticState::CODING] = {
            DiagnosticState::SECURITY_ACCESS_GRANTED,
            DiagnosticState::DIAGNOSTIC_SESSION,
            DiagnosticState::ERROR_STATE
        };
        
        transitionTable_[DiagnosticState::FLASHING] = {
            DiagnosticState::SECURITY_ACCESS_GRANTED,
            DiagnosticState::DIAGNOSTIC_SESSION,
            DiagnosticState::ERROR_STATE
        };
        
        // TESTER_PRESENT -> back to previous state (handled separately)
        transitionTable_[DiagnosticState::TESTER_PRESENT] = {
            DiagnosticState::DIAGNOSTIC_SESSION,
            DiagnosticState::SECURITY_ACCESS_GRANTED,
            DiagnosticState::ERROR_STATE
        };
        
        // ERROR_STATE -> only IDLE
        transitionTable_[DiagnosticState::ERROR_STATE] = {
            DiagnosticState::IDLE
        };
    }
    
    mutable std::mutex mutex_;
    DiagnosticState currentState_ = DiagnosticState::IDLE;
    std::map<DiagnosticState, std::set<DiagnosticState>> transitionTable_;
    std::map<DiagnosticState, StateCallback> enterCallbacks_;
    std::map<DiagnosticState, StateCallback> exitCallbacks_;
};

} // namespace Core
