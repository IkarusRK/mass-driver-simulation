#include "payload_dynamics.hpp"
#include "rail_acceleration_model.hpp"
#include "magnetic_field_grid.hpp"
#include "trajectory_solver.hpp"
#include "thermal_stress_model.hpp"
#include "guidance_filter.hpp"
#include "orbital_insertion.hpp"

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <iomanip>

namespace mds {

/**
 * @class SimulationRuntime
 * @brief Orchestrator that manages the timeline integration, triggers calculations in each module,
 *        and writes output logs/telemetry frames.
 */
class SimulationRuntime {
public:
    SimulationRuntime()
        : current_time_s_(0.0),
          time_step_s_(0.005),
          max_duration_s_(420.0),
          solver_drift_cumulative_(0.0) {}

    bool setup(const std::string& profile_json,
               const std::string& payload_json,
               const std::string& site_json,
               const std::string& magnetic_json,
               const std::string& atmo_csv,
               const std::string& gravity_csv) {
        
        std::cout << "[INFO] [Runtime] Starting setup operations..." << std::endl;

        // Load JSON parameters (mock parsing inside sub-modules)
        if (!payload_.initialize(payload_json)) return false;
        if (!launcher_.initialize(site_json)) return false;
        if (!magnetic_grid_.load_grid_profile(magnetic_json)) return false;
        if (!solver_.load_environmental_models(atmo_csv, gravity_csv)) return false;

        thermal_model_.initialize(payload_json);
        filter_.initialize(1e-8, 0.85);

        // Simulated time step from profile
        time_step_s_ = 0.005; 
        max_duration_s_ = 420.0;

        return true;
    }

    void execute_run(const std::string& telemetry_out_csv) {
        std::cout << "[INFO] [Runtime] Executing simulation timeline..." << std::endl;
        std::ofstream csv(telemetry_out_csv);
        if (csv.is_open()) {
            csv << "timestamp_s,position_x_m,velocity_x_m_s,acceleration_x_m_s2,temperature_k,solver_drift\n";
        }

        PayloadState state;
        state.skin_temp_k = 298.15;
        state.spin_stabilization_rpm = 120.0;

        // Phase 1: Launcher Rail Acceleration
        std::cout << "[INFO] [Runtime] --- Starting Magnetic Rail Phase ---" << std::endl;
        double rail_length = launcher_.get_rail_length();
        
        while (state.x < rail_length && current_time_s_ < max_duration_s_) {
            double old_vx = state.vx;
            double f_net = launcher_.calculate_acceleration_step(state, magnetic_grid_, time_step_s_);
            double acc = f_net / payload_.get_total_mass();

            // Evaluate thermal loads and guide rails stress
            double density, temp;
            solver_.get_atmosphere_parameters(state.z, density, temp);
            
            ThermalEnvelopeReport report = thermal_model_.update_thermal_and_stress(state, state.vx, density, time_step_s_);
            
            // Apply thermal changes to payload
            payload_.update_states(state, density, temp, time_step_s_);

            // Output telemetry step
            if (static_cast<int>(current_time_s_ / time_step_s_) % 40 == 0 && csv.is_open()) {
                csv << current_time_s_ << ","
                    << state.x << ","
                    << state.vx << ","
                    << acc << ","
                    << state.skin_temp_k << ","
                    << solver_drift_cumulative_ << "\n";
            }

            current_time_s_ += time_step_s_;
        }

        std::cout << "[INFO] [Runtime] Rail acceleration completed. Muzzle velocity: " 
                  << state.vx << " m/s at t = " << current_time_s_ << " s" << std::endl;

        // Phase 2: Free Flight Atmospheric Ascent & Coast to Apogee
        std::cout << "[INFO] [Runtime] --- Starting Free Flight Phase ---" << std::endl;
        
        // Save muzzle state values
        double muzzle_vel = state.vx;
        state.theta = launcher_.get_rail_elevation() * (M_PI / 180.0);
        state.vx = muzzle_vel * std::cos(state.theta);
        state.vz = muzzle_vel * std::sin(state.theta);

        bool apogee_reached = false;
        double previous_vz = state.vz;

        while (current_time_s_ < max_duration_s_ && !apogee_reached) {
            double drag = solver_.solve_step(state, payload_, time_step_s_, solver_drift_cumulative_);
            double acc = (state.vz - previous_vz) / time_step_s_;
            previous_vz = state.vz;

            double density, temp;
            solver_.get_atmosphere_parameters(state.z, density, temp);
            
            // Update thermal dynamics
            double v_mag = std::sqrt(state.vx * state.vx + state.vz * state.vz);
            ThermalEnvelopeReport report = thermal_model_.update_thermal_and_stress(state, v_mag, density, time_step_s_);
            payload_.update_states(state, density, temp, time_step_s_);

            // Check if vertical velocity flipped sign (reached apogee)
            if (state.vz < 0.0 && previous_vz >= 0.0) {
                apogee_reached = true;
            }

            // Output telemetry step
            if (static_cast<int>(current_time_s_ / time_step_s_) % 100 == 0 && csv.is_open()) {
                csv << current_time_s_ << ","
                    << state.x << ","
                    << v_mag << ","
                    << acc << ","
                    << state.skin_temp_k << ","
                    << solver_drift_cumulative_ << "\n";
            }

            current_time_s_ += time_step_s_;
        }

        std::cout << "[INFO] [Runtime] Apogee altitude reached: " << (state.z / 1000.0) 
                  << " km at t = " << current_time_s_ << " s" << std::endl;

        // Phase 3: Orbital Insertion Estimate
        std::cout << "[INFO] [Runtime] --- Estimating Orbital Insertion ---" << std::endl;
        
        InsertionResult result = insertion_calculator_.estimate_insertion(state, 400.0, 380.0);

        if (csv.is_open()) {
            csv.close();
        }

        std::cout << "[INFO] [Runtime] Executed run completed. Status: " 
                  << (result.success ? "SUCCESS" : "FAILED") << std::endl;
    }

private:
    double current_time_s_;
    double time_step_s_;
    double max_duration_s_;
    double solver_drift_cumulative_;

    PayloadDynamics payload_;
    RailAccelerationModel launcher_;
    MagneticFieldGrid magnetic_grid_;
    TrajectorySolver solver_;
    ThermalStressModel thermal_model_;
    GuidanceFilter filter_;
    OrbitalInsertion insertion_calculator_;
};

// Global function to run the simulation
void run_simulation() {
    SimulationRuntime runtime;
    bool success = runtime.setup(
        "config/simulation_profile.json",
        "config/payload_specs.json",
        "config/launch_site.json",
        "config/magnetic_array.json",
        "data/atmosphere_density.csv",
        "data/earth_gravity_model.csv"
    );
    if (success) {
        runtime.execute_run("data/telemetry_sample.csv");
    } else {
        std::cerr << "[ERROR] [Runtime] Initialization failed." << std::endl;
    }
}

} // namespace mds
