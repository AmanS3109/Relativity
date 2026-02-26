#pragma once
#include "constants.h"
#include <cmath>
#include <vector>
#include <array>

// =============================================================================
// Schwarzschild Geometry — General Relativity Core
// Geodesic integration for photon/particle trajectories in curved spacetime
// =============================================================================

namespace physics {

// State vector for geodesic integration: [t, r, theta, phi, dt/dlambda, dr/dlambda, dtheta/dlambda, dphi/dlambda]
using GeodesicState = std::array<double, 8>;

// A single point along a geodesic path (for rendering)
struct GeodesicPoint {
    double r, theta, phi;  // Spherical coordinates
    double x, y, z;        // Cartesian coordinates (for rendering)
    double proper_time;
    double redshift;
};

using GeodesicPath = std::vector<GeodesicPoint>;

class SchwarzschildMetric {
public:
    explicit SchwarzschildMetric(double mass_kg)
        : M_(mass_kg), rs_(schwarzschild_radius(mass_kg)) {}

    // Schwarzschild radius
    double rs() const { return rs_; }
    double mass() const { return M_; }

    // Metric component g_tt = -(1 - rs/r)
    double g_tt(double r) const {
        return -(1.0 - rs_ / r);
    }

    // Metric component g_rr = 1/(1 - rs/r)
    double g_rr(double r) const {
        return 1.0 / (1.0 - rs_ / r);
    }

    // Gravitational redshift factor: sqrt(1 - rs/r)
    double redshift_factor(double r) const {
        if (r <= rs_) return 0.0;
        return std::sqrt(1.0 - rs_ / r);
    }

    // Gravitational redshift z
    double redshift_z(double r_emit, double r_obs) const {
        return redshift_factor(r_obs) / redshift_factor(r_emit) - 1.0;
    }

    // Gravitational time dilation: dtau/dt = sqrt(1 - rs/r)
    double time_dilation(double r) const {
        return redshift_factor(r);
    }

    // Weak-field light deflection angle (valid for b >> rs)
    // delta_phi = 4GM/(c^2 * b) where b = impact parameter
    double weak_deflection(double impact_parameter) const {
        return 4.0 * G * M_ / (C * C * impact_parameter);
    }

    // =========================================================================
    // Geodesic Integration (RK4)
    // Integrates photon or massive particle paths through Schwarzschild spacetime
    // =========================================================================

    // Compute geodesic derivatives for RK4
    // Using effective potential approach in equatorial plane (theta = pi/2)
    // State: [t, r, phi, p_t, p_r, p_phi] (reduced to equatorial plane)
    struct EquatorialState {
        double t, r, phi;
        double pt, pr, pphi; // Conjugate momenta
    };

    // Equations of motion for equatorial geodesic
    // Returns derivatives [dt/dl, dr/dl, dphi/dl, dpt/dl, dpr/dl, dpphi/dl]
    EquatorialState geodesic_derivatives(const EquatorialState& s, bool is_photon) const {
        double r = s.r;
        if (r <= rs_ * 1.01) {
            // Inside or very near horizon — stop integration
            return {0, 0, 0, 0, 0, 0};
        }

        double f = 1.0 - rs_ / r;
        double r2 = r * r;

        EquatorialState deriv;
        // dt/dlambda = -p_t / f
        deriv.t = -s.pt / f;
        // dr/dlambda = f * p_r
        deriv.r = f * s.pr;
        // dphi/dlambda = p_phi / r^2
        deriv.phi = s.pphi / r2;

        // dp_t/dlambda = 0 (energy is conserved)
        deriv.pt = 0.0;
        // dp_r/dlambda
        deriv.pr = -(rs_ / (2.0 * r2)) * (s.pt * s.pt / (f * f))
                   + (rs_ / (2.0 * r2)) * s.pr * s.pr
                   + s.pphi * s.pphi / (r2 * r);
        // dp_phi/dlambda = 0 (angular momentum is conserved)
        deriv.pphi = 0.0;

        return deriv;
    }

