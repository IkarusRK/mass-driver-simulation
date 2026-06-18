#include "rail_acceleration_model.hpp"
#include <iostream>
#include <fstream>
#include <cmath>

namespace mds {

RailAccelerationModel::RailAccelerationModel()
    : rail_length_m_(8500.0),
      rail_elevation_deg_(28.5),
      local_gravity_m_s2_(9.7803),
      launcher_efficiency_(0.82),
      max_current_amps_(2.5e6) {}

bool RailAccelerationModel::initialize(const std::string& launch_site_file) {
    std::ifstream file(launch_site_file);
    if (!file.is_open()) {
        std::cerr << "[ERROR] [RailAccelerationModel] Failed to open launch site profile: " << launch_site_file << std::endl;
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.find("rail_length_m") != std::string::npos) {
            rail_length_m_ = std::stod(line.substr(line.find(":") + 1));
        } else if (line.find("rail_elevation_angle_deg") != std::string::npos) {
            rail_elevation_deg_ = std::stod(line.substr(line.find(":") + 1));
        } else if (line.find("local_gravity_m_s2") != std::string::npos) {
            local_gravity_m_s2_ = std::stod(line.substr(line.find(":") + 1));
        }
    }

    std::cout << "[INFO] [RailAccelerationModel] Rail Length: " << rail_length_m_ 
              << " m | Elevation: " << rail_elevation_deg_ << " deg | Local g: " << local_gravity_m_s2_ << " m/s^2" << std::endl;
    return true;
}

double RailAccelerationModel::compute_lorentz_force(double position, double current, double b_field) const {
    // Lorentz-like Coaxial Drive Model: F = I * L_eff * B_interp * efficiency
    // L_eff is proportional to physical sabot coupling factor (modeled as 1.5 meters of coil interaction)
    double effective_coupling_length = 1.5; 
    
    // Electromagnetic coupling diminishes if the sabot gets out of phase.
    // Standard phase scaling assumes perfect coil phase sync at muzzle velocities.
    return current * effective_coupling_length * b_field * launcher_efficiency_;
}

double RailAccelerationModel::calculate_acceleration_step(PayloadState& state, const MagneticFieldGrid& grid, double dt) {
    // Determine the active segment along the rail array
    double position = state.x;
    int seg_id = grid.get_segment_at_position(position);
    const CoilSegment& segment = grid.get_segment(seg_id);

    // Compute current excitation phase angle
    // phase = frequency * time. We estimate perfect synchronization sweep for simulation
    double phase_sweep = position * (2.0 * M_PI / (8500.0 / 2400.0)); // Sweep pattern matching coils
    
    // Obtain field strength at current position
    double b_field = grid.interpolate_field_strength(position, phase_sweep);
    
    // Apply driving current. Scaled dynamically along segments.
    double current = max_current_amps_;
    if (segment.cooling_status == "CRITICAL_COOLANT_LOW") {
        current *= 0.90; // Protect coil segment by throttling current 10%
    }

    // Fictional Lorentz force
    double f_mag = compute_lorentz_force(position, current, b_field);

    // Gravity resistance force component
    double theta_rad = rail_elevation_deg_ * (M_PI / 180.0);
    double total_mass_kg = 900.0; // Standard mass limit
    double f_gravity = total_mass_kg * local_gravity_m_s2_ * std::sin(theta_rad);

    // Friction resistance along magnetic guides (very low, but present)
    double friction_coefficient = 0.002;
    double normal_force = total_mass_kg * local_gravity_m_s2_ * std::cos(theta_rad);
    double f_friction = friction_coefficient * normal_force;

    // Total net force along the launcher axis
    double f_net = f_mag - f_gravity - f_friction;
    if (f_net < 0.0 && state.vx == 0.0) {
        f_net = 0.0; // Static friction holds it down
    }

    // Integrate states (Euler-Cromer integration for the rail section)
    double acceleration = f_net / total_mass_kg;
    state.vx += acceleration * dt;
    state.x += state.vx * dt;

    // Position coordinates along the inclined plane
    state.z = state.x * std::sin(theta_rad);
    state.theta = theta_rad;

    return f_net;
}

} // namespace mds
