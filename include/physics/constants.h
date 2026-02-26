#pragma once
// =============================================================================
// Physical Constants for Relativity Simulations (SI Units)
// =============================================================================

namespace physics {

// Fundamental Constants
constexpr double C           = 299792458.0;          // Speed of light (m/s)
constexpr double G           = 6.67430e-11;          // Gravitational constant (m³/(kg·s²))
constexpr double PI          = 3.14159265358979323846;
constexpr double TWO_PI      = 2.0 * PI;

// Solar System
constexpr double M_SUN       = 1.98892e30;           // Solar mass (kg)
constexpr double R_SUN       = 6.9634e8;             // Solar radius (m)
constexpr double M_EARTH     = 5.9722e24;            // Earth mass (kg)
constexpr double R_EARTH     = 6378137.0;            // Earth equatorial radius (m)
constexpr double GM_EARTH    = 3.986004418e14;       // Earth gravitational parameter (m³/s²)
constexpr double GM_SUN      = 1.32712440018e20;     // Sun gravitational parameter (m³/s²)
constexpr double AU          = 1.495978707e11;       // Astronomical unit (m)

// Mercury orbital parameters
constexpr double MERCURY_SEMI_MAJOR = 5.790905e10;   // Semi-major axis (m)
constexpr double MERCURY_ECCENTRICITY = 0.20563;     // Orbital eccentricity
constexpr double MERCURY_PERIOD = 7.600521e6;        // Orbital period (s) ~87.969 days

// GPS Satellite parameters
constexpr double GPS_ALTITUDE = 20180000.0;          // Orbit altitude (m) ~20,180 km
constexpr double GPS_VELOCITY = 3874.0;              // Orbital velocity (m/s) ~3.87 km/s

// Schwarzschild
inline constexpr double schwarzschild_radius(double M) {
    return 2.0 * G * M / (C * C);
}

// Unit conversions
constexpr double SECONDS_PER_DAY     = 86400.0;
constexpr double SECONDS_PER_YEAR    = 365.25 * SECONDS_PER_DAY;
constexpr double ARCSEC_PER_RAD      = 206264.806247;
constexpr double DEG_PER_RAD         = 180.0 / PI;
constexpr double RAD_PER_DEG         = PI / 180.0;

// Simulation scale factors (for visualization - real distances are too large)
constexpr float  VIS_SCALE_SOLAR     = 1.0e-9f;      // Solar system → meters
constexpr float  VIS_SCALE_EARTH     = 1.0e-6f;      // Earth orbit → meters
constexpr float  VIS_SCALE_BH       = 1.0f;          // Black hole in Schwarzschild radii

} // namespace physics
