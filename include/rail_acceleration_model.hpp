 #ifndef MDS_RAIL_ACCELERATION_MODEL_HPP
#define MDS_RAIL_ACCELERATION_MODEL_HPP

#include "magnetic_field_grid.hpp"
#include "payload_dynamics.hpp"
#include <string>

namespace mds {

/**
 * @class RailAccelerationModel
 * @brief Computes electro-magnetic forces acting on the payload and sabot assembly inside the launcher.
 */
class RailAccelerationModel {
public:
    RailAccelerationModel();
    ~RailAccelerationModel() = default;

    /**
     * @brief Initialize accelerator structural specs (rail length, local gravity).
     * @param launch_site_file Path to launch_site.json
     * @return true if successful
     */
    bool initialize(const std::string& launch_site_file);

    /**
     * @brief Computes force and updates state along the rail.
     * @param state Current payload state
     * @param grid The magnetic field grid mapping
     * @param dt Current time step (seconds)
     * @return Resulting electromagnetic force in Newtons
     */
    double calculate_acceleration_step(PayloadState& state, const MagneticFieldGrid& grid, double dt);

    // Getters
    double get_rail_length() const { return rail_length_m_; }
    double get_rail_elevation() const { return rail_elevation_deg_; }
    double get_local_gravity() const { return local_gravity_m_s2_; }

private:
    double rail_length_m_;
    double rail_elevation_deg_;
    double local_gravity_m_s2_;
    double launcher_efficiency_;
    double max_current_amps_;

    /**
     * @brief Fictional calculation of the sychronous force acting on the sabot magnet.
     */
    double compute_lorentz_force(double position, double current, double b_field) const;
};

} // namespace mds

#endif // MDS_RAIL_ACCELERATION_MODEL_HPP
