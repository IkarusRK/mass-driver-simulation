#ifndef MDS_PAYLOAD_DYNAMICS_HPP
#define MDS_PAYLOAD_DYNAMICS_HPP

#include <string>

namespace mds {

/**
 * @struct TelemetryFrame
 * @brief Represents a single telemetry packet containing position, velocity,
 *        acceleration, temperature, and tracking metrics.
 */
struct TelemetryFrame {
    double timestamp_s = 0.0;
    double position_m = 0.0;
    double velocity_m_s = 0.0;
    double acceleration_m_s2 = 0.0;
    double temperature_k = 298.15;
    double solver_drift = 0.0;
    double drag_estimate_n = 0.0;
    double altitude_km = 0.0;
};

/**
 * @struct PayloadState
 * @brief Complete state vectors of the simulated payload.
 */
struct PayloadState {
    double x = 0.0;       ///< Downrange distance (meters)
    double z = 0.0;       ///< Altitude above sea level (meters)
    double vx = 0.0;      ///< Horizontal velocity component (m/s)
    double vz = 0.0;      ///< Vertical velocity component (m/s)
    double theta = 0.0;   ///< Angle relative to local horizontal (radians)
    double spin_stabilization_rpm = 0.0;
    double thermal_load_j = 0.0;
    double skin_temp_k = 298.15;
};

/**
 * @class PayloadDynamics
 * @brief Computes physical properties, forces, and dynamic envelope updates for the payload.
 */
class PayloadDynamics {
public:
    PayloadDynamics();
    ~PayloadDynamics() = default;

    /**
     * @brief Initialize payload characteristics from JSON configurations.
     * @param specs_file Path to payload_specs.json
     * @return true if loaded successfully
     */
    bool initialize(const std::string& specs_file);

    /**
     * @brief Calculate aerodynamic drag coefficient adjusted for Mach number.
     * @param mach Current Mach number of the payload
     * @return Drag coefficient (Cd)
     */
    double calculate_drag_coefficient(double mach) const;

    /**
     * @brief Update thermal and spin states based on environment and time step.
     * @param state Reference to payload state to be modified
     * @param air_density Atmospheric density (kg/m^3)
     * @param air_temp Atmospheric temperature (K)
     * @param dt Time delta (seconds)
     */
    void update_states(PayloadState& state, double air_density, double air_temp, double dt);

    // Getters
    double get_dry_mass() const { return dry_mass_kg_; }
    double get_total_mass() const { return total_mass_kg_; }
    double get_frontal_area() const { return frontal_area_m2_; }
    double get_max_temp_k() const { return max_skin_temperature_k_; }

private:
    std::string payload_id_;
    double dry_mass_kg_;
    double cargo_mass_kg_;
    double total_mass_kg_;
    double frontal_area_m2_;
    double base_drag_coeff_;
    double spin_rate_rpm_;
    double max_skin_temperature_k_;
    double ablation_threshold_k_;
    double coolant_mass_kg_;
    double coolant_heat_capacity_;
};

} // namespace mds

#endif // MDS_PAYLOAD_DYNAMICS_HPP
