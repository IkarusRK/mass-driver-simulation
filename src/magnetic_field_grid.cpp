#include "magnetic_field_grid.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <cmath>

namespace mds {

MagneticFieldGrid::MagneticFieldGrid()
    : array_name_("UNKNOWN"), segment_length_m_(708.33), total_length_m_(8500.0) {}

bool MagneticFieldGrid::load_grid_profile(const std::string& config_path) {
    std::ifstream file(config_path);
    if (!file.is_open()) {
        std::cerr << "[ERROR] [MagneticFieldGrid] Failed to open magnetic array configuration: " << config_path << std::endl;
        return false;
    }

    segments_.clear();

    std::string line;
    CoilSegment current_segment;
    bool in_segment_object = false;

    while (std::getline(file, line)) {
        if (line.find("array_name") != std::string::npos) {
            size_t start = line.find(":") + 2;
            size_t end = line.find(",", start);
            if (end != std::string::npos) {
                array_name_ = line.substr(start + 1, end - start - 2);
            }
        } else if (line.find("{") != std::string::npos) {
            in_segment_object = true;
            current_segment = CoilSegment();
        } else if (line.find("}") != std::string::npos && in_segment_object) {
            if (current_segment.segment_id > 0) {
                segments_.push_back(current_segment);
            }
            in_segment_object = false;
        } else if (in_segment_object) {
            if (line.find("segment_id") != std::string::npos) {
                current_segment.segment_id = std::stoi(line.substr(line.find(":") + 1));
            } else if (line.find("coil_count") != std::string::npos) {
                current_segment.coil_count = std::stoi(line.substr(line.find(":") + 1));
            } else if (line.find("max_field_strength_tesla") != std::string::npos) {
                current_segment.max_field_strength_tesla = std::stod(line.substr(line.find(":") + 1));
            } else if (line.find("phase_offset_rad") != std::string::npos) {
                current_segment.phase_offset_rad = std::stod(line.substr(line.find(":") + 1));
            } else if (line.find("cooling_status") != std::string::npos) {
                size_t start = line.find(":") + 2;
                size_t end = line.find("\"", start + 1);
                if (end != std::string::npos) {
                    current_segment.cooling_status = line.substr(start + 1, end - start - 1);
                }
            }
        }
    }

    if (!segments_.empty()) {
        segment_length_m_ = total_length_m_ / static_cast<double>(segments_.size());
    }

    std::cout << "[INFO] [MagneticFieldGrid] Array: " << array_name_ 
              << " loaded with " << segments_.size() << " active coil segments." << std::endl;
    return true;
}

int MagneticFieldGrid::get_segment_at_position(double position_m) const {
    if (position_m < 0.0) return 1;
    if (position_m >= total_length_m_) return static_cast<int>(segments_.size());
    
    int segment_id = static_cast<int>(position_m / segment_length_m_) + 1;
    return std::min(segment_id, static_cast<int>(segments_.size()));
}

const CoilSegment& MagneticFieldGrid::get_segment(int segment_id) const {
    if (segment_id < 1 || segment_id > static_cast<int>(segments_.size())) {
        static CoilSegment default_segment;
        return default_segment;
    }
    return segments_[segment_id - 1];
}

double MagneticFieldGrid::interpolate_field_strength(double position_m, double phase_angle_rad) const {
    if (segments_.empty() || position_m < 0.0 || position_m >= total_length_m_) {
        return 0.0;
    }

    int active_seg_idx = get_segment_at_position(position_m) - 1;
    const CoilSegment& active_seg = segments_[active_seg_idx];

    // Local position within the specific segment (0.0 to segment_length_m_)
    double local_pos = position_m - (active_seg_idx * segment_length_m_);
    
    // Theoretical spatial distribution: Sinusoidal field along coil loops.
    // Includes coil phase synchronization alignment.
    double spatial_frequency = (2.0 * M_PI) / (segment_length_m_ / active_seg.coil_count);
    double spatial_component = std::sin(spatial_frequency * local_pos - phase_angle_rad + active_seg.phase_offset_rad);
    
    // Reduce power if superconducting coils are degrading
    double health_factor = 1.0;
    if (active_seg.cooling_status == "CRITICAL_COOLANT_LOW") {
        health_factor = 0.85; // 15% field degradation
    } else if (active_seg.cooling_status == "DEGRADED") {
        health_factor = 0.50;
    }

    return active_seg.max_field_strength_tesla * spatial_component * health_factor;
}

} // namespace mds
