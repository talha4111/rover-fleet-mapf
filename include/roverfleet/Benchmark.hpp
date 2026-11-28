#pragma once

#include "roverfleet/GridMap.hpp"
#include "roverfleet/Types.hpp"

#include <string>
#include <vector>

namespace roverfleet {

struct BenchmarkRow {
    std::string mapName;
    std::string algorithm;
    int deliveredCount = 0;
    int totalRovers = 0;
    int totalEnergySpent = 0;
    int makespan = 0;
    int totalNodesExpanded = 0;
    int conflictsResolved = 0;
    bool collisionFree = false;
    double planningTimeUs = 0.0;
};

class Benchmark {
public:
    static std::vector<BenchmarkRow> runOnMap(const GridMap& map, const std::string& mapName);
    static std::string toJson(const std::vector<BenchmarkRow>& rows);
    static std::string toMarkdownTable(const std::vector<BenchmarkRow>& rows);
};

} // namespace roverfleet
