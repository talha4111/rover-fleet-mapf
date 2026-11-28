#include "roverfleet/Benchmark.hpp"
#include "roverfleet/GridMap.hpp"
#include "roverfleet/HttpServer.hpp"
#include "roverfleet/Simulation.hpp"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

std::string resolveDirectory(const std::string& folderName, const char* argv0) {
    if (fs::exists(folderName) && fs::is_directory(folderName)) {
        return fs::canonical(folderName).string();
    }
    fs::path exeDir = fs::absolute(argv0).parent_path();
    std::vector<fs::path> candidates = {
        exeDir / folderName,
        exeDir.parent_path() / folderName,
        exeDir.parent_path().parent_path() / folderName
    };
    for (const auto& c : candidates) {
        if (fs::exists(c) && fs::is_directory(c)) {
            return fs::canonical(c).string();
        }
    }
    return folderName;
}

void printUsage(const char* prog) {
    std::cout
        << "RoverFleet-MAPF (C++20 Heterogeneous Multi-Agent Path Finding Engine)\n"
        << "Usage:\n"
        << "  " << prog << " --serve [port]               Start HTTP API & interactive Web Dashboard (default: 8080)\n"
        << "  " << prog << " --solve <map> [--algo cbs]   Solve map with cbs | prioritized | astar | dijkstra\n"
        << "  " << prog << " --benchmark [maps_dir]       Run solver benchmark suite across all maps\n";
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc <= 1) {
        std::string webDir = resolveDirectory("web", argv[0]);
        std::string mapsDir = resolveDirectory("maps", argv[0]);
        roverfleet::HttpServer server(8080, webDir, mapsDir);
        return server.run();
    }

    std::string mode = argv[1];

    try {
        if (mode == "--help" || mode == "-h") {
            printUsage(argv[0]);
            return 0;
        }

        if (mode == "--serve") {
            int port = 8080;
            if (argc >= 3) {
                port = std::stoi(argv[2]);
            }
            std::string webDir = resolveDirectory("web", argv[0]);
            std::string mapsDir = resolveDirectory("maps", argv[0]);
            roverfleet::HttpServer server(port, webDir, mapsDir);
            return server.run();
        }

        if (mode == "--solve") {
            if (argc < 3) {
                std::cerr << "Error: --solve requires a map file path.\n";
                return 1;
            }
            std::string mapPath = argv[2];
            std::string algo = "cbs";
            for (int i = 3; i + 1 < argc; ++i) {
                if (std::string(argv[i]) == "--algo") {
                    algo = argv[i + 1];
                }
            }

            roverfleet::GridMap map = roverfleet::GridMap::fromFile(mapPath);
            roverfleet::MapfSolution sol = roverfleet::Simulation::solveWithAlgorithm(map, algo);

            std::cout << "Algorithm: " << sol.algorithm
                      << " | Delivered: " << sol.deliveredCount << "/" << sol.totalRovers
                      << " | Energy Spent: " << sol.totalEnergySpent
                      << " | Makespan: " << sol.makespan << " ticks"
                      << " | Nodes Expanded: " << sol.totalNodesExpanded
                      << " | Conflicts Resolved: " << sol.conflictsResolved
                      << " | Collision-Free: " << (sol.collisionFree ? "YES" : "NO")
                      << " | Time: " << sol.planningTimeUs << " us\n";

            for (const auto& rr : sol.roverResults) {
                const auto& last = rr.path.back();
                std::cout << "  ROVER " << rr.roverId << " " << rr.chassisName
                          << " END (" << last.pos.x << "," << last.pos.y << ")"
                          << " SPENT " << rr.totalEnergySpent
                          << " REM " << rr.remainingEnergy
                          << " TICKS " << last.time
                          << " STATUS " << (rr.delivered ? "DELIVERED" : "UNREACHABLE") << "\n";
            }
            return 0;
        }

        if (mode == "--benchmark") {
            std::string mapsDir = (argc >= 3) ? argv[2] : resolveDirectory("maps", argv[0]);
            std::vector<fs::path> mapFiles;
            for (const auto& entry : fs::directory_iterator(mapsDir)) {
                if (entry.is_regular_file() && entry.path().extension() == ".map") {
                    mapFiles.push_back(entry.path());
                }
            }
            std::sort(mapFiles.begin(), mapFiles.end());

            std::vector<roverfleet::BenchmarkRow> allRows;
            for (const auto& p : mapFiles) {
                roverfleet::GridMap map = roverfleet::GridMap::fromFile(p.string());
                auto rows = roverfleet::Benchmark::runOnMap(map, p.filename().string());
                allRows.insert(allRows.end(), rows.begin(), rows.end());
            }
            std::cout << roverfleet::Benchmark::toMarkdownTable(allRows);
            return 0;
        }

        printUsage(argv[0]);
        return 1;
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << "\n";
        return 1;
    }
}
