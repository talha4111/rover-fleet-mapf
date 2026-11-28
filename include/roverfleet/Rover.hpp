#pragma once

#include "roverfleet/Chassis.hpp"
#include "roverfleet/Types.hpp"

#include <memory>
#include <string>

namespace roverfleet {

class Rover {
private:
    int id_;
    std::unique_ptr<Chassis> chassis_;
    Pos startPos_;
    Pos pos_;
    Direction dir_;
    int maxEnergy_;
    int energy_;
    RoverStatus status_;

public:
    Rover(int id, std::unique_ptr<Chassis> chassis, Pos startPos, int maxEnergy);

    Rover(const Rover& other);
    Rover& operator=(const Rover& other);
    Rover(Rover&&) noexcept = default;
    Rover& operator=(Rover&&) noexcept = default;

    int id() const { return id_; }
    const Chassis& chassis() const { return *chassis_; }
    Pos startPos() const { return startPos_; }
    Pos pos() const { return pos_; }
    Direction dir() const { return dir_; }
    int maxEnergy() const { return maxEnergy_; }
    int energy() const { return energy_; }
    RoverStatus status() const { return status_; }

    bool isOnMap() const { return status_ != RoverStatus::Delivered; }
    bool isActive() const { return status_ == RoverStatus::Active; }

    void setPosAndDir(Pos pos, Direction dir);
    void applyEnergyChange(int cost, int gain);
    void markDelivered();
    void markOutOfEnergy();
    void reset();
};

} // namespace roverfleet
