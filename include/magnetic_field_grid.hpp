#ifndef MDS_MAGNETIC_FIELD_GRID_HPP
#define MDS_MAGNETIC_FIELD_GRID_HPP

#include <vector>
#include <string>

namespace mds {

/**
 * @struct CoilSegment
 * @brief Representation of an individual electromagnetic coil segment along the launcher.
 */
struct CoilSegment {
    int segment_id = 0;
    int coil_count = 0;
    double max_field_strength_tesla = 0.0;
    double phase_offset_rad = 0.0;
    std::string cooling_status;
};

/**
 * @class MagneticFieldGrid
 * @brief Manages the grid profile of magnetic field intensities and handles interpolations.
 */
class MagneticFieldGrid {
public:
    MagneticFieldGrid();
    ~MagneticFieldGrid() = default;

    /**
     * @brief Load the magnetic array configurations
     * @param config_path Path to magnetic_array.json
     * @return true if successful
     */
    bool load_grid_profile(const std::string& config_path);

    /**
     * @brief Estimate field strength (Tesla) at a specific distance from the breech.
     * @param position_m Distance along the rail in meters
     * @param phase_angle_rad Current excitation phase angle in radians
     * @return Field strength in Tesla
     */
    double interpolate_field_strength(double position_m, double phase_angle_rad) const;

    /**
     * @brief Get segment index for a given position
     * @param position_m Position in meters
     * @return Segment ID
     */
    int get_segment_at_position(double position_m) const;

    /**
     * @brief Fetch segment data by ID
     * @param segment_id The ID of the segment (1-based)
     * @return CoilSegment struct reference
     */
    const CoilSegment& get_segment(int segment_id) const;

    /**
     * @brief Return total number of segments
     */
    size_t get_total_segments() const { return segments_.size(); }

private:
    std::string array_name_;
    std::vector<CoilSegment> segments_;
    double segment_length_m_;
    double total_length_m_;
};

} // namespace mds

#endif // MDS_MAGNETIC_FIELD_GRID_HPP
