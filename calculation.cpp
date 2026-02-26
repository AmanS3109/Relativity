#include <iostream>
#include <cmath>
#include <iomanip>

// Constants in SI units
const double C = 299792458.0;        // Speed of light (m/s)
const double GM = 3.986004418e14;    // Earth's gravitational parameter
const double R_EARTH = 6378137.0;    // Earth's radius (m)

double calculate_gps_offset(double orbit_altitude, double velocity_ms) {
    double r_sat = R_EARTH + orbit_altitude;

    // 1. Special Relativity Effect (Time Dilation due to velocity)
    // Formula: -0.5 * (v^2 / c^2)
    double special_rel = -0.5 * std::pow(velocity_ms / C, 2);

    // 2. General Relativity Effect (Gravitational Potential)
    // Formula: (Phi_ground - Phi_sat) / c^2
    double pot_ground = -GM / R_EARTH;
    double pot_sat = -GM / r_sat;
    double general_rel = (pot_sat - pot_ground) / std::pow(C, 2);

    // Total fractional frequency offset
    return special_rel + general_rel;
}

int main() {
    double altitude = 20180000.0; // 20,180 km
    double velocity = 3874.0;     // ~3.87 km/s
    
    double offset_fraction = calculate_gps_offset(altitude, velocity);
    double daily_drift_seconds = offset_fraction * 86400.0; // Seconds in a day

    std::cout << std::fixed << std::setprecision(10);
    std::cout << "Fractional Offset: " << offset_fraction << "\n";
    std::cout << "Daily Time Drift: " << daily_drift_seconds * 1e6 << " microseconds/day\n";

    return 0;
}