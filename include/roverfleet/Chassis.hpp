#pragma once

#include <memory>
#include <string>

namespace roverfleet {

class Chassis {
public:
    virtual ~Chassis() = default;

    virtual std::string idName() const = 0;
    virtual std::string displayName() const = 0;
    virtual std::string capabilitySummary() const = 0;

    virtual bool canFly() const { return false; }
    virtual bool canJump() const { return false; }
    virtual bool canSlide() const { return false; }

    virtual std::unique_ptr<Chassis> clone() const = 0;
};

class TrackedChassis : public Chassis {
public:
    std::string idName() const override { return "TRACKED"; }
    std::string displayName() const override { return "Tracked"; }
    std::string capabilitySummary() const override { return "all-terrain baseline"; }
    std::unique_ptr<Chassis> clone() const override { return std::make_unique<TrackedChassis>(*this); }
};

class JumperChassis : public Chassis {
public:
    std::string idName() const override { return "JUMPER"; }
    std::string displayName() const override { return "Jumper"; }
    std::string capabilitySummary() const override { return "vault-jump"; }
    bool canJump() const override { return true; }
    std::unique_ptr<Chassis> clone() const override { return std::make_unique<JumperChassis>(*this); }
};

class HoverChassis : public Chassis {
public:
    std::string idName() const override { return "HOVER"; }
    std::string displayName() const override { return "Hover"; }
    std::string capabilitySummary() const override { return "aerial hover"; }
    bool canFly() const override { return true; }
    std::unique_ptr<Chassis> clone() const override { return std::make_unique<HoverChassis>(*this); }
};

class SledChassis : public Chassis {
public:
    std::string idName() const override { return "SLED"; }
    std::string displayName() const override { return "Sled"; }
    std::string capabilitySummary() const override { return "ballistic slide"; }
    bool canSlide() const override { return true; }
    std::unique_ptr<Chassis> clone() const override { return std::make_unique<SledChassis>(*this); }
};

class AcrobatChassis : public Chassis {
public:
    std::string idName() const override { return "ACROBAT"; }
    std::string displayName() const override { return "Acrobat"; }
    std::string capabilitySummary() const override { return "jump + slide"; }
    bool canJump() const override { return true; }
    bool canSlide() const override { return true; }
    std::unique_ptr<Chassis> clone() const override { return std::make_unique<AcrobatChassis>(*this); }
};

class ChassisFactory {
public:
    static std::unique_ptr<Chassis> create(const std::string& name);
};

} // namespace roverfleet
