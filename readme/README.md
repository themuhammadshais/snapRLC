# Snap RLC - SPICE Filter Designer

## Project Overview
**Snap RLC** is a professional-grade C++ application designed for analog filter synthesis. It calculates optimal component values (Resistors, Capacitors, Inductors) from standard E6/E24 series, providing ranked alternatives and circuit topology recommendations.

**Current Version:** Beta 5.0  
**Status:** Stable / Refactored / Rebranded

---

## Version History & Changelog

### Beta 5.0 (Current)
- **Save/Load Configurations**: Added a robust system to save named filter profiles to local `.srlc` files.
- **Profile Browser**: Introduced a dedicated tab for browsing, loading, and deleting saved configurations with detailed cards and timestamps.
- **Tabbed Interface**: Added a navigation bar below the title bar to switch between the Designer and Saved Profiles.
- **Persistence**: Profiles are stored in a local `profiles/` directory for portability.
- **UX Improvements**: Implemented toast notifications and confirmation modals for critical actions.

### Beta 4.5
- **Rebranding**: Officially renamed the software to **Snap RLC**.
- **New Executable**: Updated the main executable to `snapRLC.exe`.
- **Icon Integration**: Embedded the official application icon from `assets/icon.ico` directly into the binary.

### Beta 4.2
- **Codebase Refactoring**: Unified application state into a single `DesignState` structure; removed redundant global variables from `constants.cpp`.
- **Real-Time Band-Pass Sync**: Enabled dragging of the center frequency line in "Lower/Upper" Band-Pass mode with proportional slider updates.
- **Hidden Console**: Added `-mwindows` flag to ensure the program runs as a pure GUI application.
- **Resource Management**: Implemented OpenGL texture cleanup for all diagrams.
- **Math Engine Improvements**: Removed EIA codes for <10pF capacitors.

### Beta 4.0 - 4.1
- **Band-Pass Overhaul**: Improved Band-Pass calculation algorithms and support for logarithmic frequency sliders.
- **Visualization**: Integrated ImPlot for interactive frequency response plotting.

### Beta 2.0 - 3.0
- **Math Engine Fixes**: Resolved inconsistent calculation logic and improved component matching accuracy across all filter types.

### Beta 1.0
- **Major Milestone**: Transitioned from Console-only to a full Graphical User Interface (GUI) powered by Dear ImGui and OpenGL 3.0.

### Legacy Version (Pre-Beta)
- **Original CLI Release**: The foundation of the project, featuring an indigenous console-based SPICE simulator core.
- **Core Algorithm**:
    - **Ideal Value Calculation**: Uses precise filter equations (Butterworth approximations).
    - **Component Matching**: Scans standard E6/E24 series databases using a tiered search strategy (Strict → Expanded → Full Scan).
    - **Output**: Ranked component sets with error percentage reporting and connection instructions.

---

## Build and Run

### Prerequisites
- **Compiler**: GCC (MinGW-w64) or MSVC
- **Dependencies**: GLFW, OpenGL 3.0+

### Compilation (GCC/MinGW)
From the root directory:
```powershell
# 1. Compile resource file (for icon)
windres resource.rc -O coff -o resource.res

# 2. Compile application (Dynamic linking)
g++ main.cpp constants.cpp math_engine.cpp profile_store.cpp lib/mingw_fix.cpp lib/imgui/*.cpp lib/backends/imgui_impl_glfw.cpp lib/backends/imgui_impl_opengl3.cpp lib/implot/*.cpp resource.res -I./include -I./lib -I./lib/imgui -I./lib/backends -I./lib/implot -L./lib -lglfw3 -lopengl32 -lgdi32 -luser32 -lkernel32 -lshell32 -mwindows "-Wl,--allow-multiple-definition" -o snapRLC.exe

# 3. Strip binary (to reduce size)
strip snapRLC.exe
```

> [!NOTE]
> If compiling with MinGW and linking against the provided MSVC-compiled `glfw3.lib`, `lib/mingw_fix.cpp` is required to resolve security and CRT symbols (`__security_check_cookie`, `gmtime_s`, etc.).

### Execution
Run the generated executable:
```powershell
.\snapRLC.exe
```

---

## Features
- **Filter Support**: High-Pass, Low-Pass, and Series RLC Band-Pass filters.
- **Smart Databases**: E24 Resistors (10Ω - 1MΩ), E6 Capacitors (10pF - 10mF), and E6 Inductors (1μH - 100mH).
- **Application Profiles**: Tailored component recommendations for Audio (Low Noise), RF (Stable), and Power (High Wattage).
- **Interactive Plotting**: Real-time AC Analysis (Frequency Response) via ImPlot.
- **Topology Guides**: Visual diagrams and step-by-step instructions for physical implementation.

---

## Legacy Documentation (CLI Version)

### Purpose
In analog circuit design, manual filter calculations are tedious and error-prone. This application was built to bridge the gap between theoretical filter design and practical implementation by accounting for real-world component tolerances and availability.

### How It Works (Core Algorithm)
1. **Input**: Selection of filter type, frequency specs, application profile, and tolerance.
2. **Calculation**: 
    - HP/LP: `R = 1 / (2π × f_c × C)`
    - BP: `C = 1 / (4π² × f₀² × L)`, `R = BW × 2π × L`
3. **Matching**: Iterates through component arrays to find combinations within tolerance, ranked by cumulative error.

### Educational Value
The project serves as a practical demonstration of circuit theory application, algorithm design for component selection, and modular C++ programming.

---
*Built with passion for practical electronics design.*
