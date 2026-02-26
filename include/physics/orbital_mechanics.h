#pragma once
#include "constants.h"
#include <cmath>
#include <vector>
#include <array>

// =============================================================================
// Orbital Mechanics with GR Corrections
// Mercury perihelion precession & Keplerian orbit integration
// =============================================================================

namespace physics {

struct OrbitalPoint {
    double x, y;       // Position in orbital plane (m)
    double r;          // Radial distance (m)
    double theta;      // True anomaly (rad)
    double vr, vt;     // Radial and tangential velocity (m/s)
    double time;       // Elapsed time (s)
};

struct PrecessionResult {
    double precession_per_orbit_rad;      // GR precession per orbit (radians)
    double precession_per_orbit_arcsec;   // GR precession per orbit (arcseconds)
    double precession_per_century_arcsec; // GR precession per century (arcseconds)
    double orbits_per_century;            // Number of orbits per century
};

class OrbitalMechanics {
public:
    // =========================================================================
    // GR Perihelion Precession
    // =========================================================================

    // Analytical GR precession rate
    // Δω = 6πGM / (a(1-e²)c²)  per orbit
    static PrecessionResult mercury_precession() {
        return precession(GM_SUN, MERCURY_SEMI_MAJOR, MERCURY_ECCENTRICITY, MERCURY_PERIOD);
    }

    static PrecessionResult precession(double GM, double semi_major,
                                        double eccentricity, double period) {
        PrecessionResult result;
        double a = semi_major;
        double e = eccentricity;

        // GR precession per orbit
        result.precession_per_orbit_rad = 6.0 * PI * GM /
            (a * (1.0 - e * e) * C * C);

        result.precession_per_orbit_arcsec = result.precession_per_orbit_rad * ARCSEC_PER_RAD;

        // Orbits per century
        double century_seconds = 100.0 * SECONDS_PER_YEAR;
        result.orbits_per_century = century_seconds / period;

        result.precession_per_century_arcsec =
            result.precession_per_orbit_arcsec * result.orbits_per_century;

        return result;
    }

    // =========================================================================
    // Orbit Integration — Newtonian + GR correction
    // =========================================================================

    // State: [r, theta, dr/dt, dtheta/dt]
    using OrbitalState = std::array<double, 4>;

    // Derivatives for Newtonian orbit
    static OrbitalState newtonian_derivatives(const OrbitalState& s, double GM) {
        double r = s[0], theta = s[1], vr = s[2], omega = s[3];
        double L = r * r * omega; // Specific angular momentum

        OrbitalState deriv;
        deriv[0] = vr;                              // dr/dt
        deriv[1] = omega;                            // dθ/dt
        deriv[2] = -GM / (r * r) + L * L / (r * r * r);  // d²r/dt²
        deriv[3] = -2.0 * vr * omega / r;           // d²θ/dt² (angular momentum conservation)
        return deriv;
    }

    // Derivatives with GR correction (post-Newtonian)
    // Adds the term: 3GM L² / (c² r⁴) to radial acceleration
    static OrbitalState gr_derivatives(const OrbitalState& s, double GM) {
        double r = s[0], theta = s[1], vr = s[2], omega = s[3];
        double L = r * r * omega;

        OrbitalState deriv;
        deriv[0] = vr;
        deriv[1] = omega;
        // Newtonian + GR correction
        deriv[2] = -GM / (r * r) + L * L / (r * r * r)
                   + 3.0 * GM * L * L / (C * C * r * r * r * r);  // GR term
        deriv[3] = -2.0 * vr * omega / r;
        return deriv;
    }

    // RK4 integration step
    static OrbitalState rk4_step(const OrbitalState& s, double dt, double GM, bool use_gr) {
        auto derivs = use_gr ? gr_derivatives(s, GM) : newtonian_derivatives(s, GM);
        auto add = [](const OrbitalState& a, const OrbitalState& k, double h) -> OrbitalState {
            return {a[0]+k[0]*h, a[1]+k[1]*h, a[2]+k[2]*h, a[3]+k[3]*h};
        };

        auto k1 = derivs;
        auto s2 = add(s, k1, 0.5 * dt);
        auto k2 = use_gr ? gr_derivatives(s2, GM) : newtonian_derivatives(s2, GM);
        auto s3 = add(s, k2, 0.5 * dt);
        auto k3 = use_gr ? gr_derivatives(s3, GM) : newtonian_derivatives(s3, GM);
        auto s4 = add(s, k3, dt);
        auto k4 = use_gr ? gr_derivatives(s4, GM) : newtonian_derivatives(s4, GM);

        return {
            s[0] + dt / 6.0 * (k1[0] + 2*k2[0] + 2*k3[0] + k4[0]),
            s[1] + dt / 6.0 * (k1[1] + 2*k2[1] + 2*k3[1] + k4[1]),
            s[2] + dt / 6.0 * (k1[2] + 2*k2[2] + 2*k3[2] + k4[2]),
            s[3] + dt / 6.0 * (k1[3] + 2*k2[3] + 2*k3[3] + k4[3])
        };
    }

    // Integrate a full orbit (or multiple orbits)
    // Returns points for rendering
    static std::vector<OrbitalPoint> integrate_orbit(
        double GM, double semi_major, double eccentricity,
        int num_orbits, int steps_per_orbit, bool use_gr)
    {
        std::vector<OrbitalPoint> path;
        int total_steps = num_orbits * steps_per_orbit;
        path.reserve(total_steps);

        // Initial conditions at perihelion
        double r_peri = semi_major * (1.0 - eccentricity);
        double v_peri = std::sqrt(GM * (1.0 + eccentricity) / (semi_major * (1.0 - eccentricity)));

        // Estimate orbital period for time step
        double T = TWO_PI * std::sqrt(semi_major * semi_major * semi_major / GM);
        double dt = T / steps_per_orbit;

        OrbitalState state = {r_peri, 0.0, 0.0, v_peri / r_peri};
        double time = 0.0;

        for (int i = 0; i < total_steps; ++i) {
            OrbitalPoint pt;
            pt.r = state[0];
            pt.theta = state[1];
            pt.x = pt.r * std::cos(pt.theta);
            pt.y = pt.r * std::sin(pt.theta);
            pt.vr = state[2];
            pt.vt = state[0] * state[3];
            pt.time = time;
            path.push_back(pt);

            state = rk4_step(state, dt, GM, use_gr);
            time += dt;
        }

        return path;
    }

    // Detect perihelion angles from an orbital path
    // Used to measure actual precession from numerical integration
    static std::vector<double> find_perihelion_angles(const std::vector<OrbitalPoint>& path) {
        std::vector<double> perihelion_angles;
        for (size_t i = 1; i + 1 < path.size(); ++i) {
            // Local minimum in r
            if (path[i].r < path[i-1].r && path[i].r < path[i+1].r) {
                perihelion_angles.push_back(path[i].theta);
            }
        }
        return perihelion_angles;
    }

    // Calculate measured precession rate from perihelion angles
    static double measured_precession_per_orbit(const std::vector<double>& angles) {
        if (angles.size() < 2) return 0.0;
        // Average advance per orbit beyond 2π
        double total_advance = 0.0;
        int count = 0;
        for (size_t i = 1; i < angles.size(); ++i) {
            double advance = angles[i] - angles[i-1] - TWO_PI;
            total_advance += advance;
            count++;
        }
        return total_advance / count;
    }
};

} // namespace physics
