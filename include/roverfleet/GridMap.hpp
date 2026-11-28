#pragma once

#include "roverfleet/Rover.hpp"
#include "roverfleet/Terrain.hpp"
#include "roverfleet/Types.hpp"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace roverfleet {

class GridMap {
private:
    int width_ = 0;
    int height_ = 0;
    int initialEnergy_ = 0;
    std::vector<std::vector<std::unique_ptr<Terrain>>> cells_;
    std::vector<Rover> rovers_;
    std::vector<Pos> deliveryRamps_;
    std::vector<Pos> chargingPads_;
    int maxIceRunLength_ = 1;

    void rebuildCaches();

public:
    GridMap() = default;
    GridMap(int width, int height, int initialEnergy);

    GridMap(const GridMap& other);
    GridMap& operator=(const GridMap& other);
    GridMap(GridMap&&) noexcept = default;
    GridMap& operator=(GridMap&&) noexcept = default;

    static GridMap fromFile(const std::string& filePath);
    static GridMap fromText(const std::string& text, const std::string& sourceName = "inline_map");
    static GridMap generateProcedural(
        int width,
        int height,
        int numRovers,
        int energy,
        uint32_t seed,
        double hazardDensity = 0.35);

    std::string toMapText() const;

    int width() const { return width_; }
    int height() const { return height_; }
    int initialEnergy() const { return initialEnergy_; }

    bool inBounds(Pos p) const;
    const Terrain& terrainAt(Pos p) const;
    bool hasActiveRoverAt(Pos p, int excludeRoverId = -1) const;

    const std::vector<Rover>& rovers() const { return rovers_; }
    std::vector<Rover>& rovers() { return rovers_; }
    const Rover* findRover(int id) const;

    const std::vector<Pos>& deliveryRamps() const { return deliveryRamps_; }
    const std::vector<Pos>& chargingPads() const { return chargingPads_; }
    int chargerIndexAt(Pos p) const;
    int maxIceRunLength() const { return maxIceRunLength_; }

    void setDimensions(int width, int height);
    void setInitialEnergy(int energy) { initialEnergy_ = energy; }
    void setTerrain(Pos p, std::unique_ptr<Terrain> terrain);
    void addRover(Rover rover);
    void finalize();
};

} // namespace roverfleet
