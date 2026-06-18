#include "payload_dynamics.hpp"
#include <iostream>
#include <fstream>
#include <cmath>

namespace mds {

PayloadDynamics::PayloadDynamics()
    : payload_id_("UNKNOWN"),
      dry_mass_kg_(1000.0),
      cargo_mass_kg_(0.0),
      total_mass_kg_(1000.0),
      frontal_area_m2_(1.0),
      base_drag_coeff_(0.2),
      spin_rate_rpm_(0.0),
      max_skin_temperature_k_(2000.0),
      ablation_threshold_k_(1800.0),
      coolant_mass_kg_(50.0),
      coolant_heat_capacity_(4184.0) {}

bool PayloadDynamics::initialize(const std::string& specs_file) {
    std::ifstream file(specs_file);
    if (!file.is_open()) {
        std::cerr << "[ERROR] [PayloadDynamics] Failed to open payload specifications: " << specs_file << std::endl;
        return false;
    }

    // A simple, robust parser searching for keys in the JSON file.
    // This serves as an excellent zero-dependency placeholder for demo purposes.
    std::string line;
    while (std::getline(file, line)) {
        if (line.find("payload_id") != std::string::npos) {
            size_t start = line.find(":") + 2;
            size_t end = line.find(",", start);
            if (end != std::string::npos) {
                payload_id_ = line.substr(start + 1, end - start - 2);
            }
        } else if (line.find("dry_mass_kg") != std::string::npos) {
            dry_mass_kg_ = std::stod(line.substr(line.find(":") + 1));
        } else if (line.find("cargo_mass_kg") != std::string::npos) {
            cargo_mass_kg_ = std::stod(line.substr(line.find(":") + 1));
        } else if (line.find("total_mass_kg") != std::string::npos) {
            total_mass_kg_ = std::stod(line.substr(line.find(":") + 1));
        } else if (line.find("frontal_area_m2") != std::string::npos) {
            frontal_area_m2_ = std::stod(line.substr(line.find(":") + 1));
        } else if (line.find("drag_coefficient") != std::string::npos) {
            base_drag_coeff_ = std::stod(line.substr(line.find(":") + 1));
        } else if (line.find("spin_stabilization_rpm") != std::string::npos) {
            spin_rate_rpm_ = std::stod(line.substr(line.find(":") + 1));
        } else if (line.find("max_skin_temperature_k") != std::string::npos) {
            max_skin_temperature_k_ = std::stod(line.substr(line.find(":") + 1));
        } else if (line.find("ablation_threshold_k") != std::string::npos) {
            ablation_threshold_k_ = std::stod(line.substr(line.find(":") + 1));
        } else if (line.find("coolant_mass_kg") != std::string::npos) {
            coolant_mass_kg_ = std::stod(line.substr(line.find(":") + 1));
        } else if (line.find("coolant_heat_capacity_j_kg_k") != std::string::npos) {
            coolant_heat_capacity_ = std::stod(line.substr(line.find(":") + 1));
        }
    }

    std::cout << "[INFO] [PayloadDynamics] Loaded specs for: " << payload_id_
              << " | Total Mass: " << total_mass_kg_ << " kg | Cd: " << base_drag_coeff_ << std::endl;
    return true;
}

double PayloadDynamics::calculate_drag_coefficient(double mach) const {
    // Fictional drag amplification model near transonic speeds (Mach 0.8 - 1.2)
    // and subsequent decay at hypersonic velocities.
    if (mach < 0.8) {
        return base_drag_coeff_;
    } else if (mach >= 0.8 && mach < 1.2) {
        // Transonic shock wave formation increases Cd significantly
        double ratio = (mach - 0.8) / 0.4;
        return base_drag_coeff_ * (1.0 + 1.8 * std::sin(ratio * M_PI / 2.0));
    } else {
        // Hypersonic stabilization: drag drops slightly relative to transonic peaks
        return base_drag_coeff_ * (1.2 + 0.8 / (mach - 0.2));
    }
}

void PayloadDynamics::update_states(PayloadState& state, double air_density, double air_temp, double dt) {
    // Spin decay over time due to skin friction
    double w = state.spin_stabilization_rpm * (2.0 * M_PI / 60.0);
    double spin_drag_coefficient = 0.005; // Fictional skin friction factor
    double spin_deceleration = -spin_drag_coefficient * air_density * w * std::abs(w) * (frontal_area_m2_ / total_mass_kg_);
    w += spin_deceleration * dt;
    state.spin_stabilization_rpm = w * (60.0 / (2.0 * M_PI));

    // Dynamic temperature envelope calculations.
    // Friction heating proportional to cube of velocity (convective heat flux).
    double velocity = std::sqrt(state.vx * state.vx + state.vz * state.vz);
    if (air_density > 1e-6 && velocity > 100.0) {
        double heat_flux_w_m2 = 0.5 * 0.00012 * air_density * std::pow(velocity, 3.0); // Simplified convective formula
        double delta_q = heat_flux_w_m2 * frontal_area_m2_ * dt;
        state.thermal_load_j += delta_q;

        // Radiative cooling (Stefan-Boltzmann placeholder)
        double emissive_area = frontal_area_m2_ * 4.0;
        double sigma = 5.6703e-8; // Stefan-Boltzmann constant
        double radiated_power_w = sigma * emissive_area * std::pow(state.skin_temp_k, 4.0);
        state.thermal_load_j -= radiated_power_w * dt;

        // Subtracted active cooling loop heat absorption
        if (state.skin_temp_k > ablation_threshold_k_ && coolant_mass_kg_ > 0.0) {
            double active_cooling_w = coolant_flow_rate_kg_s_override_ * coolant_heat_capacity_ * (state.skin_temp_k - 350.0);
            double heat_removed = active_cooling_w * dt;
            state.thermal_load_j -= heat_removed;
            coolant_mass_kg_ -= (0.05 * dt); // Coolant boil-off rate
        }

        // Convert thermal energy delta to skin temperature change
        double specific_heat_shield_j_kg_k = 750.0; // Material specific heat
        double shield_mass = dry_mass_kg_ * 0.12;    // Heat shield is 12% of dry mass
        state.skin_temp_k = 298.15 + (state.thermal_load_j / (specific_heat_shield_j_kg_k * shield_mass));
    } else {
        // Space radiative cooling
        double emissive_area = frontal_area_m2_ * 4.0;
        double sigma = 5.6703e-8;
        double radiated_power_w = sigma * emissive_area * std::pow(state.skin_temp_k, 4.0);
        state.thermal_load_j -= radiated_power_w * dt;
        double specific_heat_shield_j_kg_k = 750.0;
        double shield_mass = dry_mass_kg_ * 0.12;
        state.skin_temp_k = std::max(180.0, 298.15 + (state.thermal_load_j / (specific_heat_shield_j_kg_k * shield_mass)));
    }
}

// Global hook for coolant flow override in warning cases
double coolant_flow_rate_kg_s_override_ = 0.5;

} // namespace mds
