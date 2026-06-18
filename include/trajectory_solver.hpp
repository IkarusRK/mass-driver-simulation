#ifndef MDS_TRAJECTORY_SOLVER_HPP
#define MDS_TRAJECTORY_SOLVER_HPP

#include "payload_dynamics.hpp"
#include <vector>
#include <string>

namespace mds {

/**
 * @struct AtmosphereDataPoint
 * @brief Atmospheric lookup row.
 */
struct AtmosphereDataPoint {
    double altitude_km;
    double density_kg_m3;
    double temperature_k;
};

/**
 * @struct GravityDataPoint
 * @brief Gravity lookup row.
 */
struct GravityDataPoint {
    double altitude_km;
    double gravity_m_s2;
};

/**
 * @class TrajectorySolver
 * @brief Handles propagation of the payload trajectory through the atmosphere and into space.
 */
class TrajectorySolver {
public:
    TrajectorySolver();
    ~TrajectorySolver() = default;

    /**
     * @brief Load atmospheric and gravity tabular model parameters.
     * @param atmosphere_csv Path to atmosphere_density.csv
     * @param gravity_csv Path to earth_gravity_model.csv
     * @return true if both loaded successfully
     */
    bool load_environmental_models(const std::string& atmosphere_csv, const std::string& gravity_csv);

    /**
     * @brief Integrates payload dynamics equations using an adaptive RK4 step.
     * @param state Payload state vector to propagate
     * @param dynamics The payload physical model
     * @param dt Time step (seconds)
     * @param drift_out Cumulative solver drift tracker
     * @return Calculated drag force during step (Newtons)
     */
    double solve_step(PayloadState& state, const PayloadDynamics& dynamics, double dt, double& drift_out);

    /**
     * @brief Return local atmospheric parameters for a given altitude.
     * @param altitude_m Altitude in meters
     * @param density_out Outputs density in kg/m^3
     * @param temp_out Outputs temperature in Kelvin
     */
    void get_atmosphere_parameters(double altitude_m, double& density_out, double& temp_out) const;

    /**
     * @brief Return local gravity acceleration.
     * @param altitude_m Altitude in meters
     * @return Gravity in m/s^2
     */
    double get_gravity_at_altitude(double altitude_m) const;

private:
    std::vector<AtmosphereDataPoint> atmosphere_table_;
    std::vector<GravityDataPoint> gravity_table_;

    // Interpolation helpers
    double interpolate_density(double altitude_km) const;
    double interpolate_temperature(double altitude_km) const;
    double interpolate_gravity(double altitude_km) const;
};

} // namespace mds

#endif // MDS_TRAJECTORY_SOLVER_HPP
