#pragma once

#include "roverfleet/Chassis.hpp"
#include "roverfleet/Config.hpp"
#include "roverfleet/Types.hpp"

#include <memory>
#include <string>

namespace roverfleet {

class GridMap;

class Terrain {
public:
    virtual ~Terrain() = default;

    virtual char symbol() const = 0;
    virtual std::string name() const = 0;
    virtual std::string description() const = 0;

    virtual bool isLandable() const { return true; }
    virtual bool isSlippery() const { return false; }
    virtual bool isDeliveryRamp() const { return false; }
    virtual bool isChargingPad() const { return false; }

    virtual StepOutcome evaluateStep(
        const Chassis& chassis,
        Pos from,
        Pos target,
        Direction dir,
        const GridMap& map,
        bool ignoreRovers = true) const = 0;

    virtual std::unique_ptr<Terrain> clone() const = 0;
};

class PlainTerrain : public Terrain {
public:
    char symbol() const override { return '.'; }
    std::string name() const override { return "Plain"; }
    std::string description() const override { return "Flat regolith: 1 energy for all chassis."; }
    StepOutcome evaluateStep(const Chassis&, Pos, Pos target, Direction, const GridMap&, bool) const override;
    std::unique_ptr<Terrain> clone() const override { return std::make_unique<PlainTerrain>(*this); }
};

class DustStormTerrain : public Terrain {
public:
    char symbol() const override { return 'T'; }
    std::string name() const override { return "Dust Storm"; }
    std::string description() const override {
        return "2 energy for ground rovers; Hover is repelled (1 energy, stays put).";
    }
    StepOutcome evaluateStep(const Chassis& chassis, Pos from, Pos target, Direction, const GridMap&, bool) const override;
    std::unique_ptr<Terrain> clone() const override { return std::make_unique<DustStormTerrain>(*this); }
};

class CrateredRockTerrain : public Terrain {
public:
    char symbol() const override { return 'K'; }
    std::string name() const override { return "Cratered Rock"; }
    std::string description() const override {
        return "Tracked/Sled 3, Hover 1. Jump-capable vaults over (2 energy) if landing cell is clear.";
    }
    bool isLandable() const override { return false; }
    StepOutcome evaluateStep(const Chassis& chassis, Pos from, Pos target, Direction dir, const GridMap& map, bool ignoreRovers) const override;
    std::unique_ptr<Terrain> clone() const override { return std::make_unique<CrateredRockTerrain>(*this); }
};

class MethaneLakeTerrain : public Terrain {
public:
    char symbol() const override { return '~'; }
    std::string name() const override { return "Methane Lake"; }
    std::string description() const override { return "Only Hover chassis can cross (1 energy)."; }
    bool isLandable() const override { return false; }
    StepOutcome evaluateStep(const Chassis& chassis, Pos from, Pos target, Direction, const GridMap&, bool) const override;
    std::unique_ptr<Terrain> clone() const override { return std::make_unique<MethaneLakeTerrain>(*this); }
};

class IceCrustTerrain : public Terrain {
public:
    char symbol() const override { return 'I'; }
    std::string name() const override { return "Ice Crust"; }
    std::string description() const override {
        return "Slide-capable glides across contiguous ice (1 energy). Hover 1, others 2.";
    }
    bool isSlippery() const override { return true; }
    StepOutcome evaluateStep(const Chassis& chassis, Pos from, Pos target, Direction dir, const GridMap& map, bool ignoreRovers) const override;
    std::unique_ptr<Terrain> clone() const override { return std::make_unique<IceCrustTerrain>(*this); }
};

class ObstacleTerrain : public Terrain {
public:
    char symbol() const override { return 'X'; }
    std::string name() const override { return "Obstacle"; }
    std::string description() const override { return "Impassable monolith."; }
    bool isLandable() const override { return false; }
    StepOutcome evaluateStep(const Chassis&, Pos, Pos, Direction, const GridMap&, bool) const override;
    std::unique_ptr<Terrain> clone() const override { return std::make_unique<ObstacleTerrain>(*this); }
};

class DeliveryRampTerrain : public Terrain {
public:
    char symbol() const override { return 'H'; }
    std::string name() const override { return "Delivery Ramp"; }
    std::string description() const override { return "Goal docking bay: 1 energy, rover delivers and exits grid."; }
    bool isDeliveryRamp() const override { return true; }
    StepOutcome evaluateStep(const Chassis&, Pos, Pos target, Direction, const GridMap&, bool) const override;
    std::unique_ptr<Terrain> clone() const override { return std::make_unique<DeliveryRampTerrain>(*this); }
};

class LavaTrenchTerrain : public Terrain {
public:
    char symbol() const override { return 'L'; }
    std::string name() const override { return "Lava Trench"; }
    std::string description() const override {
        return "Hover flies over (1 energy); Jump-capable vaults over (2 energy). Others blocked.";
    }
    bool isLandable() const override { return false; }
    StepOutcome evaluateStep(const Chassis& chassis, Pos from, Pos target, Direction dir, const GridMap& map, bool ignoreRovers) const override;
    std::unique_ptr<Terrain> clone() const override { return std::make_unique<LavaTrenchTerrain>(*this); }
};

class ChargingPadTerrain : public Terrain {
public:
    char symbol() const override { return 'C'; }
    std::string name() const override { return "Charging Pad"; }
    std::string description() const override {
        return "Solar recharge station: +12 battery energy (once per pad per rover, 1 step cost).";
    }
    bool isChargingPad() const override { return true; }
    StepOutcome evaluateStep(const Chassis&, Pos, Pos target, Direction, const GridMap&, bool) const override;
    std::unique_ptr<Terrain> clone() const override { return std::make_unique<ChargingPadTerrain>(*this); }
};

class TerrainFactory {
public:
    static std::unique_ptr<Terrain> create(char symbol);
};

} // namespace roverfleet
