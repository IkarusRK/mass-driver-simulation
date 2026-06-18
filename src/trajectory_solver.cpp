#include "trajectory_solver.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cmath>
#include <algorithm>

namespace mds {

TrajectorySolver::TrajectorySolver() {}

bool TrajectorySolver::load_environmental_models(const std::string& atmosphere_csv, const std::string& gravity_csv) {
    // 1. Load Atmosphere Table
    std::ifstream file_atmo(atmosphere_csv);
    if (!file_atmo.is_open()) {
        std::cerr << "[ERROR] [TrajectorySolver] Failed to open atmosphere density model: " << atmosphere_csv << std::endl;
        return false;
    }

    atmosphere_table_.clear();
    std::string line;
    std::getline(file_atmo, line); // header

    while (std::getline(file_atmo, line)) {
        std::stringstream ss(line);
        std::string val;
        AtmosphereDataPoint pt;
        
        std::getline(ss, val, ',');
        pt.altitude_km = std::stod(val);
        std::getline(ss, val, ',');
        pt.density_kg_m3 = std::stod(val);
        std::getline(ss, val, ',');
        pt.temperature_k = std::stod(val);
        
        atmosphere_table_.push_back(pt);
    }

    // 2. Load Gravity Table
    std::ifstream file_grav(gravity_csv);
    if (!file_grav.is_open()) {
        std::cerr << "[ERROR] [TrajectorySolver] Failed to open gravity model: " << gravity_csv << std::endl;
        return false;
    }

    gravity_table_.clear();
    std::getline(file_grav, line); // header

    while (std::getline(file_grav, line)) {
        std::stringstream ss(line);
        std::string val;
        GravityDataPoint pt;
        
        std::getline(ss, val, ',');
        pt.altitude_km = std::stod(val);
        std::getline(ss, val, ',');
        pt.gravity_m_s2 = std::stod(val);
        
        gravity_table_.push_back(pt);
    }

    std::cout << "[INFO] [TrajectorySolver] Loaded atmosphere table (" << atmosphere_table_.size() 
              << " rows) and gravity table (" << gravity_table_.size() << " rows)." << std::endl;
    return true;
}

double TrajectorySolver::interpolate_density(double altitude_km) const {
    if (atmosphere_table_.empty()) return 0.0;
    if (altitude_km <= atmosphere_table_.front().altitude_km) return atmosphere_table_.front().density_kg_m3;
    if (altitude_km >= atmosphere_table_.back().altitude_km) return atmosphere_table_.back().density_kg_m3;

    for (size_t i = 0; i < atmosphere_table_.size() - 1; ++i) {
        if (altitude_km >= atmosphere_table_[i].altitude_km && altitude_km <= atmosphere_table_[i+1].altitude_km) {
            double t = (altitude_km - atmosphere_table_[i].altitude_km) / (atmosphere_table_[i+1].altitude_km - atmosphere_table_[i].altitude_km);
            // Linear interpolation of log density for accuracy in upper atmosphere
            double log_d1 = std::log(atmosphere_table_[i].density_kg_m3 + 1e-12);
            double log_d2 = std::log(atmosphere_table_[i+1].density_kg_m3 + 1e-12);
            return std::exp(log_d1 + t * (log_d2 - log_d1));
        }
    }
    return 0.0;
}

double TrajectorySolver::interpolate_temperature(double altitude_km) const {
    if (atmosphere_table_.empty()) return 298.15;
    if (altitude_km <= atmosphere_table_.front().altitude_km) return atmosphere_table_.front().temperature_k;
    if (altitude_km >= atmosphere_table_.back().altitude_km) return atmosphere_table_.back().temperature_k;

    for (size_t i = 0; i < atmosphere_table_.size() - 1; ++i) {
        if (altitude_km >= atmosphere_table_[i].altitude_km && altitude_km <= atmosphere_table_[i+1].altitude_km) {
            double t = (altitude_km - atmosphere_table_[i].altitude_km) / (atmosphere_table_[i+1].altitude_km - atmosphere_table_[i].altitude_km);
            return atmosphere_table_[i].temperature_k + t * (atmosphere_table_[i+1].temperature_k - atmosphere_table_[i].temperature_k);
        }
    }
    return 298.15;
}

double TrajectorySolver::interpolate_gravity(double altitude_km) const {
    if (gravity_table_.empty()) return 9.80665;
    if (altitude_km <= gravity_table_.front().altitude_km) return gravity_table_.front().gravity_m_s2;
    if (altitude_km >= gravity_table_.back().altitude_km) return gravity_table_.back().gravity_m_s2;

    for (size_t i = 0; i < gravity_table_.size() - 1; ++i) {
        if (altitude_km >= gravity_table_[i].altitude_km && altitude_km <= gravity_table_[i+1].altitude_km) {
            double t = (altitude_km - gravity_table_[i].altitude_km) / (gravity_table_[i+1].altitude_km - gravity_table_[i].altitude_km);
            return gravity_table_[i].gravity_m_s2 + t * (gravity_table_[i+1].gravity_m_s2 - gravity_table_[i].gravity_m_s2);
        }
    }
    return 9.80665;
}

void TrajectorySolver::get_atmosphere_parameters(double altitude_m, double& density_out, double& temp_out) const {
    double alt_km = altitude_m / 1000.0;
    density_out = interpolate_density(alt_km);
    temp_out = interpolate_temperature(alt_km);
}

double TrajectorySolver::get_gravity_at_altitude(double altitude_m) const {
    double alt_km = altitude_m / 1000.0;
    return interpolate_gravity(alt_km);
}

double TrajectorySolver::solve_step(PayloadState& state, const PayloadDynamics& dynamics, double dt, double& drift_out) {
    // Current environmental conditions
    double density, temp;
    get_atmosphere_parameters(state.z, density, temp);
    double g = get_gravity_at_altitude(state.z);

    // Compute speed of sound and Mach number for drag calculations
    double gamma = 1.4; // Ratio of specific heats for air
    double R_spec = 287.05; // Specific gas constant for air
    double speed_of_sound = std::sqrt(gamma * R_spec * temp);
    double velocity = std::sqrt(state.vx * state.vx + state.vz * state.vz);
    double mach = velocity / std::max(1.0, speed_of_sound);

    // Drag calculations
    double cd = dynamics.calculate_drag_coefficient(mach);
    double drag_force = 0.5 * density * velocity * velocity * cd * dynamics.get_frontal_area();

    // Integration equations of motion
    // Acceleration: ax = -drag_x / mass
    //               az = -gravity - drag_z / mass
    double sin_theta = (velocity > 0.0) ? (state.vz / velocity) : std::sin(state.theta);
    double cos_theta = (velocity > 0.0) ? (state.vx / velocity) : std::cos(state.theta);

    double mass = dynamics.get_total_mass();
    double ax = - (drag_force * cos_theta) / mass;
    double az = - g - (drag_force * sin_theta) / mass;

    // Numerical Integration: RK4 equations integration approximation
    // k1 definitions
    double k1_x = state.vx;
    double k1_z = state.vz;
    double k1_vx = ax;
    double k1_vz = az;

    // k2 approximations
    double half_dt = dt * 0.5;
    double next_x2 = state.x + half_dt * k1_x;
    double next_z2 = state.z + half_dt * k1_z;
    double next_vx2 = state.vx + half_dt * k1_vx;
    double next_vz2 = state.vz + half_dt * k1_vz;
    double v2 = std::sqrt(next_vx2 * next_vx2 + next_vz2 * next_vz2);
    double sin_theta2 = (v2 > 0.0) ? (next_vz2 / v2) : sin_theta;
    double cos_theta2 = (v2 > 0.0) ? (next_vx2 / v2) : cos_theta;
    double g2 = get_gravity_at_altitude(next_z2);
    double density2, temp2;
    get_atmosphere_parameters(next_z2, density2, temp2);
    double mach2 = v2 / std::max(1.0, std::sqrt(gamma * R_spec * temp2));
    double drag_force2 = 0.5 * density2 * v2 * v2 * dynamics.calculate_drag_coefficient(mach2) * dynamics.get_frontal_area();
    
    double k2_x = next_vx2;
    double k2_z = next_vz2;
    double k2_vx = - (drag_force2 * cos_theta2) / mass;
    double k2_vz = - g2 - (drag_force2 * sin_theta2) / mass;

    // k3 approximations
    double next_x3 = state.x + half_dt * k2_x;
    double next_z3 = state.z + half_dt * k2_z;
    double next_vx3 = state.vx + half_dt * k2_vx;
    double next_vz3 = state.vz + half_dt * k2_vz;
    double v3 = std::sqrt(next_vx3 * next_vx3 + next_vz3 * next_vz3);
    double sin_theta3 = (v3 > 0.0) ? (next_vz3 / v3) : sin_theta;
    double cos_theta3 = (v3 > 0.0) ? (next_vx3 / v3) : cos_theta;
    double g3 = get_gravity_at_altitude(next_z3);
    double density3, temp3;
    get_atmosphere_parameters(next_z3, density3, temp3);
    double mach3 = v3 / std::max(1.0, std::sqrt(gamma * R_spec * temp3));
    double drag_force3 = 0.5 * density3 * v3 * v3 * dynamics.calculate_drag_coefficient(mach3) * dynamics.get_frontal_area();

    double k3_x = next_vx3;
    double k3_z = next_vz3;
    double k3_vx = - (drag_force3 * cos_theta3) / mass;
    double k3_vz = - g3 - (drag_force3 * sin_theta3) / mass;

    // k4 approximations
    double next_x4 = state.x + dt * k3_x;
    double next_z4 = state.z + dt * k3_z;
    double next_vx4 = state.vx + dt * k3_vx;
    double next_vz4 = state.vz + dt * k3_vz;
    double v4 = std::sqrt(next_vx4 * next_vx4 + next_vz4 * next_vz4);
    double sin_theta4 = (v4 > 0.0) ? (next_vz4 / v4) : sin_theta;
    double cos_theta4 = (v4 > 0.0) ? (next_vx4 / v4) : cos_theta;
    double g4 = get_gravity_at_altitude(next_z4);
    double density4, temp4;
    get_atmosphere_parameters(next_z4, density4, temp4);
    double mach4 = v4 / std::max(1.0, std::sqrt(gamma * R_spec * temp4));
    double drag_force4 = 0.5 * density4 * v4 * v4 * dynamics.calculate_drag_coefficient(mach4) * dynamics.get_frontal_area();

    double k4_x = next_vx4;
    double k4_z = next_vz4;
    double k4_vx = - (drag_force4 * cos_theta4) / mass;
    double k4_vz = - g4 - (drag_force4 * sin_theta4) / mass;

    // Update state vector
    state.x += (dt / 6.0) * (k1_x + 2.0 * k2_x + 2.0 * k3_x + k4_x);
    state.z += (dt / 6.0) * (k1_z + 2.0 * k2_z + 2.0 * k3_z + k4_z);
    state.vx += (dt / 6.0) * (k1_vx + 2.0 * k2_vx + 2.0 * k3_vx + k4_vx);
    state.vz += (dt / 6.0) * (k1_vz + 2.0 * k2_vz + 2.0 * k3_vz + k4_vz);

    // Update flight path angle
    state.theta = std::atan2(state.vz, state.vx);

    // Estimate solver drift using conservation of energy at high altitudes
    if (state.z > 140000.0) {
        // In vacuum, specific orbital energy is conserved: E = v^2 / 2 - mu / r
        double mu = 3.986e14;
        double r = 6371000.0 + state.z;
        double current_energy = (state.vx * state.vx + state.vz * state.vz) / 2.0 - mu / r;
        
        static double initial_energy = current_energy;
        drift_out = std::abs((current_energy - initial_energy) / initial_energy);
    } else {
        drift_out = 0.0;
    }

    return drag_force;
}

}