    // RK4 step for equatorial geodesic
    EquatorialState rk4_step(const EquatorialState& s, double dl, bool is_photon) const {
        auto add = [](const EquatorialState& a, const EquatorialState& b, double scale) -> EquatorialState {
            return {
                a.t + b.t * scale, a.r + b.r * scale, a.phi + b.phi * scale,
                a.pt + b.pt * scale, a.pr + b.pr * scale, a.pphi + b.pphi * scale
            };
        };

        auto k1 = geodesic_derivatives(s, is_photon);
        auto s2 = add(s, k1, 0.5 * dl);
        auto k2 = geodesic_derivatives(s2, is_photon);
        auto s3 = add(s, k2, 0.5 * dl);
        auto k3 = geodesic_derivatives(s3, is_photon);
        auto s4 = add(s, k3, dl);
        auto k4 = geodesic_derivatives(s4, is_photon);

        return {
            s.t    + dl / 6.0 * (k1.t    + 2*k2.t    + 2*k3.t    + k4.t),
            s.r    + dl / 6.0 * (k1.r    + 2*k2.r    + 2*k3.r    + k4.r),
            s.phi  + dl / 6.0 * (k1.phi  + 2*k2.phi  + 2*k3.phi  + k4.phi),
            s.pt   + dl / 6.0 * (k1.pt   + 2*k2.pt   + 2*k3.pt   + k4.pt),
            s.pr   + dl / 6.0 * (k1.pr   + 2*k2.pr   + 2*k3.pr   + k4.pr),
            s.pphi + dl / 6.0 * (k1.pphi + 2*k2.pphi + 2*k3.pphi + k4.pphi)
        };
    }

    // Trace a photon geodesic from initial position
    // impact_parameter b: perpendicular distance from the center
    // Returns: vector of 3D points along the photon path
    GeodesicPath trace_photon(double r_start, double impact_parameter,
                               int max_steps = 5000, double step_size = 0.05) const {
        GeodesicPath path;
        path.reserve(max_steps);

        double b = impact_parameter;
        double r = r_start;
        double f = 1.0 - rs_ / r;

        // Initial conditions for photon from far away moving inward
        EquatorialState state;
        state.t = 0;
        state.r = r;
        state.phi = 0;
        state.pphi = b;           // Angular momentum = impact parameter (in geometric units)
        state.pt = -1.0;          // Energy = 1 (normalized)
        // p_r from null condition: g^{tt}pt^2 + g^{rr}pr^2 + g^{phiphi}pphi^2 = 0
        double pr2 = (1.0 / (f * f)) * state.pt * state.pt - state.pphi * state.pphi / (r * r);
        state.pr = -std::sqrt(std::max(0.0, pr2 / f));  // Negative = ingoing

        double rs_factor = rs_;
        for (int i = 0; i < max_steps; ++i) {
            // Record point
            GeodesicPoint pt;
            pt.r = state.r;
            pt.theta = PI / 2.0;
            pt.phi = state.phi;
            pt.x = static_cast<double>(state.r * std::cos(state.phi));
            pt.y = static_cast<double>(state.r * std::sin(state.phi));
            pt.z = 0.0;
            pt.proper_time = state.t;
            pt.redshift = (state.r > rs_factor * 1.01) ? redshift_z(state.r, r_start) : 1e10;
            path.push_back(pt);

            // Check termination
            if (state.r <= rs_factor * 1.01) break;    // Hit horizon
            if (state.r > r_start * 2.0) break;        // Escaped to infinity
            if (std::isnan(state.r)) break;

            // RK4 step
            state = rk4_step(state, step_size * rs_factor, true);
        }

        return path;
    }

    // Compute spacetime grid deformation at position (x, y)
    // Returns the "depth" of the curvature well for visualization
    double curvature_depth(double x, double y, double z = 0.0) const {
        double r = std::sqrt(x * x + y * y + z * z);
        if (r < rs_ * 1.5) r = rs_ * 1.5; // Clamp near horizon
        // Flamm's paraboloid: z = 2*sqrt(rs*(r - rs))
        // We invert it for a depression: depth = -2*sqrt(rs*(r-rs)) + constant
        double depth = -2.0 * std::sqrt(rs_ * (r - rs_));
        return depth;
    }

private:
    double M_;   // Mass in kg
    double rs_;  // Schwarzschild radius in meters
};

} // namespace physics
