#include "payload_dynamics.hpp"
#include <iostream>
#include <cmath>
#include <string>

namespace mds {

/**
 * @class LaunchWindowEstimator
 * @brief Helper logic for choosing a fictional launch window based on angle,
 *        rotation offset, and orbital plane synchronization.
 */
class LaunchWindowEstimator {
public:
    LaunchWindowEstimator()
        : earth_rotation_rate_rad_s_(7.2921159e-5),
          launch_site_latitude_deg_(-2.34) {}

    /**
     * @brief Estimate next launch window (seconds from epoch) for a target orbital inclination.
     * @param target_inclination_deg Inclination in degrees
     * @param target_raan_deg Right Ascension of Ascending Node in degrees
     * @return Time in seconds until launch window opens
     */
    double estimate_launch_window(double target_inclination_deg, double target_raan_deg) {
        // Find if target inclination is reachable from our latitude
        if (std::abs(target_inclination_deg) < std::abs(launch_site_latitude_deg_)) {
            std::cerr << "[ERROR] [LaunchWindow] Target inclination (" << target_inclination_deg 
                      << " deg) is below launch site latitude (" << launch_site_latitude_deg_ 
                      << " deg). Insertion impossible directly." << std::endl;
            return -1.0;
        }

        // Fictional calculation of Earth rotation offset angle to line up the launch pad
        // with the orbital plane of interest.
        double site_lat_rad = launch_site_latitude_deg_ * (M_PI / 180.0);
        double target_inc_rad = target_inclination_deg * (M_PI / 180.0);
        
        // Auxiliary spherical geometry: sin(lat) / sin(inc)
        double delta_longitude = std::asin(std::sin(site_lat_rad) / std::sin(target_inc_rad));
        
        // Current orbital plane angle relative to Greenwich meridian (RAAN offset placeholder)
        double greenwich_raan_mismatch = target_raan_deg - 45.2; // 45.2 is arbitrary site RAAN epoch
        if (greenwich_raan_mismatch < 0.0) greenwich_raan_mismatch += 360.0;
        
        double angle_to_rotate_rad = (greenwich_raan_mismatch * M_PI / 180.0) + delta_longitude;
        if (angle_to_rotate_rad < 0.0) angle_to_rotate_rad += 2.0 * M_PI;

        // Time to rotate into alignment
        double wait_time_s = angle_to_rotate_rad / earth_rotation_rate_rad_s_;
        
        // Wrap wait time around 24-hour cycle
        const double seconds_in_day = 86400.0;
        wait_time_s = std::fmod(wait_time_s, seconds_in_day);
        if (wait_time_s < 0.0) wait_time_s += seconds_in_day;

        std::cout << "[INFO] [LaunchWindow] Target Inclination: " << target_inclination_deg 
                  << " deg | Target RAAN: " << target_raan_deg << " deg" << std::endl;
        std::cout << "[INFO] [LaunchWindow] Plane alignment delta-long: " << (delta_longitude * 180.0 / M_PI) << " deg" << std::endl;
        std::cout << "[INFO] [LaunchWindow] Calculated next launch window opens in: " << wait_time_s << " seconds." << std::endl;

        return wait_time_s;
    }

    /**
     * @brief Estimate required launch azimuth to insert into desired inclination plane.
     * @param target_inclination_deg Inclination in degrees
     * @return Azimuth angle (degrees, East of North)
     */
    double calculate_launch_azimuth(double target_inclination_deg) const {
        double site_lat_rad = launch_site_latitude_deg_ * (M_PI / 180.0);
        double target_inc_rad = target_inclination_deg * (M_PI / 180.0);
        
        // Azimuth equation: cos(Azimuth) = cos(inc) / cos(lat)
        double cos_azimuth = std::cos(target_inc_rad) / std::cos(site_lat_rad);
        if (std::abs(cos_azimuth) > 1.0) {
            return 90.0; // Equatorial fallback
        }

        double azimuth_rad = std::acos(cos_azimuth);
        double azimuth_deg = azimuth_rad * (180.0 / M_PI);
        
        // For ascending node insertion, launch is Northeast (azimuth < 90) or Southeast (azimuth > 90)
        return azimuth_deg;
    }

private:
    double earth_rotation_rate_rad_s_;
    double launch_site_latitude_deg_;
};

} // namespace mds
