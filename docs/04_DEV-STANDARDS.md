#DEV-STANDARDS v1.0

##PRIORITY-MATRIX (CRITICAL)
12/10: Unified Logging System -> dev speed x10
11/10: Hardware Abstraction Layer (HAL) -> adapter swap = 5min
10/10: Protocol State Machine -> correct BMW protocol flow
9/10: ECU Definition Database -> scalability x50
9/10: Asynchronous Communication Core -> UI responsiveness
8/10: Configuration Management -> flexibility without recompile
8/10: Module Hot-Reload -> dev speed +300%
7/10: Automated Testing Framework -> zero bugs tolerance
7/10: Thread-Safe Queue System -> no race conditions
6/10: Error Recovery & Retry Logic -> CAN reliability

##REQ-001 LOGGING (12/10)
see: docs/01_GPT-LOGGER.md
format: [timestamp][LEVEL][MODULE][thread-id] message | context
macros: LOG_TRACE, LOG_DEBUG, LOG_INFO, LOG_WARN, LOG_ERROR, LOG_FATAL
CAN-specific: LOG_CAN_TX, LOG_CAN_RX

##REQ-002 HAL (11/10)
interface: src/hardware/IAdapter.h
implementations: ICOMAdapter, VXDIAGAdapter, BimCOMAdapter, MockAdapter
pattern: dependency injection, factory pattern

```cpp
class IAdapter {
public:
    virtual ~IAdapter() = default;
    virtual bool connect() = 0;
    virtual bool disconnect() = 0;
    virtual bool isConnected() const = 0;
    virtual bool send(const Frame& frame) = 0;
    virtual Response receive(uint32_t timeoutMs) = 0;
    virtual std::string getName() const = 0;
};
```

##REQ-003 STATE-MACHINE (10/10)
location: src/core/StateMachine.h
states: IDLE, TESTER_PRESENT, DIAGNOSTIC_SESSION, SECURITY_ACCESS_*, READING_*, CODING, FLASHING, ERROR_STATE
transitions: validated, logged

BMW-FLOW:
```
IDLE -> DIAGNOSTIC_SESSION (0x10 0x03)
DIAGNOSTIC_SESSION -> SECURITY_ACCESS_PENDING (0x27 0x01)
SECURITY_ACCESS_PENDING -> SECURITY_ACCESS_GRANTED (0x27 0x02)
SECURITY_ACCESS_GRANTED -> CODING | FLASHING | READING_*
ANY_STATE -> TESTER_PRESENT (periodic 0x3E 0x00)
ERROR_STATE -> IDLE (reset)
```

##REQ-004 ECU-DATABASE (9/10)
location: config/ecus.json, src/config/ECUDatabase.h
format: JSON
content: CAN IDs, protocols, security levels, capabilities

```json
{
  "DME": {
    "description": "Digital Motor Electronics",
    "canIdRequest": "0x7E0",
    "canIdResponse": "0x7E8",
    "protocols": ["KWP2000", "UDS"],
    "supportsCoding": true,
    "supportsFlashing": true,
    "securityLevel": "0x01",
    "diagnosticSession": "0x03",
    "testerPresentIntervalMs": 2000
  }
}
```

##REQ-005 ASYNC-CORE (9/10)
pattern: callbacks, futures, thread pool
UI-thread: NEVER block
flashing: progress callbacks

```cpp
void sendAsync(const Frame& frame,
               std::function<void(const Response&)> onSuccess,
               std::function<void(const std::string&)> onError,
               uint32_t timeoutMs = 1000);
```

##REQ-006 CONFIG-MANAGEMENT (8/10)
location: config/*.json, src/config/ConfigManager.h
content: timeouts, retries, protocol settings
pattern: load from JSON, runtime modification

##REQ-007 HOT-RELOAD (8/10)
pattern: plugin architecture (.dll/.so)
benefit: test changes without restart
API: loadPlugin, unloadPlugin, reloadPlugin

##REQ-008 TESTING (7/10)
framework: GoogleTest
pattern: TEST(Suite, Name) { Arrange; Act; Assert; }
mock: MockAdapter for hardware tests
coverage: minimum 80%

##REQ-009 THREAD-SAFE-QUEUE (7/10)
location: src/utils/ThreadSafeQueue.h
usage: CAN TX/RX queues
pattern: mutex + condition_variable

##REQ-010 RETRY-LOGIC (6/10)
location: src/utils/RetryPolicy.h
strategies: FIXED, LINEAR, EXPONENTIAL
CAN-specific: 3 retries default

##COMPLIANCE-CHECKLIST
□ All hardware access via IAdapter
□ All state changes logged
□ All protocol ops use StateMachine
□ All ECU params from database (no hardcode)
□ All long ops are async
□ All config in JSON (no magic numbers)
□ All modules support hot-reload
□ All components have unit tests
□ All CAN uses thread-safe queues
□ All network ops have retry logic

##REJECTION-REASONS
✗ Hardcoded CAN IDs or ECU parameters
✗ Blocking operations in UI thread
✗ Direct hardware access without HAL
✗ State transitions without StateMachine
✗ Missing error handling or logging
✗ Magic numbers instead of configuration
✗ Thread-unsafe shared data access
✗ std::cout/printf instead of LOG_*

##IMPLEMENTATION-ORDER
Week1: Logging + HAL
Week2: Async Core + Queue System
Week3: State Machine + ECU Database
Week4: Config + Hot-Reload + Testing
