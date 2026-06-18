#ifndef MDS_ORBITAL_INSERTION_HPP
#define MDS_ORBITAL_INSERTION_HPP

#include "payload_dynamics.hpp"

namespace mds {

/**
 * @struct InsertionResult
 * @brief Summary of the orbital insertion evaluation.
 */
struct InsertionResult {
    bool success = false;
    double actual_apogee_km = 0.0;
    double actual_perigee_km = 0.0;
    double velocity_at_apogee_m_s = 0.0;
    double required_circularization_delta_v = 0.0;
    double remaining_delta_v_reserves = 0.0;
    double orbit_inclination_deg = 0.0;
};

/**
 * @class OrbitalInsertion
 * @brief Handles theoretical orbital transfer estimation and circularization burns.
 */
class OrbitalInsertion {
public:
    OrbitalInsertion() = default;
    ~OrbitalInsertion() = default;

    /**
     * @brief Estimate orbital insertion feasibility.
     * @param final_flight_state Payload state vector at trajectory culmination
     * @param target_apogee_km Target apogee altitude from payload specifications
     * @param target_perigee_km Target perigee altitude from payload specifications
     * @return InsertionResult details
     */
    InsertionResult estimate_insertion(const PayloadState& final_flight_state,
                                       double target_apogee_km,
                                       double target_perigee_km) const;

    /**
     * @brief Computes Keplerian orbital period for insertion orbits.
     * @param semi_major_axis_m Semi-major axis in meters
     * @return Orbital period in seconds
     */
    double calculate_orbital_period(double semi_major_axis_m) const;
};

} // namespace mds

#endif // MDS_ORBITAL_INSERTION_HPP
