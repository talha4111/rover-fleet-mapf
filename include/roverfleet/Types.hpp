#pragma once

#include <cstdint>
#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

namespace roverfleet {

struct Pos {
    int x = 0;
    int y = 0;

    constexpr Pos() = default;
    constexpr Pos(int xVal, int yVal) : x(xVal), y(yVal) {}

    constexpr bool operator==(const Pos& other) const {
        return x == other.x && y == other.y;
    }

    constexpr bool operator!=(const Pos& other) const {
        return !(*this == other);
    }

    constexpr bool operator<(const Pos& other) const {
        return (y != other.y) ? (y < other.y) : (x < other.x);
    }
};

enum class Direction {
    East,
    South,
    West,
    North
};

enum class RoverStatus {
    Active,
    Delivered,
    OutOfEnergy
};

inline constexpr Pos stepPos(Pos from, Direction dir, int steps = 1) {
    switch (dir) {
        case Direction::East:  return Pos(from.x + steps, from.y);
        case Direction::South: return Pos(from.x, from.y + steps);
        case Direction::West:  return Pos(from.x - steps, from.y);
        case Direction::North: return Pos(from.x, from.y - steps);
    }
    return from;
}

inline std::string dirToString(Direction dir) {
    switch (dir) {
        case Direction::East:  return "E";
        case Direction::South: return "S";
        case Direction::West:  return "W";
        case Direction::North: return "N";
    }
    return "E";
}

inline Direction directionBetween(Pos from, Pos to, Direction fallback = Direction::East) {
    int dx = to.x - from.x;
    int dy = to.y - from.y;
    if (dx > 0 && dy == 0) return Direction::East;
    if (dx < 0 && dy == 0) return Direction::West;
    if (dy > 0 && dx == 0) return Direction::South;
    if (dy < 0 && dx == 0) return Direction::North;
    return fallback;
}

inline std::string statusToString(RoverStatus status) {
    switch (status) {
        case RoverStatus::Active:      return "ACTIVE";
        case RoverStatus::Delivered:   return "DELIVERED";
        case RoverStatus::OutOfEnergy: return "OUT_OF_ENERGY";
    }
    return "ACTIVE";
}

struct StepOutcome {
    bool passable = false;
    int energyCost = 0;
    int energyGain = 0;
    Pos landingPos{};
    bool repelled = false;
    bool delivered = false;
    std::vector<Pos> sweptCells;
    std::string note;
};

struct Constraint {
    int roverId = 0;
    int time = 0;
    Pos cell{};
    Pos fromCell{};
    bool isEdge = false;
};

struct Conflict {
    int rover1 = 0;
    int rover2 = 0;
    int time = 0;
    Pos cell{};
    Pos cell2{};
    bool isEdge = false;
    bool valid = false;
};

struct PathStep {
    int time = 0;
    Pos pos{};
    Direction dir = Direction::East;
    int energyAfter = 0;
    int energyDelta = 0;
    bool delivered = false;
    std::vector<Pos> sweptCells;
    std::string actionNote;
};

struct SingleAgentResult {
    int roverId = 0;
    std::string chassisName;
    bool found = false;
    bool delivered = false;
    int totalEnergySpent = 0;
    int remainingEnergy = 0;
    int nodesExpanded = 0;
    double planningTimeUs = 0.0;
    std::vector<PathStep> path;
    std::vector<Pos> exploredOrder;
};

struct MapfSolution {
    std::string algorithm;
    bool allDelivered = false;
    int deliveredCount = 0;
    int totalRovers = 0;
    int totalEnergySpent = 0;
    int totalRemainingEnergy = 0;
    int makespan = 0;
    int totalNodesExpanded = 0;
    int conflictsResolved = 0;
    int ctNodesExpanded = 0;
    double planningTimeUs = 0.0;
    bool collisionFree = true;
    std::vector<SingleAgentResult> roverResults;
};

class MapParseException : public std::runtime_error {
private:
    std::string fileName_;
    int lineNumber_;
    std::string reason_;

public:
    MapParseException(const std::string& fileName, int lineNumber, const std::string& reason)
        : std::runtime_error(
              (lineNumber > 0)
                  ? ("ERROR [" + fileName + " - Line " + std::to_string(lineNumber) + "]: " + reason)
                  : ("ERROR [" + fileName + "]: " + reason)),
          fileName_(fileName),
          lineNumber_(lineNumber),
          reason_(reason) {}

    const std::string& fileName() const noexcept { return fileName_; }
    int lineNumber() const noexcept { return lineNumber_; }
    const std::string& reason() const noexcept { return reason_; }
};

} // namespace roverfleet

namespace std {
template <>
struct hash<roverfleet::Pos> {
    size_t operator()(const roverfleet::Pos& p) const noexcept {
        uint64_t key = (static_cast<uint64_t>(static_cast<uint32_t>(p.x)) << 32) |
                        static_cast<uint32_t>(p.y);
        return std::hash<uint64_t>{}(key);
    }
};
} // namespace std
