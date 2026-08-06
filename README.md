# Color Triggerbot

A high-performance, low-latency Color Triggerbot written in C++17 utilizing DirectX 11 DXGI Desktop Duplication API for hardware-accelerated screen capture and Dear ImGui for a real-time configuration overlay.

---

## Features

- **DXGI Desktop Duplication**: Hardware-accelerated ROI (Region of Interest) screen capture delivering microsecond-level latency.
- **SIMD-Optimized Color Detection**: High-speed circular FOV scanning targeting custom color thresholds.
- **Interactive ImGui Overlay**: Real-time control interface to customize target colors, FOV size, reaction delays, tolerances, and hotkeys.
- **Visual Target Feedback**: Dynamic visual indicator overlay showing real-time detection status and performance metrics.
- **Standalone Binary**: Prebuilt `-static` linked executable ready to run out of the box without needing extra dependencies.

---

## Quick Start (Prebuilt Executable)

If you just want to run the application immediately without building:

1. Download or clone this repository.
2. Navigate to the `bin/` directory.
3. Run **`ColorTriggerbot.exe`** (or execute [build_and_run.bat](file:///c:/Users/ixubux/github/color-trigger/build_and_run.bat)).

---

## Building from Source

### Prerequisites

To build Color Triggerbot from source, ensure you have:
- **C++ Compiler**: GCC (MinGW-w64) or Microsoft Visual C++ (MSVC) with C++17 support.
- **CMake**: Version 3.15 or higher.
- **Windows SDK**: Includes DirectX 11 headers/libraries (`d3d11`, `dxgi`, `d3dcompiler`, `dwmapi`, `gdi32`, `user32`).

### Quick One-Click Build & Run

Run the included automated batch script:
```cmd
build_and_run.bat
```
This script will build the project in `Release` mode using CMake and immediately launch the executable.

---

### Manual Build Instructions

#### 1. Build with MinGW (GCC)

```bash
# Generate build files
cmake -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release

# Compile release binary
cmake --build build --config Release
```

The compiled binary will be generated at `build/ColorTriggerbot.exe`.

---

#### 2. Build with Visual Studio (MSVC)

```cmd
# Generate Visual Studio solution
cmake -B build -G "Visual Studio 17 2022" -A x64

# Compile Release configuration
cmake --build build --config Release
```

The binary will be located at `build/Release/ColorTriggerbot.exe`.

---

## Project Structure

```
color-trigger/
├── bin/
│   └── ColorTriggerbot.exe    # Prebuilt standalone binary
├── src/
│   ├── main.cpp                # High-priority detection thread & main loop
│   ├── color_detector.cpp/h    # High-speed ROI color detection
│   ├── dxgi_capture.cpp/h      # DXGI Desktop Duplication capture engine
│   ├── gui_overlay.cpp/h       # ImGui Direct3D 11 UI rendering
│   ├── input_fire.cpp/h        # Triggerbot state machine & input simulator
│   └── config.cpp/h            # Global thread-safe configuration
├── third_party/
│   └── imgui/                  # Dear ImGui library
├── build_and_run.bat           # Automated build & launch script
├── CMakeLists.txt              # CMake build configuration
└── README.md                   # Project documentation
```

---

## License

This project is provided for educational and research purposes.
