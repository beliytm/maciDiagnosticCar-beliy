cmake_minimum_required(VERSION 3.16)
project(maciDiagnostic VERSION 1.0.0 LANGUAGES CXX OBJCXX)

# =============================================================================
# macOS ONLY
# =============================================================================

if(NOT APPLE)
    message(FATAL_ERROR "This project is macOS only")
endif()

# C++17 + Objective-C++
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OBJCXX_STANDARD 17)

# Build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# Compiler flags
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Wall -Wextra")
set(CMAKE_CXX_FLAGS_DEBUG "-g -O0 -DDEBUG")
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -DNDEBUG")

# Enable ARC (Automatic Reference Counting) for Objective-C++
set(CMAKE_OBJCXX_FLAGS "${CMAKE_OBJCXX_FLAGS} -fobjc-arc")

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# =============================================================================
# macOS Frameworks
# =============================================================================

find_library(COCOA_FRAMEWORK Cocoa REQUIRED)
find_library(FOUNDATION_FRAMEWORK Foundation REQUIRED)

# =============================================================================
# Main Application
# =============================================================================

add_executable(${PROJECT_NAME} MACOSX_BUNDLE
    src/main.mm
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    ${COCOA_FRAMEWORK}
    ${FOUNDATION_FRAMEWORK}
)

# Bundle settings
set_target_properties(${PROJECT_NAME} PROPERTIES
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_NAME "maciDiagnostic"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.diagnostic.maciDiagnostic"
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_SOURCE_DIR}/resources/Info.plist"
)

# =============================================================================
# Summary
# =============================================================================

message(STATUS "")
message(STATUS "=== maciDiagnostic (macOS) ===")
message(STATUS "  Version:    ${PROJECT_VERSION}")
message(STATUS "  Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "")
