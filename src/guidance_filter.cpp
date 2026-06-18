#include "guidance_filter.hpp"
#include <cmath>
#include <iostream>

namespace mds {

GuidanceFilter::GuidanceFilter() {
    state_estimate_[0] = 0.0;
    state_estimate_[1] = 0.0;

    error_covariance_[0][0] = 1.0;
    error_covariance_[0][1] = 0.0;
    error_covariance_[1][0] = 0.0;
    error_covariance_[1][1] = 1.0;

    transition_matrix_[0][0] = 1.0;
    transition_matrix_[0][1] = 0.0; // will be updated with dt
    transition_matrix_[1][0] = 0.0;
    transition_matrix_[1][1] = 1.0;

    measurement_matrix_[0] = 1.0;
    measurement_matrix_[1] = 0.0;

    process_noise_[0][0] = 0.01;
    process_noise_[0][1] = 0.0;
    process_noise_[1][0] = 0.0;
    process_noise_[1][1] = 0.01;

    measurement_noise_ = 0.5;
    imu_drift_rate_ = 1e-8;
    correction_gain_ = 0.85;
}

void GuidanceFilter::initialize(double drift_rate, double correction_gain) {
    imu_drift_rate_ = drift_rate;
    correction_gain_ = correction_gain;
    std::cout << "[INFO] [GuidanceFilter] Filter initialized with drift rate: "
              << imu_drift_rate_ << " | Gain: " << correction_gain_ << std::endl;
}

void GuidanceFilter::predict(double dt) {
    // Update State Transition Matrix with time delta
    transition_matrix_[0][1] = dt;

    // State Prediction: X_hat = A * X
    double next_pos = transition_matrix_[0][0] * state_estimate_[0] + transition_matrix_[0][1] * state_estimate_[1];
    double next_vel = transition_matrix_[1][0] * state_estimate_[0] + transition_matrix_[1][1] * state_estimate_[1];
    state_estimate_[0] = next_pos;
    state_estimate_[1] = next_vel;

    // Covariance Prediction: P = A * P * A_transpose + Q
    double p00 = error_covariance_[0][0];
    double p01 = error_covariance_[0][1];
    double p10 = error_covariance_[1][0];
    double p11 = error_covariance_[1][1];

    error_covariance_[0][0] = p00 + dt * (p10 + p01) + dt * dt * p11 + process_noise_[0][0];
    error_covariance_[0][1] = p01 + dt * p11 + process_noise_[0][1];
    error_covariance_[1][0] = p10 + dt * p11 + process_noise_[1][0];
    error_covariance_[1][1] = p11 + process_noise_[1][1];
}

void GuidanceFilter::update(double measurement, double dt) {
    // Kalman Gain: K = P * H_transpose * (H * P * H_transpose + R)^-1
    double p00 = error_covariance_[0][0];
    double p10 = error_covariance_[1][0];
    double s = p00 + measurement_noise_;
    double k0 = p00 / s;
    double k1 = p10 / s;

    // Measurement Update: X_hat = X_hat + K * (z - H * X_hat)
    double innovation = measurement - state_estimate_[0];
    state_estimate_[0] += k0 * innovation;
    state_estimate_[1] += k1 * innovation;

    // Covariance Update: P = (I - K * H) * P
    double p01 = error_covariance_[0][1];
    double p11 = error_covariance_[1][1];

    error_covariance_[0][0] = (1.0 - k0) * p00;
    error_covariance_[0][1] = (1.0 - k0) * p01;
    error_covariance_[1][0] = -k1 * p00 + p10;
    error_covariance_[1][1] = -k1 * p01 + p11;
}

TelemetryFrame GuidanceFilter::filter_frame(const TelemetryFrame& raw_frame) {
    // Run prediction step
    double dt = 0.005; // default time step
    predict(dt);

    // Apply measured updates
    update(raw_frame.position_m, dt);

    // Build the smoothed telemetry frame
    TelemetryFrame smoothed_frame = raw_frame;
    smoothed_frame.position_m = state_estimate_[0];
    smoothed_frame.velocity_m_s = state_estimate_[1];

    // Include sensor simulated noise drift
    smoothed_frame.solver_drift = raw_frame.solver_drift + imu_drift_rate_ * raw_frame.timestamp_s;
    
    return smoothed_frame;
}

double GuidanceFilter::calculate_guidance_correction(const PayloadState& current_state, double target_z) {
    // Calculate heading angle mismatch. Simple flight path correction gain.
    double delta_z = target_z - current_state.z;
    double desired_theta = std::atan2(delta_z, current_state.vx + 1.0);
    double error = desired_theta - current_state.theta;
    
    // Proportional correction smoothed by guidance gain
    double guidance_correction = correction_gain_ * error;
    
    // Saturation limit to prevent structural overload (safety envelope check)
    double max_correction_rad = 0.087; // 5 degrees max correction deflection
    if (guidance_correction > max_correction_rad) guidance_correction = max_correction_rad;
    if (guidance_correction < -max_correction_rad) guidance_correction = -max_correction_rad;

    return guidance_correction;
}

} // namespace mds
