# Relativity 3D Simulation Engine

**Relativity 3D Simulation Engine** is an interactive, physically accurate C++/OpenGL application designed to visually demonstrate and prove Einstein's theories of Special and General Relativity.

This engine does not use pre-calculated animations. It calculates relativistic effects in real-time, integrating geodesics through curved spacetime using 4th-order Runge-Kutta numerical methods and evaluating strict Lorentz transformations.

## Features & Simulations

The engine currently features four interactive, high-precision simulations:

### 1. 🛰️ GPS Time Drift (SR + GR)
Demonstrates why GPS satellites require relativity to function.
- Calculates velocity-based time dilation (Special Relativity) slowing the satellite clock down.
- Calculates gravitational time dilation (General Relativity) speeding the satellite clock up.
- Visually compares Earth-bound and satellite clocks, calculating the net drift (~38.7 microseconds/day) and the corresponding navigation position error if relativity were ignored.

### 2. 🕳️ Schwarzschild Black Hole Lensing (GR)
Demonstrates the bending of light by extreme gravity.
- Renders the Event Horizon of a customizable black hole.
- Visualizes the severe deformation of spacetime using a geometric grid derived from Flamm's paraboloid.
- Uses RK4 integration to trace multiple photon geodesics, showing light deflection and capture based on impact parameters.

### 3. 👯 Twin Paradox (SR)
Visualizes the famous thought experiment in Special Relativity.
- Shows a stationary twin on Earth and a traveling twin moving at relativistic speeds.
- Draws world-lines in a spacetime coordinate system.
- Calculates length contraction and time dilation, demonstrating that the traveling twin ages significantly less upon return.

### 4. ☿️ Mercury Perihelion Precession (GR)
Einstein's first major triumph for General Relativity.
- Numerically integrates both a classical Newtonian orbit and a GR-corrected orbit for Mercury around the Sun.
- Visually overlays the two orbits, highlighting the gradual precession of Mercury's perihelion.
- Dislpays the analytical GR precession value (~43 arcseconds per century) matching astronomical observations.

## Physics Validation Suite

The engine includes a built-in automated test suite to mathematically prove its numerical integration paths and formulas against known constants and analytical solutions. To run the suite:

```bash
./build/RelativitySim --validate
```
*Validates: GPS drift values, Schwarzschild radius formulation, Lorentz gamma factors, weak-field light deflection angles, Mercury precession rate, and Twin paradox time ratios.*

## Build Instructions

The engine is built in **C++17** and uses **CMake**. It automatically fetches all necessary dependencies (GLFW, GLAD, GLM, Dear ImGui) directly from their source repositories.

### Prerequisites

- A C++17 compatible compiler (GCC, Clang, or MSVC)
- CMake (3.20+)
- Git 

**Linux (Ubuntu/Debian) specifically requires X11/OpenGL dev packages:**
```bash
sudo apt-get install build-essential cmake git libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libxext-dev libgl-dev libglu1-mesa-dev libx11-dev pkg-config
```

### Compiling

1. Clone this repository or download the source code.
2. Open a terminal in the root directory of the project.
3. Configure and build:

```bash
# Configure the build system
cmake -B build -S .

# Compile the project using all available CPU cores
cmake --build build -j$(nproc)
```

### Running

```bash
# On Linux / macOS / WSL
./build/RelativitySim

# On Windows
.\build\Debug\RelativitySim.exe
```

## Controls

The UI provides interactive sliders to adjust real-time parameters like the speed of light, masses, velocities, and simulation speeds.

| Input | Action |
|-------|--------|
| `1`, `2`, `3`, `4` | Quick toggle between the 4 simulations |
| `P` | Pause / Unpause |
| **Left-Click + Drag** | Rotate the camera around the focus point |
| **Scroll Wheel** | Zoom In / Out |
| `W`, `A`, `S`, `D` | Move the camera freely (when the camera mode allows) |

## Project Structure

- `src/main.cpp` - Entry point, window setup, render loops, and UI.
- `include/physics/` - Core mathematical relativistic engines (`schwarzschild.h`, `lorentz.h`, `orbital_mechanics.h`, `gps_relativity.h`).
- `include/rendering/` - OpenGL wrappers, procedural mesh generation, shaders, and camera management.

## Future Plans

- CUDA/GPU acceleration for integrating thousands of simultaneous geodesics.
- Implementing the Kerr metric to simulate spinning black holes.
- Frame-dragging / Lense-Thirring effect demonstrations.

## License

This project is open-source and intended for educational and scientific demonstration.
