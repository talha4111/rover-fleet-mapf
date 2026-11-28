#include "roverfleet/Chassis.hpp"
#include "roverfleet/GridMap.hpp"
#include "roverfleet/MapfSolver.hpp"
#include "roverfleet/PathPlanner.hpp"
#include "roverfleet/Simulation.hpp"

#include <cassert>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

using namespace roverfleet;

namespace {

int g_testsPassed = 0;

void check(bool condition, const std::string& msg) {
    if (!condition) {
        std::cerr << "[FAIL] " << msg << "\n";
        std::abort();
    }
    ++g_testsPassed;
}

void testChassisAndTerrainRules() {
    auto map = GridMap::fromText(
        "SIZE 10 1\n"
        "ENERGY 20\n"
        "ROVER 1 ACROBAT\n"
        "MAP\n"
        "1K.L.III.H\n",
        "terrain_test");

    const Rover& acrobat = map.rovers()[0];
    check(acrobat.chassis().canJump() && acrobat.chassis().canSlide() && !acrobat.chassis().canFly(),
          "Acrobat capabilities check");

    // Step 1: vault rock at (1,0) -> lands (2,0)
    StepOutcome rockJump = map.terrainAt(Pos(1, 0)).evaluateStep(
        acrobat.chassis(), Pos(0, 0), Pos(1, 0), Direction::East, map, true);
    check(rockJump.passable && rockJump.landingPos == Pos(2, 0) && rockJump.energyCost == 2,
          "Acrobat vault over CrateredRock");

    // Step 2: vault lava at (3,0) -> lands (4,0)
    StepOutcome lavaJump = map.terrainAt(Pos(3, 0)).evaluateStep(
        acrobat.chassis(), Pos(2, 0), Pos(3, 0), Direction::East, map, true);
    check(lavaJump.passable && lavaJump.landingPos == Pos(4, 0) && lavaJump.energyCost == 2,
          "Acrobat vault over LavaTrench");

    // Step 3: ballistic slide across III at (5..7,0) -> cost 1, swept 3 cells
    StepOutcome iceSlide = map.terrainAt(Pos(5, 0)).evaluateStep(
        acrobat.chassis(), Pos(4, 0), Pos(5, 0), Direction::East, map, true);
    check(iceSlide.passable && iceSlide.landingPos == Pos(7, 0) && iceSlide.energyCost == 1,
          "Acrobat ballistic ice slide landing");
    check(iceSlide.sweptCells.size() == 3, "Ice slide sweptCells count");

    // Hover repelled by DustStorm
    auto dustMap = GridMap::fromText(
        "SIZE 4 1\n"
        "ENERGY 10\n"
        "ROVER 1 HOVER\n"
        "MAP\n"
        "1T.H\n",
        "dust_test");
    StepOutcome dustRepel = dustMap.terrainAt(Pos(1, 0)).evaluateStep(
        dustMap.rovers()[0].chassis(), Pos(0, 0), Pos(1, 0), Direction::East, dustMap, true);
    check(!dustRepel.passable && dustRepel.repelled, "Hover repelled by DustStorm");
}

void testChargingPadDetour() {
    // Direct row along y=0 has rocks costing >20 energy; starting energy is 10 -> impossible directly.
    // Lower row y=1 costs 12 total (1+1+2+2+1+1+1+1+1+1=12 > 10), so rover MUST recharge at C (4,1)!
    auto map = GridMap::fromText(
        "SIZE 11 2\n"
        "ENERGY 10\n"
        "ROVER 1 TRACKED\n"
        "MAP\n"
        "1.KKKKKKKKH\n"
        "..TTC.....H\n",
        "charger_detour_test");

    SingleAgentResult dijk = PathPlanner::planSingleAgent(map, map.rovers()[0], false);
    SingleAgentResult astar = PathPlanner::planSingleAgent(map, map.rovers()[0], true);

    check(dijk.delivered, "Dijkstra finds ChargingPad detour with low starting energy");
    check(astar.delivered, "A* finds ChargingPad detour with low starting energy");
    check(astar.totalEnergySpent == dijk.totalEnergySpent,
          "A* and Dijkstra match optimal energy on ChargingPad detour");
    check(astar.totalEnergySpent > 10,
          "Path genuinely used recharge (gross energy spent > initial 10)");
}

void testAStarAdmissibilityAndOptimality() {
    const std::vector<std::string> mapTexts = {
        "SIZE 12 8\nENERGY 20\nROVER 1 SLED\nROVER 2 TRACKED\nROVER 3 HOVER\nROVER 4 JUMPER\nMAP\n"
        "1.I.TTTT.IIH\n..IK.......H\n2.IK.IIX...H\n..I.K......H\n3...K..III.H\n.........T.H\n4.~~~~IIII.H\n..KKKK...T.H\n",

        "SIZE 14 9\nENERGY 12\nROVER 1 SLED\nROVER 2 TRACKED\nROVER 3 HOVER\nROVER 4 JUMPER\nROVER 5 ACROBAT\nMAP\n"
        "1.IIII..C..IIH\n..XK...X.....H\n2..K..C..K...H\n..X.~~~X.....H\n3..L..~..L...H\n..X....X.....H\n4..L.C.K..L..H\n..X...X......H\n5.K.L..C..IIIH\n",

        "SIZE 12 7\nENERGY 26\nROVER 1 TRACKED\nROVER 2 SLED\nROVER 3 JUMPER\nROVER 4 ACROBAT\nMAP\n"
        ".....X.....H\n1....X.....H\n2....X.....H\n...........H\n3....X.....H\n4....X.....H\n.....X.....H\n",

        "SIZE 18 11\nENERGY 24\nROVER 1 SLED\nROVER 2 TRACKED\nROVER 3 HOVER\nROVER 4 JUMPER\nROVER 5 ACROBAT\nROVER 6 HOVER\nMAP\n"
        "1.III..TT..C..IIIH\n..X..K....X......H\n2...K..I..C..K...H\n....X..~~.X......H\n3..~~~~.L...~..~~H\n..X......X.......H\n4..K..X..K..L....H\n.....C....X......H\n5.K.IIII..L.C.IIIH\n..T....X....T....H\n6...L..~~.L....~~H\n"
    };

    for (size_t m = 0; m < mapTexts.size(); ++m) {
        GridMap map = GridMap::fromText(mapTexts[m], "showcase_" + std::to_string(m));
        for (const auto& rover : map.rovers()) {
            SingleAgentResult d = PathPlanner::planSingleAgent(map, rover, false);
            SingleAgentResult a = PathPlanner::planSingleAgent(map, rover, true);
            check(a.delivered == d.delivered, "A* and Dijkstra reachability agree on showcase map");
            if (d.delivered) {
                check(a.totalEnergySpent == d.totalEnergySpent,
                      "A* optimal energy == Dijkstra optimal energy on showcase map");
                check(a.nodesExpanded <= d.nodesExpanded,
                      "A* expands <= Dijkstra nodes on showcase map");
            }
        }
    }

    // Also verify across 5 procedural seeds for all 5 chassis types
    for (uint32_t seed = 101; seed <= 105; ++seed) {
        GridMap pmap = GridMap::generateProcedural(14, 9, 5, 22, seed, 0.34);
        for (const auto& rover : pmap.rovers()) {
            SingleAgentResult d = PathPlanner::planSingleAgent(pmap, rover, false);
            SingleAgentResult a = PathPlanner::planSingleAgent(pmap, rover, true);
            check(a.delivered == d.delivered, "A* and Dijkstra reachability agree on procedural map");
            if (d.delivered) {
                check(a.totalEnergySpent == d.totalEnergySpent,
                      "A* optimal energy == Dijkstra on procedural map");
                check(a.nodesExpanded <= d.nodesExpanded,
                      "A* expands <= Dijkstra nodes on procedural map");
            }
        }
    }
}

void testCBSAndPrioritizedCollisionFree() {
    auto bottleneck = GridMap::fromText(
        "SIZE 12 7\nENERGY 26\nROVER 1 TRACKED\nROVER 2 SLED\nROVER 3 JUMPER\nROVER 4 ACROBAT\nMAP\n"
        ".....X.....H\n"
        "1....X.....H\n"
        "2....X.....H\n"
        "...........H\n"
        "3....X.....H\n"
        "4....X.....H\n"
        ".....X.....H\n",
        "bottleneck_cbs");

    // Verify single-agent A* DOES have conflicts on bottleneck_cbs
    MapfSolution single = PathPlanner::solveFleetSingleAgent(bottleneck, true);
    check(MapfSolver::findFirstConflict(single.roverResults).valid,
          "Single-agent A* collides at bottleneck before CBS deconfliction");

    MapfSolution cbs = MapfSolver::solveCBS(bottleneck);
    check(cbs.allDelivered, "CBS delivers all rovers through 1-cell bottleneck");
    check(cbs.conflictsResolved >= 1, "CBS resolves at least 1 conflict on bottleneck map");
    check(cbs.collisionFree && MapfSolver::verifyCollisionFree(cbs),
          "CBS solution verified collision-free");

    MapfSolution prio = MapfSolver::solvePrioritized(bottleneck);
    check(prio.collisionFree && MapfSolver::verifyCollisionFree(prio),
          "Prioritized Space-Time A* verified collision-free");

    // Warehouse multi-rover stress test
    auto warehouse = GridMap::fromText(
        "SIZE 18 11\nENERGY 24\n"
        "ROVER 1 SLED\nROVER 2 TRACKED\nROVER 3 HOVER\nROVER 4 JUMPER\nROVER 5 ACROBAT\nROVER 6 HOVER\nMAP\n"
        "1.III..TT..C..IIIH\n..X..K....X......H\n2...K..I..C..K...H\n....X..~~.X......H\n"
        "3..~~~~.L...~..~~H\n..X......X.......H\n4..K..X..K..L....H\n.....C....X......H\n"
        "5.K.IIII..L.C.IIIH\n..T....X....T....H\n6...L..~~.L....~~H\n",
        "warehouse");

    MapfSolution whCbs = MapfSolver::solveCBS(warehouse);
    check(whCbs.collisionFree && MapfSolver::verifyCollisionFree(whCbs),
          "Warehouse CBS verified collision-free");
    MapfSolution whPrio = MapfSolver::solvePrioritized(warehouse);
    check(whPrio.collisionFree && MapfSolver::verifyCollisionFree(whPrio),
          "Warehouse Prioritized verified collision-free");
}

void testParserExceptions() {
    bool threwUnknownTerrain = false;
    try {
        (void)GridMap::fromText(
            "SIZE 4 1\nENERGY 10\nROVER 1 TRACKED\nMAP\n1?.H\n",
            "bad_terrain");
    } catch (const MapParseException& ex) {
        threwUnknownTerrain = (ex.lineNumber() == 5);
    }
    check(threwUnknownTerrain, "MapParseException reports exact line number on unknown terrain");

    bool threwDuplicateRover = false;
    try {
        (void)GridMap::fromText(
            "SIZE 4 2\nENERGY 10\nROVER 1 TRACKED\nMAP\n1..H\n1..H\n",
            "dup_rover");
    } catch (const MapParseException& ex) {
        threwDuplicateRover = (ex.lineNumber() == 6);
    }
    check(threwDuplicateRover, "MapParseException reports exact line number on duplicate rover start");

    // Backward-compatible Turkish keywords check
    auto trMap = GridMap::fromText(
        "BOYUT 6 2\nENERJI 15\nROBOT 1 KIZAKLI\nROBOT 2 AKROBAT\nHARITA\n1.II.H\n2.K..H\n",
        "turkish_compat");
    check(trMap.rovers().size() == 2 && trMap.rovers()[1].chassis().idName() == "ACROBAT",
          "Backward compatibility with Turkish map keywords");
}

} // namespace

int main() {
    testChassisAndTerrainRules();
    testChargingPadDetour();
    testAStarAdmissibilityAndOptimality();
    testCBSAndPrioritizedCollisionFree();
    testParserExceptions();

    std::cout << "All " << g_testsPassed << " assertions passed across RoverFleet-MAPF test suite!\n";
    return 0;
}
