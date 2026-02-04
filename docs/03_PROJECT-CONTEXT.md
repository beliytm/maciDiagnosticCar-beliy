#PROJECT-CONTEXT v1.0

##OVERVIEW
project=OEM-level BMW diagnostic software
series=E, F, G
level=dealer-grade professional
name=maciDiagnostic

##TECH-STACK

###CORE
language=C++17
role=system engine, ECU communication, protocol implementation
build=CMake 3.16+
compilers: GCC 9+, Clang 10+, MSVC 2019+

###LOW-LEVEL-COMMUNICATION
protocols: CAN, K-Line, DoIP(Automotive-Ethernet), J2534

###HARDWARE-INTERFACES
devices: BMW-ICOM, BMW-ICOM-Next(A2+B+C), VXDIAG-VCX-SE, BimCOM
abstraction: HAL (Hardware Abstraction Layer)
pattern: all adapters implement IAdapter interface

###UI-CONTROL-LAYER
languages: Java, Kotlin
role: user-interface, scenario-control, module-orchestration
connection=JNI, sockets, pipes to C++ core

##SYSTEM-CHARACTERISTICS
type=dealer-grade diagnostic platform
communication=direct ECU access
protocols=OEM and semi-OEM BMW

###FEATURES
DTC: read, clear diagnostic trouble codes
live-data: real-time ECU monitoring
actuator-tests: active component testing
ECU-coding: configuration programming
ECU-flashing: firmware update, programming

##ARCHITECTURE

###MODULARITY
type=fully modular system
plugin-model=dynamic loading (.dll, .so)
architecture-docs=docs/ folder

###LAYERS
1.transport: CAN, K-Line, DoIP, J2534 (hardware/)
2.protocol: OEM BMW diagnostic protocols (protocol/)
3.ECU-abstraction: unified ECU interface (core/)
4.brand-layer: BMW-specific logic (config/ecus.json)
5.functional-plugins: DTC, coding, flashing, live-data (modules/)

###SEPARATION
transport <-> protocol <-> ECU <-> brand <-> plugins
each-layer=independent, replaceable, testable

##TECH-LIMITATIONS
NOT-USED: Python, JavaScript, Node.js, C# (as core)
NOT-APPROACH: consumer-level, simplified solutions
ONLY: OEM-oriented professional diagnostic context

##CONTEXT-RULES
all-requests=interpreted within BMW OEM diagnostic technology
all-answers=professional dealer-grade level
all-solutions=C++ core + Java/Kotlin UI architecture

##INTEGRATION
C++-core <-> JNI/sockets/pipes <-> Java/Kotlin-UI
data-flow: UI -> orchestration -> C++-modules -> hardware -> ECU

##BMW-SPECIFICS
###SERIES-SUPPORT
E-series: E60, E65, E70, E90 (older, KWP2000, DS2)
F-series: F01, F10, F30 (UDS primary)
G-series: G20, G30 (latest, DoIP support)

###PROTOCOLS
UDS: ISO-14229 (modern F/G series primary)
KWP2000: ISO-14230 (E-series, some F)
DS2: BMW proprietary (older systems)
TP2.0: Transport Protocol

###SECURITY
seed-key: ECU-specific algorithms
levels: 0x01 (read), 0x03 (write), 0x11 (flash)
timing: strict requirements

###CAN-IDS
functional: 0x7DF (broadcast)
physical: ECU-specific (0x7E0-0x7EF typical)
response: request + 0x08 (0x7E8 for 0x7E0)

##NOTES
architecture-files=exist in docs/
modularity-files=exist in docs/
this-file=project context only
