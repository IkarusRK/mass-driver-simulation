/**
 * @file main.cpp
 * @brief Entry point for the Mass Driver Simulation (MDS).
 *        Loads profile configs, initializes models, propagates trajectory,
 *        and outputs telemetry.
 */

#include <iostream>
#include <string>

// Forward declaration of the simulation runner defined in simulation_runtime.cpp
namespace mds {
    void run_simulation();
}

int main(int argc, char* argv[]) {
    std::cout << "==========================================================" << std::endl;
    std::cout << "         MASS DRIVER ORBITAL ACCELERATION SIMULATOR       " << std::endl;
    std::cout << "==========================================================" << std::endl;
    std::cout << "[INFO] [System] Initializing..." << std::endl;

    try {
        // Run the simulation runtime integration pipeline
        mds::run_simulation();
    } catch (const std::exception& e) {
        std::cerr << "[FATAL] [System] Unhandled exception occurred: " << e.what() << std::endl;
        return 1;
    } catch (...) {
        std::cerr << "[FATAL] [System] Unknown critical error occurred." << std::endl;
        return 2;
    }

    std::cout << "==========================================================" << std::endl;
    std::cout << "         SIMULATION RUN TERMINATED SUCCESSFULLY           " << std::endl;
    std::cout << "==========================================================" << std::endl;

    return 0;
}
