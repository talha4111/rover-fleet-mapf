#include "roverfleet/PathPlanner.hpp"
#include "roverfleet/Config.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>
#include <queue>
#include <unordered_map>
#include <unordered_set>

namespace roverfleet {

int PathPlanner::admissibleHeuristic(const GridMap& map, const Chassis& chassis, Pos pos) {
    const auto& ramps = map.deliveryRamps();
    if (ramps.empty()) {
        return 0;
    }

    int minD = std::numeric_limits<int>::max();
    for (const Pos& h : ramps) {
        int d = std::abs(pos.x - h.x) + std::abs(pos.y - h.y);
        if (d < minD) {
            minD = d;
        }
    }
    if (minD == 0) {
        return 0;
    }

    int m = chassis.canSlide() ? std::max(1, map.maxIceRunLength()) : 1;
    // The final move onto a DeliveryRamp (H) cannot slide across H (H is non-slippery)
    // and vault jumps onto H cost 2 for distance 2; hence 1 + ceil((minD - 1) / m) is tight & admissible.
    return 1 + (minD - 1 + m - 1) / m;
}

SingleAgentResult PathPlanner::planSingleAgent(
    const GridMap& map,
    const Rover& rover,
    bool useHeuristic) {

    auto tStart = std::chrono::steady_clock::now();

    SingleAgentResult result;
    result.roverId = rover.id();
    result.chassisName = rover.chassis().idName();

    struct Node {
        Pos pos{};
        uint16_t mask = 0;
        int g = 0;
        int h = 0;
        int remE = 0;
        int parentIdx = -1;
        Direction moveDir = Direction::East;
        std::vector<Pos> sweptCells;
        std::string note;
        int energyDelta = 0;
    };

    struct QueueEntry {
        int f = 0;
        int g = 0;
        int idx = 0;
        bool operator>(const QueueEntry& other) const {
            if (f != other.f) return f > other.f;
            return g > other.g;
        }
    };

    std::vector<Node> nodes;
    nodes.reserve(512);

    Node root;
    root.pos = rover.startPos();
    root.mask = 0;
    root.g = 0;
    root.h = useHeuristic ? admissibleHeuristic(map, rover.chassis(), root.pos) : 0;
    root.remE = rover.maxEnergy();
    root.note = "start";
    nodes.push_back(root);

    std::priority_queue<QueueEntry, std::vector<QueueEntry>, std::greater<QueueEntry>> pq;
    pq.push({ root.g + root.h, 0, 0 });

    // Key: ((y * width + x) << 16) | mask -> Pareto frontier of (g, remE)
    std::unordered_map<uint64_t, std::vector<std::pair<int, int>>> pareto;
    auto makeKey = [&](Pos p, uint16_t mask) -> uint64_t {
        uint64_t cellIdx = static_cast<uint64_t>(p.y * map.width() + p.x);
        return (cellIdx << 16) | static_cast<uint64_t>(mask);
    };
    pareto[makeKey(root.pos, 0)].push_back({ 0, root.remE });

    std::unordered_set<Pos> exploredSet;
    int goalIdx = -1;
    const Direction dirs[4] = { Direction::East, Direction::South, Direction::West, Direction::North };

    while (!pq.empty() && result.nodesExpanded < Config::MAX_SEARCH_EXPANSIONS) {
        QueueEntry top = pq.top();
        pq.pop();

        const Node cur = nodes[top.idx];

        // Check if strictly dominated by a previously settled state
        bool dominated = false;
        const auto& frontier = pareto[makeKey(cur.pos, cur.mask)];
        for (const auto& [bg, br] : frontier) {
            if ((bg < cur.g && br >= cur.remE) || (bg <= cur.g && br > cur.remE)) {
                dominated = true;
                break;
            }
        }
        if (dominated) {
            continue;
        }

        ++result.nodesExpanded;
        if (exploredSet.insert(cur.pos).second) {
            result.exploredOrder.push_back(cur.pos);
        }

        if (map.terrainAt(cur.pos).isDeliveryRamp()) {
            goalIdx = top.idx;
            break;
        }

        for (Direction d : dirs) {
            Pos nextTarget = stepPos(cur.pos, d, 1);
            if (!map.inBounds(nextTarget)) {
                continue;
            }

            StepOutcome out = map.terrainAt(nextTarget).evaluateStep(
                rover.chassis(), cur.pos, nextTarget, d, map, true);

            if (!out.passable || cur.remE < out.energyCost) {
                continue;
            }

            int afterCost = cur.remE - out.energyCost;
            uint16_t nextMask = cur.mask;
            int nextRemE = afterCost;
            int actualGain = 0;

            if (out.energyGain > 0) {
                int padIdx = map.chargerIndexAt(out.landingPos);
                if (padIdx >= 0 && (nextMask & (1u << padIdx)) == 0) {
                    nextMask |= static_cast<uint16_t>(1u << padIdx);
                    nextRemE = std::min(rover.maxEnergy(), afterCost + out.energyGain);
                    actualGain = nextRemE - afterCost;
                }
            }

            int nextG = cur.g + out.energyCost;
            uint64_t nextKey = makeKey(out.landingPos, nextMask);

            auto& cellPareto = pareto[nextKey];
            bool nextDominated = false;
            for (const auto& [bg, br] : cellPareto) {
                if (bg <= nextG && br >= nextRemE) {
                    nextDominated = true;
                    break;
                }
            }
            if (nextDominated) {
                continue;
            }

            // Remove entries dominated by the new state
            cellPareto.erase(
                std::remove_if(cellPareto.begin(), cellPareto.end(), [&](const auto& pair) {
                    return nextG <= pair.first && nextRemE >= pair.second;
                }),
                cellPareto.end());
            cellPareto.push_back({ nextG, nextRemE });

            Node nxt;
            nxt.pos = out.landingPos;
            nxt.mask = nextMask;
            nxt.g = nextG;
            nxt.h = useHeuristic ? admissibleHeuristic(map, rover.chassis(), nxt.pos) : 0;
            nxt.remE = nextRemE;
            nxt.parentIdx = top.idx;
            nxt.moveDir = d;
            nxt.sweptCells = std::move(out.sweptCells);
            nxt.note = std::move(out.note);
            nxt.energyDelta = actualGain - out.energyCost;

            int newIdx = static_cast<int>(nodes.size());
            nodes.push_back(std::move(nxt));
            pq.push({ nodes[newIdx].g + nodes[newIdx].h, nodes[newIdx].g, newIdx });
        }
    }

    auto tEnd = std::chrono::steady_clock::now();
    result.planningTimeUs = std::chrono::duration<double, std::micro>(tEnd - tStart).count();

    if (goalIdx >= 0) {
        std::vector<int> chain;
        for (int idx = goalIdx; idx >= 0; idx = nodes[idx].parentIdx) {
            chain.push_back(idx);
        }
        std::reverse(chain.begin(), chain.end());

        result.found = true;
        result.delivered = true;
        result.totalEnergySpent = nodes[goalIdx].g;
        result.remainingEnergy = nodes[goalIdx].remE;

        for (size_t t = 0; t < chain.size(); ++t) {
            const Node& n = nodes[chain[t]];
            PathStep step;
            step.time = static_cast<int>(t);
            step.pos = n.pos;
            step.dir = (t == 0) ? Direction::East : n.moveDir;
            step.energyAfter = n.remE;
            step.energyDelta = n.energyDelta;
            step.delivered = (t + 1 == chain.size());
            step.sweptCells = n.sweptCells;
            step.actionNote = n.note;
            result.path.push_back(std::move(step));
        }
    } else {
        result.found = false;
        result.delivered = false;
        result.totalEnergySpent = 0;
        result.remainingEnergy = rover.maxEnergy();

        PathStep stay;
        stay.time = 0;
        stay.pos = rover.startPos();
        stay.dir = Direction::East;
        stay.energyAfter = rover.maxEnergy();
        stay.actionNote = "no reachable ramp path";
        result.path.push_back(std::move(stay));
    }

    return result;
}

MapfSolution PathPlanner::solveFleetSingleAgent(const GridMap& map, bool useHeuristic) {
    auto tStart = std::chrono::steady_clock::now();

    MapfSolution sol;
    sol.algorithm = useHeuristic ? "astar" : "dijkstra";
    sol.totalRovers = static_cast<int>(map.rovers().size());

    for (const auto& rover : map.rovers()) {
        SingleAgentResult res = planSingleAgent(map, rover, useHeuristic);
        if (res.delivered) {
            ++sol.deliveredCount;
        }
        sol.totalEnergySpent += res.totalEnergySpent;
        sol.totalRemainingEnergy += res.remainingEnergy;
        sol.totalNodesExpanded += res.nodesExpanded;
        if (!res.path.empty()) {
            sol.makespan = std::max(sol.makespan, res.path.back().time);
        }
        sol.roverResults.push_back(std::move(res));
    }

    sol.allDelivered = (sol.deliveredCount == sol.totalRovers);
    sol.collisionFree = false;

    auto tEnd = std::chrono::steady_clock::now();
    sol.planningTimeUs = std::chrono::duration<double, std::micro>(tEnd - tStart).count();
    return sol;
}

} // namespace roverfleet
