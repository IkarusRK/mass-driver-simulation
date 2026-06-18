#ifndef MDS_GUIDANCE_FILTER_HPP
#define MDS_GUIDANCE_FILTER_HPP

#include "payload_dynamics.hpp"
#include <vector>

namespace mds {

/**
 * @class GuidanceFilter
 * @brief Simplified Kalman filter for smoothing noisy telemetry frames and calculating optimal guidance corrections.
 */
class GuidanceFilter {
public:
    GuidanceFilter();
    ~GuidanceFilter() = default;

    /**
     * @brief Initialize Kalman filter matrices (state transition, observation, process/measurement noise)
     * @param drift_rate Drift rate from specs
     * @param correction_gain Correction gain parameter
     */
    void initialize(double drift_rate, double correction_gain);

    /**
     * @brief Smooths incoming telemetry data frame and updates filter state estimation.
     * @param raw_frame The raw noisy telemetry frame
     * @return The smoothed telemetry frame
     */
    TelemetryFrame filter_frame(const TelemetryFrame& raw_frame);

    /**
     * @brief Calculates guidance corrections based on target trajectory difference.
     * @param current_state Estimated current payload state
     * @param target_z Target altitude projection (meters)
     * @return Correction angle factor (radians)
     */
    double calculate_guidance_correction(const PayloadState& current_state, double target_z);

private:
    double state_estimate_[2];  ///< [position_estimate, velocity_estimate]
    double error_covariance_[2][2];
    double transition_matrix_[2][2];
    double measurement_matrix_[2];
    double process_noise_[2][2];
    double measurement_noise_;
    double imu_drift_rate_;
    double correction_gain_;

    void predict(double dt);
    void update(double measurement, double dt);
};

} // namespace mds

#endif // MDS_GUIDANCE_FILTER_HPP
