#include "roverfleet/MapfSolver.hpp"
#include "roverfleet/Config.hpp"
#include "roverfleet/PathPlanner.hpp"

#include <algorithm>
#include <chrono>
#include <queue>
#include <unordered_map>
#include <unordered_set>

namespace roverfleet {

namespace {

std::vector<Pos> occupiedCellsAtTick(const SingleAgentResult& res, size_t tick) {
    if (res.path.empty()) {
        return {};
    }
    if (tick >= res.path.size()) {
        // Delivered rovers vacate the grid after their delivery tick; undelivered rovers stay parked.
        if (res.delivered) {
            return {};
        }
        return { res.path.back().pos };
    }
    const PathStep& step = res.path[tick];
    if (tick > 0 && !step.sweptCells.empty()) {
        return step.sweptCells;
    }
    return { step.pos };
}

} // namespace

bool ReservationTable::isVertexFree(int time, Pos p) const {
    auto it = vertexReserved.find(time);
    if (it == vertexReserved.end()) {
        return true;
    }
    for (const Pos& reserved : it->second) {
        if (reserved == p) {
            return false;
        }
    }
    return true;
}

bool ReservationTable::isEdgeFree(int time, Pos from, Pos to) const {
    auto it = edgeReserved.find(time);
    if (it == edgeReserved.end()) {
        return true;
    }
    for (const auto& [rFrom, rTo] : it->second) {
        // Head-on swap between rFrom->rTo and from->to
        if (rFrom == to && rTo == from) {
            return false;
        }
    }
    return true;
}

void ReservationTable::reservePath(const SingleAgentResult& res) {
    if (res.path.empty()) {
        return;
    }
    for (size_t t = 0; t < res.path.size(); ++t) {
        const PathStep& step = res.path[t];
        if (t > 0 && !step.sweptCells.empty()) {
            for (const Pos& cell : step.sweptCells) {
                vertexReserved[static_cast<int>(t)].push_back(cell);
            }
            if (res.path[t - 1].pos != step.pos) {
                edgeReserved[static_cast<int>(t)].push_back({ res.path[t - 1].pos, step.pos });
            }
        } else {
            vertexReserved[static_cast<int>(t)].push_back(step.pos);
            if (t > 0 && res.path[t - 1].pos != step.pos) {
                edgeReserved[static_cast<int>(t)].push_back({ res.path[t - 1].pos, step.pos });
            }
        }
    }
    if (!res.delivered) {
        Pos parked = res.path.back().pos;
        int startT = static_cast<int>(res.path.size());
        for (int t = startT; t <= Config::MAX_SPACETIME_HORIZON; ++t) {
            vertexReserved[t].push_back(parked);
        }
    }
}

SingleAgentResult MapfSolver::planSpaceTimeAStar(
    const GridMap& map,
    const Rover& rover,
    const std::vector<Constraint>& constraints,
    const ReservationTable* reservations,
    int maxTime) {

    auto tStart = std::chrono::steady_clock::now();

    SingleAgentResult result;
    result.roverId = rover.id();
    result.chassisName = rover.chassis().idName();

    // Index constraints for fast O(1) lookup per tick
    std::unordered_map<int, std::vector<Constraint>> constraintsByTime;
    for (const auto& c : constraints) {
        if (c.roverId == rover.id()) {
            constraintsByTime[c.time].push_back(c);
        }
    }

    auto hasVertexConstraint = [&](int t, Pos p) {
        auto it = constraintsByTime.find(t);
        if (it != constraintsByTime.end()) {
            for (const auto& c : it->second) {
                if (!c.isEdge && c.cell == p) return true;
            }
        }
        if (reservations && !reservations->isVertexFree(t, p)) return true;
        return false;
    };

    auto hasEdgeConstraint = [&](int t, Pos from, Pos to) {
        auto it = constraintsByTime.find(t);
        if (it != constraintsByTime.end()) {
            for (const auto& c : it->second) {
                if (c.isEdge && c.fromCell == from && c.cell == to) return true;
            }
        }
        if (reservations && !reservations->isEdgeFree(t, from, to)) return true;
        return false;
    };

    struct Node {
        Pos pos{};
        int time = 0;
        uint16_t mask = 0;
        int g = 0;
        int h = 0;
        int remE = 0;
        int parentIdx = -1;
        Direction dir = Direction::East;
        std::vector<Pos> sweptCells;
        std::string note;
        int energyDelta = 0;
    };

    struct QueueEntry {
        int f = 0;
        int time = 0;
        int g = 0;
        int idx = 0;
        bool operator>(const QueueEntry& other) const {
            if (f != other.f) return f > other.f;
            if (time + hDiffHack() != other.time + other.hDiffHack()) {
                return time > other.time;
            }
            return g > other.g;
        }
        int hDiffHack() const { return 0; }
    };

    // Prioritize by minimal energy first, then earliest delivery tick
    struct SpaceTimeQueueCmp {
        bool operator()(const QueueEntry& a, const QueueEntry& b) const {
            if (a.f != b.f) return a.f > b.f;
            if (a.time != b.time) return a.time > b.time;
            return a.g > b.g;
        }
    };

    std::vector<Node> nodes;
    nodes.reserve(1024);

    Node root;
    root.pos = rover.startPos();
    root.time = 0;
    root.mask = 0;
    root.g = 0;
    root.h = PathPlanner::admissibleHeuristic(map, rover.chassis(), root.pos);
    root.remE = rover.maxEnergy();
    root.note = "start";
    nodes.push_back(root);

    std::priority_queue<QueueEntry, std::vector<QueueEntry>, SpaceTimeQueueCmp> pq;
    pq.push({ root.g + root.h, 0, 0, 0 });

    // State key: (cellIdx, time, mask) -> Pareto frontier of (g, remE)
    auto makeKey = [&](Pos p, int t, uint16_t mask) -> uint64_t {
        uint64_t cellIdx = static_cast<uint64_t>(p.y * map.width() + p.x);
        return (cellIdx << 28) | (static_cast<uint64_t>(t & 0xFFF) << 16) | static_cast<uint64_t>(mask);
    };
    std::unordered_map<uint64_t, std::vector<std::pair<int, int>>> pareto;
    pareto[makeKey(root.pos, 0, 0)].push_back({ 0, root.remE });

    std::unordered_set<Pos> exploredSet;
    int goalIdx = -1;
    const Direction dirs[4] = { Direction::East, Direction::South, Direction::West, Direction::North };

    while (!pq.empty() && result.nodesExpanded < Config::MAX_SEARCH_EXPANSIONS) {
        QueueEntry top = pq.top();
        pq.pop();

        const Node cur = nodes[top.idx];

        bool dominated = false;
        const auto& frontier = pareto[makeKey(cur.pos, cur.time, cur.mask)];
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

        if (cur.time >= maxTime) {
            continue;
        }

        int nextTime = cur.time + 1;

        auto tryPushState = [&](Pos landingPos, uint16_t nextMask, int nextG, int nextRemE,
                                Direction moveDir, std::vector<Pos> swept, std::string note, int delta) {
            uint64_t key = makeKey(landingPos, nextTime, nextMask);
            auto& cellPareto = pareto[key];
            for (const auto& [bg, br] : cellPareto) {
                if (bg <= nextG && br >= nextRemE) {
                    return;
                }
            }
            cellPareto.erase(
                std::remove_if(cellPareto.begin(), cellPareto.end(), [&](const auto& pair) {
                    return nextG <= pair.first && nextRemE >= pair.second;
                }),
                cellPareto.end());
            cellPareto.push_back({ nextG, nextRemE });

            Node nxt;
            nxt.pos = landingPos;
            nxt.time = nextTime;
            nxt.mask = nextMask;
            nxt.g = nextG;
            nxt.h = PathPlanner::admissibleHeuristic(map, rover.chassis(), landingPos);
            nxt.remE = nextRemE;
            nxt.parentIdx = top.idx;
            nxt.dir = moveDir;
            nxt.sweptCells = std::move(swept);
            nxt.note = std::move(note);
            nxt.energyDelta = delta;

            int newIdx = static_cast<int>(nodes.size());
            nodes.push_back(std::move(nxt));
            pq.push({ nodes[newIdx].g + nodes[newIdx].h, nextTime, nodes[newIdx].g, newIdx });
        };

        // Action 1: WAIT at current cell (0 energy)
        if (!hasVertexConstraint(nextTime, cur.pos)) {
            tryPushState(
                cur.pos, cur.mask, cur.g + Config::WAIT_ENERGY_COST, cur.remE,
                cur.dir, { cur.pos }, "waited for traffic clearance", 0);
        }

        // Action 2: Move in 4 cardinal directions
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

            // Check vertex constraints & reservations on landing cell and all intermediate swept cells
            bool blocked = false;
            if (out.sweptCells.empty()) {
                if (hasVertexConstraint(nextTime, out.landingPos)) {
                    blocked = true;
                }
            } else {
                for (const Pos& cell : out.sweptCells) {
                    if (hasVertexConstraint(nextTime, cell)) {
                        blocked = true;
                        break;
                    }
                }
            }
            if (!blocked && hasEdgeConstraint(nextTime, cur.pos, out.landingPos)) {
                blocked = true;
            }
            if (blocked) {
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

            tryPushState(
                out.landingPos, nextMask, cur.g + out.energyCost, nextRemE,
                d, std::move(out.sweptCells), std::move(out.note), actualGain - out.energyCost);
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
            step.time = n.time;
            step.pos = n.pos;
            step.dir = (t == 0) ? Direction::East : n.dir;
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
        stay.actionNote = "no collision-free path found";
        result.path.push_back(std::move(stay));
    }

    return result;
}

Conflict MapfSolver::findFirstConflict(const std::vector<SingleAgentResult>& results) {
    size_t maxT = 0;
    for (const auto& r : results) {
        if (r.path.size() > maxT) {
            maxT = r.path.size();
        }
    }

    for (size_t t = 1; t < maxT; ++t) {
        for (size_t i = 0; i < results.size(); ++i) {
            std::vector<Pos> cellsI = occupiedCellsAtTick(results[i], t);
            if (cellsI.empty()) continue;

            for (size_t j = i + 1; j < results.size(); ++j) {
                std::vector<Pos> cellsJ = occupiedCellsAtTick(results[j], t);
                if (cellsJ.empty()) continue;

                // Vertex / sweep overlap check
                for (const Pos& ci : cellsI) {
                    for (const Pos& cj : cellsJ) {
                        if (ci == cj) {
                            Conflict c;
                            c.rover1 = results[i].roverId;
                            c.rover2 = results[j].roverId;
                            c.time = static_cast<int>(t);
                            c.cell = ci;
                            c.isEdge = false;
                            c.valid = true;
                            return c;
                        }
                    }
                }

                // Edge-swap conflict check between t-1 and t
                if (t < results[i].path.size() && t < results[j].path.size()) {
                    Pos fromI = results[i].path[t - 1].pos;
                    Pos toI = results[i].path[t].pos;
                    Pos fromJ = results[j].path[t - 1].pos;
                    Pos toJ = results[j].path[t].pos;

                    if (fromI != toI && fromJ != toJ && fromI == toJ && toI == fromJ) {
                        Conflict c;
                        c.rover1 = results[i].roverId;
                        c.rover2 = results[j].roverId;
                        c.time = static_cast<int>(t);
                        c.cell = toI;
                        c.cell2 = fromI;
                        c.isEdge = true;
                        c.valid = true;
                        return c;
                    }
                }
            }
        }
    }

    return Conflict{};
}

bool MapfSolver::verifyCollisionFree(const MapfSolution& solution) {
    return !findFirstConflict(solution.roverResults).valid;
}

MapfSolution MapfSolver::solvePrioritized(const GridMap& map) {
    auto tStart = std::chrono::steady_clock::now();

    MapfSolution sol;
    sol.algorithm = "prioritized";
    sol.totalRovers = static_cast<int>(map.rovers().size());

    // Priority heuristic: rovers with fewer path options / longer baseline go first
    struct OrderItem {
        size_t index;
        int baselineEnergy;
        int roverId;
    };
    std::vector<OrderItem> order;
    for (size_t i = 0; i < map.rovers().size(); ++i) {
        SingleAgentResult base = PathPlanner::planSingleAgent(map, map.rovers()[i], true);
        int score = base.delivered ? base.totalEnergySpent : 100000;
        order.push_back({ i, score, map.rovers()[i].id() });
    }
    std::sort(order.begin(), order.end(), [](const OrderItem& a, const OrderItem& b) {
        if (a.baselineEnergy != b.baselineEnergy) return a.baselineEnergy > b.baselineEnergy;
        return a.roverId < b.roverId;
    });

    ReservationTable reservations;
    std::vector<SingleAgentResult> orderedResults(map.rovers().size());
    std::vector<Constraint> emptyConstraints;

    int maxHorizon = std::min(Config::MAX_SPACETIME_HORIZON, map.width() + map.height() + 20);

    for (const auto& item : order) {
        SingleAgentResult res = planSpaceTimeAStar(
            map, map.rovers()[item.index], emptyConstraints, &reservations, maxHorizon);
        reservations.reservePath(res);
        orderedResults[item.index] = std::move(res);
    }

    for (auto& res : orderedResults) {
        if (res.delivered) {
            ++sol.deliveredCount;
        }
        sol.totalEnergySpent += res.totalEnergySpent;
        sol.totalRemainingEnergy += res.remainingEnergy;
        sol.totalNodesExpanded += res.nodesExpanded;
        if (!res.path.empty()) {
            sol.makespan = std::max(sol.makespan, res.path.back().time);
        }
    }

    sol.roverResults = std::move(orderedResults);
    sol.allDelivered = (sol.deliveredCount == sol.totalRovers);
    sol.collisionFree = verifyCollisionFree(sol);

    auto tEnd = std::chrono::steady_clock::now();
    sol.planningTimeUs = std::chrono::duration<double, std::micro>(tEnd - tStart).count();
    return sol;
}

MapfSolution MapfSolver::solveCBS(const GridMap& map) {
    auto tStart = std::chrono::steady_clock::now();

    struct CTNode {
        std::vector<Constraint> constraints;
        std::vector<SingleAgentResult> paths;
        int sumEnergy = 0;
        int makespan = 0;
        int delivered = 0;
        int conflictCount = 0;
        int conflictsResolved = 0;

        void recomputeCost() {
            sumEnergy = 0;
            makespan = 0;
            delivered = 0;
            for (const auto& p : paths) {
                sumEnergy += p.totalEnergySpent;
                if (p.delivered) ++delivered;
                if (!p.path.empty()) {
                    makespan = std::max(makespan, p.path.back().time);
                }
            }
            conflictCount = 0;
            size_t maxT = 0;
            for (const auto& p : paths) maxT = std::max(maxT, p.path.size());
            for (size_t t = 1; t < maxT; ++t) {
                for (size_t i = 0; i < paths.size(); ++i) {
                    auto ci = occupiedCellsAtTick(paths[i], t);
                    if (ci.empty()) continue;
                    for (size_t j = i + 1; j < paths.size(); ++j) {
                        auto cj = occupiedCellsAtTick(paths[j], t);
                        if (cj.empty()) continue;
                        bool hit = false;
                        for (const Pos& a : ci) {
                            for (const Pos& b : cj) {
                                if (a == b) { hit = true; break; }
                            }
                            if (hit) break;
                        }
                        if (!hit && t < paths[i].path.size() && t < paths[j].path.size()) {
                            Pos fI = paths[i].path[t - 1].pos, tI = paths[i].path[t].pos;
                            Pos fJ = paths[j].path[t - 1].pos, tJ = paths[j].path[t].pos;
                            if (fI != tI && fJ != tJ && fI == tJ && tI == fJ) hit = true;
                        }
                        if (hit) ++conflictCount;
                    }
                }
            }
        }
    };

    struct CTNodePtrCmp {
        bool operator()(const CTNode& a, const CTNode& b) const {
            if (a.delivered != b.delivered) return a.delivered < b.delivered;
            if (a.sumEnergy != b.sumEnergy) return a.sumEnergy > b.sumEnergy;
            if (a.makespan != b.makespan) return a.makespan > b.makespan;
            return a.conflictCount > b.conflictCount;
        }
    };

    const auto& rovers = map.rovers();
    int maxHorizon = std::min(Config::MAX_SPACETIME_HORIZON, map.width() + map.height() + 20);
    int totalNodesExpanded = 0;

    CTNode root;
    root.paths.resize(rovers.size());
    for (size_t i = 0; i < rovers.size(); ++i) {
        root.paths[i] = planSpaceTimeAStar(map, rovers[i], root.constraints, nullptr, maxHorizon);
        totalNodesExpanded += root.paths[i].nodesExpanded;
    }
    root.recomputeCost();

    std::priority_queue<CTNode, std::vector<CTNode>, CTNodePtrCmp> open;
    open.push(std::move(root));

    int ctNodesExpanded = 0;

    while (!open.empty() && ctNodesExpanded < Config::MAX_CBS_NODES) {
        CTNode cur = std::move(const_cast<CTNode&>(open.top()));
        open.pop();
        ++ctNodesExpanded;

        Conflict conflict = findFirstConflict(cur.paths);
        if (!conflict.valid) {
            auto tEnd = std::chrono::steady_clock::now();

            MapfSolution sol;
            sol.algorithm = "cbs";
            sol.totalRovers = static_cast<int>(rovers.size());
            sol.deliveredCount = cur.delivered;
            sol.allDelivered = (cur.delivered == sol.totalRovers);
            sol.totalEnergySpent = cur.sumEnergy;
            sol.makespan = cur.makespan;
            sol.totalNodesExpanded = totalNodesExpanded;
            sol.conflictsResolved = cur.conflictsResolved;
            sol.ctNodesExpanded = ctNodesExpanded;
            sol.planningTimeUs = std::chrono::duration<double, std::micro>(tEnd - tStart).count();
            for (const auto& p : cur.paths) {
                sol.totalRemainingEnergy += p.remainingEnergy;
            }
            sol.roverResults = std::move(cur.paths);
            sol.collisionFree = verifyCollisionFree(sol);
            return sol;
        }

        // Branch on both conflicting rovers
        const int targetRovers[2] = { conflict.rover1, conflict.rover2 };
        for (int branchIdx = 0; branchIdx < 2; ++branchIdx) {
            int rId = targetRovers[branchIdx];
            size_t roverVecIdx = 0;
            bool foundRover = false;
            for (size_t i = 0; i < rovers.size(); ++i) {
                if (rovers[i].id() == rId) {
                    roverVecIdx = i;
                    foundRover = true;
                    break;
                }
            }
            if (!foundRover) continue;

            CTNode child;
            child.constraints = cur.constraints;
            child.paths = cur.paths;
            child.conflictsResolved = cur.conflictsResolved + 1;

            Constraint c;
            c.roverId = rId;
            c.time = conflict.time;
            if (conflict.isEdge) {
                c.isEdge = true;
                if (branchIdx == 0) {
                    c.cell = conflict.cell;
                    c.fromCell = conflict.cell2;
                } else {
                    c.cell = conflict.cell2;
                    c.fromCell = conflict.cell;
                }
            } else {
                c.isEdge = false;
                c.cell = conflict.cell;
            }
            child.constraints.push_back(c);

            SingleAgentResult replanned = planSpaceTimeAStar(
                map, rovers[roverVecIdx], child.constraints, nullptr, maxHorizon);
            totalNodesExpanded += replanned.nodesExpanded;

            if (!replanned.delivered && cur.paths[roverVecIdx].delivered) {
                continue;
            }

            child.paths[roverVecIdx] = std::move(replanned);
            child.recomputeCost();
            open.push(std::move(child));
        }
    }

    // Fallback to prioritized planning if CBS constraint tree hits node limit
    MapfSolution fallback = solvePrioritized(map);
    fallback.algorithm = "cbs";
    fallback.ctNodesExpanded = ctNodesExpanded;
    fallback.totalNodesExpanded += totalNodesExpanded;
    auto tEnd = std::chrono::steady_clock::now();
    fallback.planningTimeUs = std::chrono::duration<double, std::micro>(tEnd - tStart).count();
    return fallback;
}

} // namespace roverfleet
