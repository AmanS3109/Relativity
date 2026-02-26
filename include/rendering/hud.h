#pragma once

// =============================================================================
// Dear ImGui HUD Overlay — Simulation Controls & Physics Display
// Inline header providing all HUD rendering functions
// =============================================================================

// Forward declarations for ImGui (we include the actual headers in main.cpp)
// These functions are called from main.cpp after ImGui has been set up

namespace rendering {

// Simulation types
enum class SimulationType {
    GPS_TIME_DRIFT,
    BLACK_HOLE,
    TWIN_PARADOX,
    MERCURY_PRECESSION
};

inline const char* simName(SimulationType type) {
    switch (type) {
        case SimulationType::GPS_TIME_DRIFT:     return "GPS Satellite Time Drift";
        case SimulationType::BLACK_HOLE:         return "Schwarzschild Black Hole";
        case SimulationType::TWIN_PARADOX:       return "Twin Paradox";
        case SimulationType::MERCURY_PRECESSION: return "Mercury Perihelion Precession";
    }
    return "Unknown";
}

// Shared simulation parameters
struct SimParams {
    SimulationType activeSimulation = SimulationType::GPS_TIME_DRIFT;
    float simSpeed = 1.0f;
    float simTime  = 0.0f;
    bool  paused   = false;
    bool  showGrid = true;
    bool  showAxes = false;
    bool  wireframe = false;

    // GPS params
    float gpsAltitude   = 20180.0f;   // km
    float gpsVelocity   = 3.874f;     // km/s

    // Black hole params
    float bhMass        = 10.0f;      // Solar masses
    float bhImpactParam = 5.0f;       // In units of Schwarzschild radius

    // Twin paradox params
    float twinVelocity  = 0.6f;       // As fraction of c
    float twinDistance   = 4.0f;       // Light-years

    // Mercury params
    int   mercuryOrbits  = 10;
    float mercuryZoom    = 1.0f;

    // Display
    bool  showEquations  = true;
};

} // namespace rendering
