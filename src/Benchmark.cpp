#include "roverfleet/Benchmark.hpp"
#include "roverfleet/Json.hpp"
#include "roverfleet/Simulation.hpp"

#include <iomanip>
#include <sstream>

namespace roverfleet {

std::vector<BenchmarkRow> Benchmark::runOnMap(const GridMap& map, const std::string& mapName) {
    const std::vector<std::string> algos = { "dijkstra", "astar", "prioritized", "cbs" };
    std::vector<BenchmarkRow> rows;

    for (const auto& algo : algos) {
        // Warm up once for realistic cache timing, then average 3 runs
        (void)Simulation::solveWithAlgorithm(map, algo);
        double sumUs = 0.0;
        MapfSolution last;
        constexpr int runs = 3;
        for (int r = 0; r < runs; ++r) {
            last = Simulation::solveWithAlgorithm(map, algo);
            sumUs += last.planningTimeUs;
        }

        BenchmarkRow row;
        row.mapName = mapName;
        row.algorithm = algo;
        row.deliveredCount = last.deliveredCount;
        row.totalRovers = last.totalRovers;
        row.totalEnergySpent = last.totalEnergySpent;
        row.makespan = last.makespan;
        row.totalNodesExpanded = last.totalNodesExpanded;
        row.conflictsResolved = last.conflictsResolved;
        row.collisionFree = last.collisionFree;
        row.planningTimeUs = sumUs / runs;
        rows.push_back(std::move(row));
    }

    return rows;
}

std::string Benchmark::toJson(const std::vector<BenchmarkRow>& rows) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(2);
    oss << "{\"results\":[";
    for (size_t i = 0; i < rows.size(); ++i) {
        const auto& r = rows[i];
        if (i > 0) oss << ",";
        oss << "{";
        oss << "\"map\":\"" << jsonEscape(r.mapName) << "\",";
        oss << "\"algorithm\":\"" << jsonEscape(r.algorithm) << "\",";
        oss << "\"delivered\":" << r.deliveredCount << ",";
        oss << "\"totalRovers\":" << r.totalRovers << ",";
        oss << "\"energySpent\":" << r.totalEnergySpent << ",";
        oss << "\"makespan\":" << r.makespan << ",";
        oss << "\"nodesExpanded\":" << r.totalNodesExpanded << ",";
        oss << "\"conflictsResolved\":" << r.conflictsResolved << ",";
        oss << "\"collisionFree\":" << (r.collisionFree ? "true" : "false") << ",";
        oss << "\"timeUs\":" << r.planningTimeUs;
        oss << "}";
    }
    oss << "]}";
    return oss.str();
}

std::string Benchmark::toMarkdownTable(const std::vector<BenchmarkRow>& rows) {
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1);
    oss << "| Map | Solver | Delivered | Energy Spent | Makespan | Nodes Expanded | Conflicts Resolved | Collision-Free | Time (us) |\n";
    oss << "| :--- | :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: |\n";
    for (const auto& r : rows) {
        oss << "| " << r.mapName
            << " | `" << r.algorithm << "`"
            << " | " << r.deliveredCount << "/" << r.totalRovers
            << " | " << r.totalEnergySpent
            << " | " << r.makespan
            << " | " << r.totalNodesExpanded
            << " | " << r.conflictsResolved
            << " | " << (r.collisionFree ? "Yes" : "No (Single-Agent)")
            << " | " << r.planningTimeUs << " |\n";
    }
    return oss.str();
}

} // namespace roverfleet
