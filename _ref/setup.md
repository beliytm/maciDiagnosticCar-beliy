#SETUP v1.0

##REQUIREMENTS
compiler: C++17 or later (GCC 9+, Clang 10+, MSVC 2019+)
build-system: CMake 3.16+
platform: Windows 10+, macOS 11+, Linux (Ubuntu 20.04+)

##BUILD-COMMANDS

###Windows (MSVC)
```bash
mkdir build && cd build
cmake -G "Visual Studio 16 2019" -A x64 ..
cmake --build . --config Release
```

###macOS/Linux
```bash
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make -j$(nproc)
```

##DEPENDENCIES
nlohmann-json: JSON parsing (header-only)
spdlog: logging (optional, can use built-in)
googletest: unit testing

##HARDWARE-SETUP
1. Install adapter drivers (ICOM, VXDIAG, BimCOM)
2. Connect adapter via USB/Ethernet
3. Configure config/adapters.json with device settings

##NOTES
- This file is in _ref/ folder
- GPT should NOT read this unless user explicitly asks
- For daily development, refer to docs/ folder
