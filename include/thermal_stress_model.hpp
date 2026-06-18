#ifndef MDS_THERMAL_STRESS_MODEL_HPP
#define MDS_THERMAL_STRESS_MODEL_HPP

#include "payload_dynamics.hpp"
#include <string>

namespace mds {

/**
 * @struct ThermalEnvelopeReport
 * @brief Reports current structural margins and cooling rates.
 */
struct ThermalEnvelopeReport {
    double skin_temperature_k = 298.15;
    double thermal_gradient_k_m = 0.0;
    double structural_stress_mpa = 0.0;
    double safety_margin_percentage = 100.0;
    bool ablation_warning = false;
    bool structural_failure_hazard = false;
};

/**
 * @class ThermalStressModel
 * @brief Evaluates heat transfers, convective/inductive loads, and structural stress.
 */
class ThermalStressModel {
public:
    ThermalStressModel();
    ~ThermalStressModel() = default;

    /**
     * @brief Initialize material properties and margins.
     * @param payload_specs_file Path to specs JSON file
     */
    void initialize(const std::string& payload_specs_file);

    /**
     * @brief Evaluates active cooling, friction heating, and structural yield stress.
     * @param state Current payload state
     * @param velocity_m_s Current velocity (m/s)
     * @param air_density Atmospheric density (kg/m^3)
     * @param dt Time delta (seconds)
     * @return ThermalEnvelopeReport status
     */
    ThermalEnvelopeReport update_thermal_and_stress(const PayloadState& state,
                                                    double velocity_m_s,
                                                    double air_density,
                                                    double dt);

private:
    double max_skin_temperature_;
    double ablation_threshold_;
    double material_yield_strength_mpa_;
    double thermal_expansion_coeff_;
    double coolant_flow_rate_kg_s_;
    double cumulative_heat_absorbed_j_;

    double estimate_aerodynamic_heat_flux(double velocity, double density) const;
    double estimate_inductive_heating_rate(double velocity) const;
};

} // namespace mds

#endif // MDS_THERMAL_STRESS_MODEL_HPP
