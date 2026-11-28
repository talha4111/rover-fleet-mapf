#pragma once

#include "roverfleet/GridMap.hpp"
#include "roverfleet/Types.hpp"

#include <unordered_map>
#include <utility>
#include <vector>

namespace roverfleet {

struct ReservationTable {
    // Vertex reservations: (time -> set of reserved positions)
    std::unordered_map<int, std::vector<Pos>> vertexReserved;
    // Edge reservations: (time -> list of (from, to) already taken by another rover transitioning (time-1)->time)
    std::unordered_map<int, std::vector<std::pair<Pos, Pos>>> edgeReserved;

    bool isVertexFree(int time, Pos p) const;
    bool isEdgeFree(int time, Pos from, Pos to) const;
    void reservePath(const SingleAgentResult& path);
};

class MapfSolver {
public:
    static SingleAgentResult planSpaceTimeAStar(
        const GridMap& map,
        const Rover& rover,
        const std::vector<Constraint>& constraints,
        const ReservationTable* reservations,
        int maxTime);

    static Conflict findFirstConflict(const std::vector<SingleAgentResult>& results);
    static bool verifyCollisionFree(const MapfSolution& solution);

    static MapfSolution solvePrioritized(const GridMap& map);
    static MapfSolution solveCBS(const GridMap& map);
};

} // namespace roverfleet
