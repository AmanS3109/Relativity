#pragma once
#include "constants.h"
#include <cmath>

// =============================================================================
// GPS Relativistic Time Drift Calculator
// Refactored from original calculation.cpp
// Demonstrates both Special and General Relativity effects simultaneously
// =============================================================================

namespace physics {

struct GPSResult {
    double special_rel_fraction;   // SR fractional offset (negative = clock runs slow)
    double general_rel_fraction;   // GR fractional offset (positive = clock runs fast)
    double total_fraction;         // Net fractional offset
    double daily_drift_us;         // Daily drift in microseconds
    double sr_daily_us;            // SR component daily drift (μs)
    double gr_daily_us;            // GR component daily drift (μs)
    double orbit_radius;           // Satellite orbital radius (m)
    double altitude;               // Altitude above Earth (m)
    double velocity;               // Orbital velocity (m/s)
};

class GPSRelativity {
public:
    // Calculate GPS relativistic time offset for given orbit parameters
    static GPSResult calculate(double altitude_m, double velocity_ms) {
        GPSResult result;
        result.altitude = altitude_m;
        result.velocity = velocity_ms;
        result.orbit_radius = R_EARTH + altitude_m;

        // Special Relativity: time dilation due to satellite velocity
        // The satellite clock runs SLOWER by this fraction
        // Δf/f = -½(v/c)²  (to first order in v²/c²)
        result.special_rel_fraction = -0.5 * std::pow(velocity_ms / C, 2);

        // General Relativity: gravitational time dilation
        // The satellite experiences LESS gravity → clock runs FASTER
        // Δf/f = (Φ_sat - Φ_ground) / c²
        // where Φ = -GM/r is the gravitational potential
        double phi_ground = -GM_EARTH / R_EARTH;
        double phi_sat = -GM_EARTH / result.orbit_radius;
        result.general_rel_fraction = (phi_sat - phi_ground) / (C * C);

        // Net effect
        result.total_fraction = result.special_rel_fraction + result.general_rel_fraction;

        // Convert to daily drift in microseconds
        result.sr_daily_us = result.special_rel_fraction * SECONDS_PER_DAY * 1e6;
        result.gr_daily_us = result.general_rel_fraction * SECONDS_PER_DAY * 1e6;
        result.daily_drift_us = result.total_fraction * SECONDS_PER_DAY * 1e6;

        return result;
    }

    // Calculate for standard GPS orbit
    static GPSResult calculate_standard() {
        return calculate(GPS_ALTITUDE, GPS_VELOCITY);
    }

    // Calculate position error if relativistic corrections were NOT applied
    // After time_seconds, the position error in meters
    static double position_error(double time_seconds, const GPSResult& gps) {
        double time_error = gps.total_fraction * time_seconds;
        return C * std::abs(time_error); // c × Δt = distance error
    }

    // Accumulated time drift at simulation time t (seconds)
    // Returns drift in seconds
    static double accumulated_drift(double t, const GPSResult& gps) {
        return gps.total_fraction * t;
    }
};

} // namespace physics
