#include "orbital_insertion.hpp"
#include <cmath>
#include <iostream>

namespace mds {

InsertionResult OrbitalInsertion::estimate_insertion(const PayloadState& final_flight_state,
                                                   double target_apogee_km,
                                                   double target_perigee_km) const {
    InsertionResult result;
    
    // Constants
    const double G_M_earth = 3.986004418e14; // Gravitational constant * Earth Mass (m^3/s^2)
    const double R_earth = 6371000.0;        // Mean Earth radius (meters)

    // Current altitude and velocity vector components
    double r_final = R_earth + final_flight_state.z;
    double v_sq = final_flight_state.vx * final_flight_state.vx + final_flight_state.vz * final_flight_state.vz;
    double v_mag = std::sqrt(v_sq);

    // Specific mechanical energy (epsilon)
    double epsilon = (v_sq / 2.0) - (G_M_earth / r_final);

    // Specific angular momentum (h)
    // Angular momentum: h = r * v * cos(flight_path_angle)
    // Here we estimate horizontal velocity component vx is the tangential velocity.
    double h = r_final * final_flight_state.vx;

    // Semi-major axis (a)
    double semi_major_axis = -G_M_earth / (2.0 * epsilon);

    // Eccentricity (e)
    double e = 0.0;
    double e_sq = 1.0 + (2.0 * epsilon * h * h) / (G_M_earth * G_M_earth);
    if (e_sq >= 0.0) {
        e = std::sqrt(e_sq);
    }

    // Calculated apogee and perigee
    double r_a = semi_major_axis * (1.0 + e);
    double r_p = semi_major_axis * (1.0 - e);

    result.actual_apogee_km = (r_a - R_earth) / 1000.0;
    result.actual_perigee_km = (r_p - R_earth) / 1000.0;
    result.orbit_inclination_deg = final_flight_state.theta * (180.0 / M_PI);

    // Velocity at apogee
    // v_apogee = sqrt( G_M * (2/r_apogee - 1/a) )
    result.velocity_at_apogee_m_s = std::sqrt(G_M_earth * (2.0 / r_a - 1.0 / semi_major_axis));

    // Target circular orbital velocity at apogee height
    double v_circular = std::sqrt(G_M_earth / r_a);

    // Required delta-V burn to circularize orbit
    result.required_circularization_delta_v = v_circular - result.velocity_at_apogee_m_s;

    // Check payload propulsion capacity (fictional budget from onboard delta-V payload stats)
    // Assume payload capacity is around 3500 m/s
    double onboard_capacity = 3500.0; 
    result.remaining_delta_v_reserves = onboard_capacity - result.required_circularization_delta_v;

    // Standard check: Does perigee clear the atmosphere (> 100km) and delta-V reserves hold positive?
    if (result.actual_apogee_km > 100.0 && result.remaining_delta_v_reserves >= 0.0) {
        result.success = true;
    } else {
        result.success = false;
    }

    std::cout << "[INFO] [OrbitalInsertion] Calculated Apogee: " << result.actual_apogee_km 
              << " km | Perigee: " << result.actual_perigee_km << " km" << std::endl;
    std::cout << "[INFO] [OrbitalInsertion] Apogee Velocity: " << result.velocity_at_apogee_m_s 
              << " m/s | Circularization Delta-V Required: " << result.required_circularization_delta_v << " m/s" << std::endl;
    std::cout << "[INFO] [OrbitalInsertion] Target Orbit Insertion Status: " 
              << (result.success ? "SUCCESS" : "FAILED") << std::endl;

    return result;
}

double OrbitalInsertion::calculate_orbital_period(double semi_major_axis_m) const {
    const double G_M_earth = 3.986004418e14;
    return 2.0 * M_PI * std::sqrt(std::pow(semi_major_axis_m, 3.0) / G_M_earth);
}

} // namespace mds
