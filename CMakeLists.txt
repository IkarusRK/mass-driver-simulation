cmake_minimum_required(VERSION 3.12)
project(mass-driver-simulation VERSION 1.0.0 LANGUAGES CXX)

# Set C++ standard properties
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Include directories
include_directories(include)

# Source files
set(SOURCES
    src/main.cpp
    src/guidance_filter.cpp
    src/launch_window.cpp
    src/magnetic_field_grid.cpp
    src/orbital_insertion.cpp
    src/payload_dynamics.cpp
    src/rail_acceleration_model.cpp
    src/simulation_runtime.cpp
    src/thermal_stress_model.cpp
    src/trajectory_solver.cpp
)

# Header files
set(HEADERS
    include/guidance_filter.hpp
    include/magnetic_field_grid.hpp
    include/orbital_insertion.hpp
    include/payload_dynamics.hpp
    include/rail_acceleration_model.hpp
    include/thermal_stress_model.hpp
    include/trajectory_solver.hpp
)

# Add the main simulation executable
add_executable(mass_driver_sim ${SOURCES} ${HEADERS})

# Compiler warnings and options
if(MSVC)
    target_compile_options(mass_driver_sim PRIVATE /W4 /WX)
else()
    target_compile_options(mass_driver_sim PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

# Installation rules (optional)
install(TARGETS mass_driver_sim DESTINATION bin)
install(DIRECTORY config data DESTINATION share/mass_driver_simulation)
