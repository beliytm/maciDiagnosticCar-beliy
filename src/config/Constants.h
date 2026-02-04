#pragma once

/**
 * Constants.h - All magic numbers and configuration constants
 * NEVER use hardcoded values in code - always reference this file
 */

#include <cstdint>

namespace Config {

// =============================================================================
// Timing Constants (milliseconds)
// =============================================================================

namespace Timing {

// CAN Communication
constexpr uint32_t CAN_RESPONSE_TIMEOUT_MS = 100;
constexpr uint32_t CAN_EXTENDED_TIMEOUT_MS = 1000;
constexpr uint32_t CAN_FLASH_BLOCK_TIMEOUT_MS = 2000;

// ECU Boot/Init
constexpr uint32_t ECU_BOOT_TIMEOUT_MS = 5000;
constexpr uint32_t ECU_RESET_WAIT_MS = 3000;

// Security
constexpr uint32_t SECURITY_UNLOCK_TIMEOUT_MS = 500;
constexpr uint32_t SECURITY_DELAY_BETWEEN_ATTEMPTS_MS = 1000;

// Protocol
constexpr uint32_t TESTER_PRESENT_INTERVAL_MS = 2000;
constexpr uint32_t DIAGNOSTIC_SESSION_TIMEOUT_MS = 5000;
constexpr uint32_t P2_SERVER_MAX_MS = 50;
constexpr uint32_t P2_STAR_SERVER_MAX_MS = 5000;

// Flashing
constexpr uint32_t FLASH_ERASE_TIMEOUT_MS = 30000;
constexpr uint32_t FLASH_WRITE_TIMEOUT_MS = 2000;
constexpr uint32_t FLASH_VERIFY_TIMEOUT_MS = 5000;

} // namespace Timing

// =============================================================================
// Retry Constants
// =============================================================================

namespace Retry {

constexpr uint32_t CAN_SEND_MAX_RETRIES = 3;
constexpr uint32_t SECURITY_UNLOCK_MAX_RETRIES = 1; // BMW limits this!
constexpr uint32_t DTC_READ_MAX_RETRIES = 2;
constexpr uint32_t FLASH_BLOCK_MAX_RETRIES = 5;

} // namespace Retry

// =============================================================================
// CAN Constants
// =============================================================================

namespace CAN {

// Standard baud rates
constexpr uint32_t BAUD_125K = 125000;
constexpr uint32_t BAUD_250K = 250000;
constexpr uint32_t BAUD_500K = 500000;  // BMW default
constexpr uint32_t BAUD_1M = 1000000;

// Default CAN IDs
constexpr uint32_t FUNCTIONAL_REQUEST_ID = 0x7DF;  // Broadcast
constexpr uint32_t RESPONSE_OFFSET = 0x08;         // Response = Request + 0x08

// Frame sizes
constexpr uint32_t MAX_FRAME_SIZE = 8;
constexpr uint32_t MIN_FRAME_SIZE = 1;

} // namespace CAN

// =============================================================================
// UDS Service IDs (ISO 14229)
// =============================================================================

namespace UDS {

// Diagnostic Session Control
constexpr uint8_t SID_DIAGNOSTIC_SESSION_CONTROL = 0x10;
constexpr uint8_t SESSION_DEFAULT = 0x01;
constexpr uint8_t SESSION_PROGRAMMING = 0x02;
constexpr uint8_t SESSION_EXTENDED = 0x03;

// ECU Reset
constexpr uint8_t SID_ECU_RESET = 0x11;
constexpr uint8_t RESET_HARD = 0x01;
constexpr uint8_t RESET_KEY_OFF_ON = 0x02;
constexpr uint8_t RESET_SOFT = 0x03;

// Security Access
constexpr uint8_t SID_SECURITY_ACCESS = 0x27;
constexpr uint8_t SECURITY_REQUEST_SEED = 0x01;
constexpr uint8_t SECURITY_SEND_KEY = 0x02;
constexpr uint8_t SECURITY_LEVEL_READ = 0x01;
constexpr uint8_t SECURITY_LEVEL_WRITE = 0x03;
constexpr uint8_t SECURITY_LEVEL_FLASH = 0x11;

// Tester Present
constexpr uint8_t SID_TESTER_PRESENT = 0x3E;
constexpr uint8_t TESTER_PRESENT_NO_RESPONSE = 0x00;

// Read/Clear DTC
constexpr uint8_t SID_READ_DTC_INFO = 0x19;
constexpr uint8_t SID_CLEAR_DTC_INFO = 0x14;

// Read/Write Data
constexpr uint8_t SID_READ_DATA_BY_ID = 0x22;
constexpr uint8_t SID_WRITE_DATA_BY_ID = 0x2E;

// Programming
constexpr uint8_t SID_REQUEST_DOWNLOAD = 0x34;
constexpr uint8_t SID_REQUEST_UPLOAD = 0x35;
constexpr uint8_t SID_TRANSFER_DATA = 0x36;
constexpr uint8_t SID_REQUEST_TRANSFER_EXIT = 0x37;

// Routine Control
constexpr uint8_t SID_ROUTINE_CONTROL = 0x31;
constexpr uint8_t ROUTINE_START = 0x01;
constexpr uint8_t ROUTINE_STOP = 0x02;
constexpr uint8_t ROUTINE_REQUEST_RESULTS = 0x03;

// Positive/Negative Response
constexpr uint8_t POSITIVE_RESPONSE_OFFSET = 0x40;
constexpr uint8_t NEGATIVE_RESPONSE = 0x7F;

} // namespace UDS

// =============================================================================
// NRC (Negative Response Codes)
// =============================================================================

namespace NRC {

constexpr uint8_t GENERAL_REJECT = 0x10;
constexpr uint8_t SERVICE_NOT_SUPPORTED = 0x11;
constexpr uint8_t SUB_FUNCTION_NOT_SUPPORTED = 0x12;
constexpr uint8_t INCORRECT_MESSAGE_LENGTH = 0x13;
constexpr uint8_t RESPONSE_TOO_LONG = 0x14;
constexpr uint8_t BUSY_REPEAT_REQUEST = 0x21;
constexpr uint8_t CONDITIONS_NOT_CORRECT = 0x22;
constexpr uint8_t REQUEST_SEQUENCE_ERROR = 0x24;
constexpr uint8_t REQUEST_OUT_OF_RANGE = 0x31;
constexpr uint8_t SECURITY_ACCESS_DENIED = 0x33;
constexpr uint8_t INVALID_KEY = 0x35;
constexpr uint8_t EXCEEDED_NUMBER_OF_ATTEMPTS = 0x36;
constexpr uint8_t REQUIRED_TIME_DELAY_NOT_EXPIRED = 0x37;
constexpr uint8_t UPLOAD_DOWNLOAD_NOT_ACCEPTED = 0x70;
constexpr uint8_t TRANSFER_DATA_SUSPENDED = 0x71;
constexpr uint8_t GENERAL_PROGRAMMING_FAILURE = 0x72;
constexpr uint8_t WRONG_BLOCK_SEQUENCE_COUNTER = 0x73;
constexpr uint8_t RESPONSE_PENDING = 0x78;

} // namespace NRC

// =============================================================================
// Buffer Sizes
// =============================================================================

namespace Buffer {

constexpr size_t MAX_LOG_ENTRIES = 1000;
constexpr size_t MAX_FRAME_QUEUE_SIZE = 100;
constexpr size_t MAX_DTC_COUNT = 500;
constexpr size_t FLASH_BLOCK_SIZE = 4096;

} // namespace Buffer

} // namespace Config
