#pragma once
#include "constants.h"
#include <cmath>
#include <array>

// =============================================================================
// Lorentz Transformations — Special Relativity
// =============================================================================

namespace physics {

class LorentzTransform {
public:
    // Lorentz factor γ = 1/√(1 - v²/c²)
    static double gamma(double v) {
        double beta = v / C;
        return 1.0 / std::sqrt(1.0 - beta * beta);
    }

    // Beta = v/c
    static double beta(double v) {
        return v / C;
    }

    // Time dilation: Δt' = γΔt (proper time → coordinate time)
    static double time_dilation(double delta_t_proper, double v) {
        return gamma(v) * delta_t_proper;
    }

    // Proper time elapsed for moving observer: Δτ = Δt/γ
    static double proper_time(double delta_t_coordinate, double v) {
        return delta_t_coordinate / gamma(v);
    }

    // Length contraction: L' = L₀/γ
    static double length_contraction(double L_proper, double v) {
        return L_proper / gamma(v);
    }

    // Relativistic velocity addition: u' = (u + v) / (1 + uv/c²)
    static double velocity_addition(double u, double v) {
        return (u + v) / (1.0 + u * v / (C * C));
    }

    // Relativistic kinetic energy: E_k = (γ - 1)mc²
    static double kinetic_energy(double mass, double v) {
        return (gamma(v) - 1.0) * mass * C * C;
    }

    // Total relativistic energy: E = γmc²
    static double total_energy(double mass, double v) {
        return gamma(v) * mass * C * C;
    }

    // Relativistic momentum: p = γmv
    static double momentum(double mass, double v) {
        return gamma(v) * mass * v;
    }

    // =========================================================================
    // 4-Vector Transformations
    // =========================================================================

    // Spacetime event (ct, x, y, z)
    using Event4 = std::array<double, 4>;

    // Lorentz boost along x-axis
    // Transforms (ct, x, y, z) from frame S to frame S' moving at velocity v along x
    static Event4 boost_x(const Event4& event, double v) {
        double g = gamma(v);
        double b = beta(v);
        return {
            g * (event[0] - b * event[1]),          // ct'
            g * (event[1] - b * event[0]),          // x'
            event[2],                                // y' (unchanged)
            event[3]                                 // z' (unchanged)
        };
    }

    // Inverse Lorentz boost along x-axis (from S' back to S)
    static Event4 inverse_boost_x(const Event4& event, double v) {
        return boost_x(event, -v);
    }

    // =========================================================================
    // Twin Paradox Computation
    // =========================================================================

    struct TwinParadoxResult {
        double earth_time;      // Time elapsed on Earth (s)
        double traveler_time;   // Time elapsed for traveler (s)
        double gamma_factor;    // Lorentz factor during travel
        double time_ratio;      // earth_time / traveler_time
        double distance;        // One-way distance (m)
        double velocity;        // Travel velocity (m/s)
    };

    // Compute twin paradox for a round trip at constant velocity
    // distance: one-way distance, velocity: constant cruise speed
    static TwinParadoxResult twin_paradox(double distance, double velocity) {
        TwinParadoxResult result;
        result.velocity = velocity;
        result.distance = distance;
        result.gamma_factor = gamma(velocity);

        // Coordinate time for round trip (Earth frame)
        result.earth_time = 2.0 * distance / velocity;

        // Proper time for traveler
        result.traveler_time = result.earth_time / result.gamma_factor;

        // Ratio
        result.time_ratio = result.earth_time / result.traveler_time;

        return result;
    }

    // Compute twin paradox with acceleration/deceleration phases
    // More realistic: accelerate at 'a' for half the trip, decelerate for other half
    static TwinParadoxResult twin_paradox_accelerated(double distance, double max_velocity, double acceleration) {
        TwinParadoxResult result;
        result.velocity = max_velocity;
        result.distance = distance;
        result.gamma_factor = gamma(max_velocity);

        // Time to accelerate to max_velocity
        double t_accel = max_velocity / acceleration;
        double d_accel = 0.5 * acceleration * t_accel * t_accel;

        double d_cruise = distance - 2.0 * d_accel; // Cruise distance (one way)
        if (d_cruise < 0) d_cruise = 0;

        double t_cruise = d_cruise / max_velocity;

        // Total coordinate time (round trip)
        result.earth_time = 2.0 * (2.0 * t_accel + t_cruise);

        // Approximate proper time (average gamma during acceleration)
        double avg_gamma = (1.0 + result.gamma_factor) / 2.0;
        double tau_accel = 2.0 * t_accel / avg_gamma;    // per half-trip
        double tau_cruise = t_cruise / result.gamma_factor;
        result.traveler_time = 2.0 * (tau_accel + tau_cruise);

        result.time_ratio = result.earth_time / result.traveler_time;

        return result;
    }
};

} // namespace physics
