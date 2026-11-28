#pragma once

#include "roverfleet/GridMap.hpp"
#include "roverfleet/Rover.hpp"
#include "roverfleet/Types.hpp"

namespace roverfleet {

class PathPlanner {
public:
    static int admissibleHeuristic(const GridMap& map, const Chassis& chassis, Pos pos);

    // useHeuristic = false -> Dijkstra; useHeuristic = true -> Capability-Aware A*
    static SingleAgentResult planSingleAgent(
        const GridMap& map,
        const Rover& rover,
        bool useHeuristic);

    static MapfSolution solveFleetSingleAgent(
        const GridMap& map,
        bool useHeuristic);
};

} // namespace roverfleet
