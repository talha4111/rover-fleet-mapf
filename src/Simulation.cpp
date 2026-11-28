#include "roverfleet/Simulation.hpp"
#include "roverfleet/Json.hpp"
#include "roverfleet/MapfSolver.hpp"
#include "roverfleet/PathPlanner.hpp"

#include <algorithm>
#include <cctype>
#include <iomanip>
#include <sstream>

namespace roverfleet {

MapfSolution Simulation::solveWithAlgorithm(const GridMap& map, const std::string& algorithm) {
    std::string alg = algorithm;
    std::transform(alg.begin(), alg.end(), alg.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });

    if (alg == "dijkstra") {
        return PathPlanner::solveFleetSingleAgent(map, false);
    }
    if (alg == "astar" || alg == "a*" || alg == "a_star") {
        return PathPlanner::solveFleetSingleAgent(map, true);
    }
    if (alg == "prioritized" || alg == "spacetime" || alg == "space_time") {
        return MapfSolver::solvePrioritized(map);
    }
    return MapfSolver::solveCBS(map);
}

std::string Simulation::solutionToJson(const GridMap& map, const MapfSolution& sol) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    oss << "{";

    // Grid metadata
    oss << "\"map\":{";
    oss << "\"width\":" << map.width() << ",";
    oss << "\"height\":" << map.height() << ",";
    oss << "\"initialEnergy\":" << map.initialEnergy() << ",";
    oss << "\"maxIceRunLength\":" << map.maxIceRunLength() << ",";
    oss << "\"mapText\":\"" << jsonEscape(map.toMapText()) << "\",";
    oss << "\"grid\":[";
    for (int y = 0; y < map.height(); ++y) {
        if (y > 0) oss << ",";
        oss << "\"";
        for (int x = 0; x < map.width(); ++x) {
            oss << jsonEscape(std::string(1, map.terrainAt(Pos(x, y)).symbol()));
        }
        oss << "\"";
    }
    oss << "],";
    oss << "\"rovers\":[";
    for (size_t i = 0; i < map.rovers().size(); ++i) {
        const auto& r = map.rovers()[i];
        if (i > 0) oss << ",";
        oss << "{";
        oss << "\"id\":" << r.id() << ",";
        oss << "\"chassis\":\"" << jsonEscape(r.chassis().idName()) << "\",";
        oss << "\"displayName\":\"" << jsonEscape(r.chassis().displayName()) << "\",";
        oss << "\"capabilities\":\"" << jsonEscape(r.chassis().capabilitySummary()) << "\",";
        oss << "\"canFly\":" << (r.chassis().canFly() ? "true" : "false") << ",";
        oss << "\"canJump\":" << (r.chassis().canJump() ? "true" : "false") << ",";
        oss << "\"canSlide\":" << (r.chassis().canSlide() ? "true" : "false") << ",";
        oss << "\"startX\":" << r.startPos().x << ",";
        oss << "\"startY\":" << r.startPos().y << ",";
        oss << "\"maxEnergy\":" << r.maxEnergy();
        oss << "}";
    }
    oss << "]},";

    // Solution metrics
    oss << "\"solution\":{";
    oss << "\"algorithm\":\"" << jsonEscape(sol.algorithm) << "\",";
    oss << "\"allDelivered\":" << (sol.allDelivered ? "true" : "false") << ",";
    oss << "\"deliveredCount\":" << sol.deliveredCount << ",";
    oss << "\"totalRovers\":" << sol.totalRovers << ",";
    oss << "\"totalEnergySpent\":" << sol.totalEnergySpent << ",";
    oss << "\"totalRemainingEnergy\":" << sol.totalRemainingEnergy << ",";
    oss << "\"makespan\":" << sol.makespan << ",";
    oss << "\"totalNodesExpanded\":" << sol.totalNodesExpanded << ",";
    oss << "\"conflictsResolved\":" << sol.conflictsResolved << ",";
    oss << "\"ctNodesExpanded\":" << sol.ctNodesExpanded << ",";
    oss << "\"planningTimeUs\":" << sol.planningTimeUs << ",";
    oss << "\"collisionFree\":" << (sol.collisionFree ? "true" : "false") << ",";
    oss << "\"roverResults\":[";

    for (size_t i = 0; i < sol.roverResults.size(); ++i) {
        const auto& rr = sol.roverResults[i];
        if (i > 0) oss << ",";
        oss << "{";
        oss << "\"roverId\":" << rr.roverId << ",";
        oss << "\"chassis\":\"" << jsonEscape(rr.chassisName) << "\",";
        oss << "\"found\":" << (rr.found ? "true" : "false") << ",";
        oss << "\"delivered\":" << (rr.delivered ? "true" : "false") << ",";
        oss << "\"totalEnergySpent\":" << rr.totalEnergySpent << ",";
        oss << "\"remainingEnergy\":" << rr.remainingEnergy << ",";
        oss << "\"nodesExpanded\":" << rr.nodesExpanded << ",";
        oss << "\"planningTimeUs\":" << rr.planningTimeUs << ",";

        oss << "\"path\":[";
        for (size_t j = 0; j < rr.path.size(); ++j) {
            const auto& st = rr.path[j];
            if (j > 0) oss << ",";
            oss << "{";
            oss << "\"t\":" << st.time << ",";
            oss << "\"x\":" << st.pos.x << ",";
            oss << "\"y\":" << st.pos.y << ",";
            oss << "\"dir\":\"" << dirToString(st.dir) << "\",";
            oss << "\"energy\":" << st.energyAfter << ",";
            oss << "\"delta\":" << st.energyDelta << ",";
            oss << "\"delivered\":" << (st.delivered ? "true" : "false") << ",";
            oss << "\"note\":\"" << jsonEscape(st.actionNote) << "\",";
            oss << "\"swept\":[";
            for (size_t s = 0; s < st.sweptCells.size(); ++s) {
                if (s > 0) oss << ",";
                oss << "[" << st.sweptCells[s].x << "," << st.sweptCells[s].y << "]";
            }
            oss << "]}";
        }
        oss << "],";

        oss << "\"explored\":[";
        for (size_t k = 0; k < rr.exploredOrder.size(); ++k) {
            if (k > 0) oss << ",";
            oss << "[" << rr.exploredOrder[k].x << "," << rr.exploredOrder[k].y << "]";
        }
        oss << "]";
        oss << "}";
    }
    oss << "]";
    oss << "}";
    oss << "}";
    return oss.str();
}

} // namespace roverfleet
