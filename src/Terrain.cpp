#include "roverfleet/Terrain.hpp"
#include "roverfleet/GridMap.hpp"

#include <functional>
#include <unordered_map>

namespace roverfleet {

namespace {

StepOutcome evaluateVaultOver(
    Pos target,
    Direction dir,
    const GridMap& map,
    bool ignoreRovers,
    int jumpCost,
    const std::string& hazardLabel) {

    StepOutcome out;
    Pos landing = stepPos(target, dir, 1);
    bool cellFree = ignoreRovers || !map.hasActiveRoverAt(landing);

    if (map.inBounds(landing) && cellFree && map.terrainAt(landing).isLandable()) {
        out.passable = true;
        out.energyCost = jumpCost;
        out.landingPos = landing;
        out.delivered = map.terrainAt(landing).isDeliveryRamp();
        if (map.terrainAt(landing).isChargingPad()) {
            out.energyGain = Config::CHARGING_PAD_RESTORE;
        }
        out.sweptCells = { target, landing };
        out.note = out.delivered
            ? ("vaulted " + hazardLabel + " and delivered")
            : ("vaulted " + hazardLabel);
    } else {
        out.passable = false;
        out.note = "blocked behind " + hazardLabel;
    }
    return out;
}

} // namespace

StepOutcome PlainTerrain::evaluateStep(const Chassis&, Pos, Pos target, Direction, const GridMap&, bool) const {
    StepOutcome out;
    out.passable = true;
    out.energyCost = Config::PLAIN_COST;
    out.landingPos = target;
    out.sweptCells = { target };
    out.note = "moved across plain";
    return out;
}

StepOutcome DustStormTerrain::evaluateStep(
    const Chassis& chassis,
    Pos from,
    Pos target,
    Direction,
    const GridMap&,
    bool) const {

    StepOutcome out;
    if (chassis.canFly()) {
        // Hover rovers cannot penetrate dust storms; planner treats as impassable.
        out.passable = false;
        out.repelled = true;
        out.energyCost = Config::DUST_FLY_COST;
        out.landingPos = from;
        out.note = "repelled by dust storm";
        return out;
    }

    out.passable = true;
    out.energyCost = Config::DUST_STANDARD_COST;
    out.landingPos = target;
    out.sweptCells = { target };
    out.note = "crossed dust storm";
    return out;
}

StepOutcome CrateredRockTerrain::evaluateStep(
    const Chassis& chassis,
    Pos,
    Pos target,
    Direction dir,
    const GridMap& map,
    bool ignoreRovers) const {

    if (chassis.canFly()) {
        StepOutcome out;
        out.passable = true;
        out.energyCost = Config::ROCK_FLY_COST;
        out.landingPos = target;
        out.sweptCells = { target };
        out.note = "flew over cratered rock";
        return out;
    }

    if (chassis.canJump()) {
        return evaluateVaultOver(target, dir, map, ignoreRovers, Config::ROCK_JUMP_COST, "cratered rock");
    }

    StepOutcome out;
    out.passable = true;
    out.energyCost = Config::ROCK_STANDARD_COST;
    out.landingPos = target;
    out.sweptCells = { target };
    out.note = "climbed cratered rock";
    return out;
}

StepOutcome MethaneLakeTerrain::evaluateStep(
    const Chassis& chassis,
    Pos,
    Pos target,
    Direction,
    const GridMap&,
    bool) const {

    StepOutcome out;
    if (chassis.canFly()) {
        out.passable = true;
        out.energyCost = Config::LAKE_FLY_COST;
        out.landingPos = target;
        out.sweptCells = { target };
        out.note = "flew across methane lake";
        return out;
    }

    out.passable = false;
    out.note = "blocked by methane lake";
    return out;
}

StepOutcome IceCrustTerrain::evaluateStep(
    const Chassis& chassis,
    Pos,
    Pos target,
    Direction dir,
    const GridMap& map,
    bool ignoreRovers) const {

    StepOutcome out;
    out.passable = true;

    if (chassis.canFly()) {
        out.energyCost = Config::ICE_FLY_COST;
        out.landingPos = target;
        out.sweptCells = { target };
        out.note = "flew over ice crust";
        return out;
    }

    if (chassis.canSlide()) {
        Pos cur = target;
        out.sweptCells.push_back(cur);
        while (true) {
            Pos next = stepPos(cur, dir, 1);
            if (!map.inBounds(next)) {
                break;
            }
            if (!ignoreRovers && map.hasActiveRoverAt(next)) {
                break;
            }
            if (!map.terrainAt(next).isSlippery()) {
                break;
            }
            cur = next;
            out.sweptCells.push_back(cur);
        }

        out.energyCost = Config::ICE_SLIDE_COST;
        out.landingPos = cur;
        out.note = (out.sweptCells.size() > 1)
            ? ("slid " + std::to_string(out.sweptCells.size()) + " ice cells")
            : "slid across ice crust";
        return out;
    }

    out.energyCost = Config::ICE_STANDARD_COST;
    out.landingPos = target;
    out.sweptCells = { target };
    out.note = "crossed ice crust";
    return out;
}

StepOutcome ObstacleTerrain::evaluateStep(const Chassis&, Pos, Pos, Direction, const GridMap&, bool) const {
    StepOutcome out;
    out.passable = false;
    out.note = "blocked by obstacle";
    return out;
}

StepOutcome DeliveryRampTerrain::evaluateStep(const Chassis&, Pos, Pos target, Direction, const GridMap&, bool) const {
    StepOutcome out;
    out.passable = true;
    out.energyCost = Config::RAMP_COST;
    out.landingPos = target;
    out.delivered = true;
    out.sweptCells = { target };
    out.note = "delivered payload at ramp";
    return out;
}

StepOutcome LavaTrenchTerrain::evaluateStep(
    const Chassis& chassis,
    Pos,
    Pos target,
    Direction dir,
    const GridMap& map,
    bool ignoreRovers) const {

    if (chassis.canFly()) {
        StepOutcome out;
        out.passable = true;
        out.energyCost = Config::LAVA_FLY_COST;
        out.landingPos = target;
        out.sweptCells = { target };
        out.note = "flew over lava trench";
        return out;
    }

    if (chassis.canJump()) {
        return evaluateVaultOver(target, dir, map, ignoreRovers, Config::LAVA_JUMP_COST, "lava trench");
    }

    StepOutcome out;
    out.passable = false;
    out.note = "blocked by lava trench";
    return out;
}

StepOutcome ChargingPadTerrain::evaluateStep(const Chassis&, Pos, Pos target, Direction, const GridMap&, bool) const {
    StepOutcome out;
    out.passable = true;
    out.energyCost = Config::CHARGING_PAD_COST;
    out.energyGain = Config::CHARGING_PAD_RESTORE;
    out.landingPos = target;
    out.sweptCells = { target };
    out.note = "entered solar charging pad";
    return out;
}

std::unique_ptr<Terrain> TerrainFactory::create(char symbol) {
    using Creator = std::function<std::unique_ptr<Terrain>()>;
    static const std::unordered_map<char, Creator> registry = {
        { '.', []() { return std::make_unique<PlainTerrain>(); } },
        { 'T', []() { return std::make_unique<DustStormTerrain>(); } },
        { 'K', []() { return std::make_unique<CrateredRockTerrain>(); } },
        { '~', []() { return std::make_unique<MethaneLakeTerrain>(); } },
        { 'I', []() { return std::make_unique<IceCrustTerrain>(); } },
        { 'X', []() { return std::make_unique<ObstacleTerrain>(); } },
        { 'H', []() { return std::make_unique<DeliveryRampTerrain>(); } },
        { 'L', []() { return std::make_unique<LavaTrenchTerrain>(); } },
        { 'C', []() { return std::make_unique<ChargingPadTerrain>(); } }
    };

    if (symbol >= '1' && symbol <= '9') {
        return std::make_unique<PlainTerrain>();
    }

    auto it = registry.find(symbol);
    if (it != registry.end()) {
        return it->second();
    }
    return nullptr;
}

} // namespace roverfleet
