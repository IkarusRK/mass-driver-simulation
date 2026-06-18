#include "thermal_stress_model.hpp"
#include <iostream>
#include <fstream>
#include <cmath>

namespace mds {

ThermalStressModel::ThermalStressModel()
    : max_skin_temperature_(2100.0),
      ablation_threshold_(1800.0),
      material_yield_strength_mpa_(450.0),
      thermal_expansion_coeff_(1.2e-5),
      coolant_flow_rate_kg_s_(0.5),
      cumulative_heat_absorbed_j_(0.0) {}

void ThermalStressModel::initialize(const std::string& payload_specs_file) {
    std::ifstream file(payload_specs_file);
    if (!file.is_open()) {
        std::cerr << "[ERROR] [ThermalStressModel] Failed to load payload specifications: " << payload_specs_file << std::endl;
        return;
    }

    std::string line;
    while (std::getline(file, line)) {
        if (line.find("max_skin_temperature_k") != std::string::npos) {
            max_skin_temperature_ = std::stod(line.substr(line.find(":") + 1));
        } else if (line.find("ablation_threshold_k") != std::string::npos) {
            ablation_threshold_ = std::stod(line.substr(line.find(":") + 1));
        }
    }

    std::cout << "[INFO] [ThermalStressModel] Initialized Thermal Envelope. Max Temp: " 
              << max_skin_temperature_ << " K | Ablation Limit: " << ablation_threshold_ << " K" << std::endl;
}

double ThermalStressModel::estimate_aerodynamic_heat_flux(double velocity, double density) const {
    if (density < 1e-7 || velocity < 50.0) return 0.0;
    
    // Boundary layer heat transfer coefficient approximation (Colburn J-factor placeholder)
    double Stanton_number = 0.0015; 
    double cp_air = 1005.0; // Specific heat of air (J/kg*K)
    double recovery_temp = 250.0 + (velocity * velocity) / (2.0 * cp_air);
    double heat_flux = Stanton_number * density * velocity * cp_air * (recovery_temp - 298.15);
    
    return std::max(0.0, heat_flux);
}

double ThermalStressModel::estimate_inductive_heating_rate(double velocity) const {
    // Eddy currents induced in the sabot during magnetic segment transitions.
    // Heating is proportional to current density variation, roughly velocity^2.
    if (velocity < 10.0) return 0.0;
    
    double coupling_loss_coeff = 0.015; // Electromagnetic coupling loss coefficient
    return coupling_loss_coeff * (velocity * velocity);
}

ThermalEnvelopeReport ThermalStressModel::update_thermal_and_stress(const PayloadState& state,
                                                                    double velocity_m_s,
                                                                    double air_density,
                                                                    double dt) {
    ThermalEnvelopeReport report;
    report.skin_temperature_k = state.skin_temp_k;

    // Calculate input heat rates
    double aero_flux = estimate_aerodynamic_heat_flux(velocity_m_s, air_density);
    double inductive_rate = estimate_inductive_heating_rate(velocity_m_s);
    double total_heat_flux = aero_flux + (inductive_rate / 0.785); // Normalizing over frontal area

    // Thermal gradient across shielding layers (dT/dx)
    double shield_thickness_m = 0.025; // 25mm thermal protection system (TPS)
    double material_conductivity_w_m_k = 1.4; // Ceramic matrix composite
    report.thermal_gradient_k_m = total_heat_flux / material_conductivity_w_m_k;

    // Estimate structural stress (thermal expansion stress + aerodynamic drag stress)
    double youngs_modulus_gpa = 110.0; // Elastic modulus
    double thermal_stress_mpa = youngs_modulus_gpa * 1000.0 * thermal_expansion_coeff_ * (state.skin_temp_k - 298.15);
    
    double drag_pressure_mpa = 0.5 * air_density * velocity_m_s * velocity_m_s / 1e6;
    report.structural_stress_mpa = thermal_stress_mpa + drag_pressure_mpa;

    // Calculate safety margin
    report.safety_margin_percentage = ((material_yield_strength_mpa_ - report.structural_stress_mpa) / material_yield_strength_mpa_) * 100.0;
    if (report.safety_margin_percentage < 0.0) {
        report.safety_margin_percentage = 0.0;
        report.structural_failure_hazard = true;
    }

    // Warnings and alarms
    if (state.skin_temp_k >= ablation_threshold_) {
        report.ablation_warning = true;
    }
    
    if (report.structural_stress_mpa > (material_yield_strength_mpa_ * 0.90)) {
        report.structural_failure_hazard = true;
        std::cerr << "[CRITICAL] [ThermalStressModel] Material stress threshold exceeded: " 
                  << report.structural_stress_mpa << " MPa (limit: " << material_yield_strength_mpa_ << " MPa)" << std::endl;
    }

    return report;
}

} // namespace mds
