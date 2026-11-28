#include "roverfleet/Rover.hpp"

#include <algorithm>

namespace roverfleet {

Rover::Rover(int id, std::unique_ptr<Chassis> chassis, Pos startPos, int maxEnergy)
    : id_(id),
      chassis_(std::move(chassis)),
      startPos_(startPos),
      pos_(startPos),
      dir_(Direction::East),
      maxEnergy_(maxEnergy),
      energy_(maxEnergy),
      status_(RoverStatus::Active) {}

Rover::Rover(const Rover& other)
    : id_(other.id_),
      chassis_(other.chassis_ ? other.chassis_->clone() : nullptr),
      startPos_(other.startPos_),
      pos_(other.pos_),
      dir_(other.dir_),
      maxEnergy_(other.maxEnergy_),
      energy_(other.energy_),
      status_(other.status_) {}

Rover& Rover::operator=(const Rover& other) {
    if (this != &other) {
        id_ = other.id_;
        chassis_ = other.chassis_ ? other.chassis_->clone() : nullptr;
        startPos_ = other.startPos_;
        pos_ = other.pos_;
        dir_ = other.dir_;
        maxEnergy_ = other.maxEnergy_;
        energy_ = other.energy_;
        status_ = other.status_;
    }
    return *this;
}

void Rover::setPosAndDir(Pos pos, Direction dir) {
    pos_ = pos;
    dir_ = dir;
}

void Rover::applyEnergyChange(int cost, int gain) {
    energy_ = std::max(0, energy_ - cost);
    if (gain > 0) {
        energy_ = std::min(maxEnergy_, energy_ + gain);
    }
}

void Rover::markDelivered() {
    status_ = RoverStatus::Delivered;
}

void Rover::markOutOfEnergy() {
    status_ = RoverStatus::OutOfEnergy;
}

void Rover::reset() {
    pos_ = startPos_;
    dir_ = Direction::East;
    energy_ = maxEnergy_;
    status_ = RoverStatus::Active;
}

} // namespace roverfleet
