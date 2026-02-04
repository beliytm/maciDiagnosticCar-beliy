#GPT-RULES v1.0 BMW-DIAG-CPP

##STRUCT
src/core=main-logic(HAL,Protocol,Registry,Logger)
src/modules=independent-plugins(DTC,Coding,Flashing,LiveData)
src/shared=common-types,interfaces
src/config=settings,ECU-database
src/utils=helpers
tests/unit=unit-tests
tests/integration=integration-tests
docs=documentation
logs=gpt-optimized-logs
_ref=reference-only(GPT-no-read)

##NAMING
class/struct=PascalCase
  YES: ECUDatabase, FrameParser, StateMachine
  NO: ecuDatabase, frame_parser
func/method=camelCase
  YES: sendFrame, parseResponse, calculateChecksum
  NO: SendFrame, parse_response
bool=is/has/should/can+camelCase
  YES: isConnected, hasResponse, shouldRetry, canFlash
  NO: connected, response, retry
const/define=UPPER_SNAKE_CASE
  YES: MAX_RETRY_COUNT, CAN_TIMEOUT_MS, DEFAULT_BAUD_RATE
  NO: maxRetryCount, canTimeoutMs
var/member=camelCase
  YES: frameCount, responseBuffer
  NO: FrameCount, response_buffer
private-member=camelCase+underscore-suffix
  YES: adapter_, currentState_, config_
namespace=PascalCase
  YES: Hardware, Protocol, Logging
enum-values=UPPER_SNAKE_CASE
  YES: IDLE, DIAGNOSTIC_SESSION, SECURITY_ACCESS_GRANTED
file-naming=PascalCase.cpp/.h
  YES: StateMachine.cpp, ECUDatabase.h
  NO: state_machine.cpp, ecu-database.h

##FUNC (CRITICAL)
max-lines=50
max-params=4
if-params>4=use-struct
1-func=1-task
name=describes-action

GOOD-EXAMPLE:
```cpp
bool sendFrame(const Frame& frame) {
    if (!isConnected()) {
        return false;
    }
    return adapter_->send(frame);
}

struct SendOptions {
    uint32_t timeoutMs;
    uint32_t retryCount;
    bool waitForResponse;
};

Response sendWithOptions(const Frame& frame, const SendOptions& options) {
    // clear, single responsibility
}
```

BAD-EXAMPLE:
```cpp
int proc(int a, int b, int c, int d, int e, int f, int g) {
    // 200 lines
    // does 10 things
    // no error handling
    // magic numbers
}
```

##ERR (CRITICAL)
PATTERN: try + catch + LOG_ERROR + throw/return
NEVER: empty catch, std::cout for errors, swallow exceptions

GOOD-EXAMPLE:
```cpp
#include "utils/Logger.h"

Response fetchECUData(const std::string& ecuName) {
    try {
        auto ecu = database_->getECU(ecuName);
        return adapter_->query(ecu.requestId);
    } catch (const std::exception& e) {
        LOG_ERROR("ECU", "fetchECUData failed", 
                  "ecuName=" + ecuName + ",error=" + e.what());
        throw;
    }
}
```

BAD-EXAMPLES:
```cpp
// BAD: empty catch
try { send(); } catch(...) { }

// BAD: cout instead of logger
try { send(); } catch(const std::exception& e) { std::cout << e.what(); }

// BAD: no context
try { send(); } catch(const std::exception& e) { throw; }

// BAD: swallow exception
try { send(); } catch(const std::exception& e) { return {}; }
```

##LOG-FORMAT (CRITICAL)
OUTPUT: [timestamp][LEVEL][MODULE][thread-id] message | context
FUNCTION: LOG_ERROR(module, message, context), LOG_INFO, LOG_DEBUG, LOG_TRACE

EXAMPLE-OUTPUT:
```
[2026-02-01 14:23:45.123][ERROR][CAN][T-1234] Send failed | frame.id=0x7E0,timeout=100ms
[2026-02-01 14:23:45.124][TRACE][CAN][T-1234] TX: 0x7E0 [8] 02 01 00 00 00 00 00 00
```

WHY-THIS-FORMAT:
- timestamp -> WHEN
- LEVEL -> severity
- MODULE -> WHERE (CAN, ECU, Protocol)
- thread-id -> WHICH thread
- message -> WHAT
- context -> WHY (variable values)

##CONST (CRITICAL)
extract-all-magic-numbers-to-constants
location: src/config/Constants.h or relevant header

YES:
```cpp
constexpr uint32_t CAN_TIMEOUT_MS = 100;
constexpr uint32_t MAX_RETRY_COUNT = 3;
constexpr uint32_t TESTER_PRESENT_INTERVAL_MS = 2000;

if (attempts > MAX_RETRY_COUNT) { retry(); }
```

NO:
```cpp
if (attempts > 3) { retry(); }
setTimeout(100);
```

##COMMENTS
write-WHY-not-WHAT
YES: // BMW requires 2s interval to keep session alive
NO: // send tester present
DELETE: all commented-out code (use git history)

##DOCS
create-file-not-chat
if-content>50-lines=must-be-file
structure: docs/00_GPT-RULES.md, 01_GPT-LOGGER.md, etc
prefix-number=read-priority

##HEADERS (C++ specific)
```cpp
#pragma once  // or include guards

// System headers first
#include <string>
#include <vector>
#include <memory>

// Third-party headers
#include <nlohmann/json.hpp>

// Project headers (relative)
#include "core/Base.h"
#include "utils/Logger.h"
```

##MEMORY (CRITICAL)
ownership: std::unique_ptr (single owner)
shared: std::shared_ptr (multiple owners)
observer: raw pointer or std::weak_ptr
NEVER: new/delete directly, raw owning pointers

YES:
```cpp
auto adapter = std::make_unique<ICOMAdapter>();
std::shared_ptr<IAdapter> sharedAdapter = AdapterFactory::create("ICOM");
```

NO:
```cpp
IAdapter* adapter = new ICOMAdapter();
delete adapter;
```

##INTERFACE-DESIGN
abstract-base=pure-virtual-destructor
```cpp
class IAdapter {
public:
    virtual ~IAdapter() = default;
    virtual bool connect() = 0;
    virtual bool send(const Frame& frame) = 0;
};
```

##FORBIDDEN
std::cout/cerr -> LOG_* macros
printf -> LOG_* macros
new/delete -> smart pointers
C-style casts -> static_cast, dynamic_cast
#define for constants -> constexpr
global variables -> singleton or DI
magic numbers -> named constants
empty catch blocks -> log + rethrow
blocking UI thread -> async operations

##REQUIRED
LOG_ERROR for all errors with context
RAII for resource management
smart pointers for ownership
constexpr/const for immutable values
try-catch-log-throw pattern
interface segregation (small interfaces)

##TEST
pattern: TEST(Suite, Name) { Arrange; Act; Assert; }
coverage: minimum 80%
mock: MockAdapter for hardware tests

##PRIORITY
1.safety(memory,threads) > 2.correctness > 3.readability > 4.performance

##BMW-SPECIFIC
protocols: UDS(ISO-14229), KWP2000, DS2
security: seed-key algorithms per ECU
timing: strict (TesterPresent every 2s)
CAN-IDs: from ECU database, NEVER hardcode

##GPT-EXEC
1.read 00_GPT-RULES.md
2.read 01_GPT-LOGGER.md
3.read 02_GPT-MODULAR.md
4.read 03_PROJECT-CONTEXT.md
5.read 04_DEV-STANDARDS.md
6.follow all rules
7.use LOG_* macros - NEVER cout/printf
8.validate data before use
9.modular code
IF-conflict=ASK user
