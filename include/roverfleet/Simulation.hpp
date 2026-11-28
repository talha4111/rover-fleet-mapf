#pragma once

#include "roverfleet/GridMap.hpp"
#include "roverfleet/Types.hpp"

#include <string>

namespace roverfleet {

class Simulation {
public:
    static MapfSolution solveWithAlgorithm(const GridMap& map, const std::string& algorithm);
    static std::string solutionToJson(const GridMap& map, const MapfSolution& solution);
};

} // namespace roverfleet
