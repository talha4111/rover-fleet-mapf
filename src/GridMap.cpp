#include "roverfleet/GridMap.hpp"
#include "roverfleet/Config.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <map>
#include <random>
#include <sstream>

namespace roverfleet {

namespace {

std::string stripCommentAndTrim(const std::string& line) {
    size_t hashPos = line.find('#');
    std::string cut = (hashPos != std::string::npos) ? line.substr(0, hashPos) : line;

    size_t first = 0;
    while (first < cut.size() && std::isspace(static_cast<unsigned char>(cut[first]))) {
        ++first;
    }
    if (first == cut.size()) {
        return "";
    }
    size_t last = cut.size() - 1;
    while (last > first && std::isspace(static_cast<unsigned char>(cut[last]))) {
        --last;
    }
    return cut.substr(first, last - first + 1);
}

std::vector<std::string> splitTokens(const std::string& line) {
    std::istringstream iss(line);
    std::vector<std::string> tokens;
    std::string tok;
    while (iss >> tok) {
        tokens.push_back(tok);
    }
    return tokens;
}

bool parsePositiveInt(const std::string& str, int& outVal) {
    if (str.empty()) {
        return false;
    }
    for (char c : str) {
        if (!std::isdigit(static_cast<unsigned char>(c))) {
            return false;
        }
    }
    try {
        size_t idx = 0;
        outVal = std::stoi(str, &idx);
        return idx == str.size() && outVal > 0;
    } catch (...) {
        return false;
    }
}

std::string toUpperAscii(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
        return static_cast<char>(std::toupper(c));
    });
    return s;
}

struct RoverHeaderInfo {
    int id = 0;
    std::string chassisName;
    int headerLine = 0;
    bool foundInGrid = false;
    Pos startPos{};
};

} // namespace

GridMap::GridMap(int width, int height, int initialEnergy)
    : width_(width), height_(height), initialEnergy_(initialEnergy) {
    setDimensions(width, height);
}

GridMap::GridMap(const GridMap& other)
    : width_(other.width_),
      height_(other.height_),
      initialEnergy_(other.initialEnergy_),
      rovers_(other.rovers_),
      deliveryRamps_(other.deliveryRamps_),
      chargingPads_(other.chargingPads_),
      maxIceRunLength_(other.maxIceRunLength_) {
    cells_.resize(height_);
    for (int y = 0; y < height_; ++y) {
        cells_[y].resize(width_);
        for (int x = 0; x < width_; ++x) {
            if (other.cells_[y][x]) {
                cells_[y][x] = other.cells_[y][x]->clone();
            }
        }
    }
}

GridMap& GridMap::operator=(const GridMap& other) {
    if (this != &other) {
        width_ = other.width_;
        height_ = other.height_;
        initialEnergy_ = other.initialEnergy_;
        rovers_ = other.rovers_;
        deliveryRamps_ = other.deliveryRamps_;
        chargingPads_ = other.chargingPads_;
        maxIceRunLength_ = other.maxIceRunLength_;

        cells_.clear();
        cells_.resize(height_);
        for (int y = 0; y < height_; ++y) {
            cells_[y].resize(width_);
            for (int x = 0; x < width_; ++x) {
                if (other.cells_[y][x]) {
                    cells_[y][x] = other.cells_[y][x]->clone();
                }
            }
        }
    }
    return *this;
}

void GridMap::setDimensions(int width, int height) {
    width_ = width;
    height_ = height;
    cells_.clear();
    cells_.resize(height_);
    for (int y = 0; y < height_; ++y) {
        cells_[y].resize(width_);
    }
}

void GridMap::setTerrain(Pos p, std::unique_ptr<Terrain> terrain) {
    if (inBounds(p)) {
        cells_[p.y][p.x] = std::move(terrain);
    }
}

void GridMap::addRover(Rover rover) {
    rovers_.push_back(std::move(rover));
}

void GridMap::rebuildCaches() {
    deliveryRamps_.clear();
    chargingPads_.clear();
    int bestIceRun = 1;

    for (int y = 0; y < height_; ++y) {
        int rowIce = 0;
        for (int x = 0; x < width_; ++x) {
            if (!cells_[y][x]) {
                rowIce = 0;
                continue;
            }
            const Terrain& t = *cells_[y][x];
            if (t.isDeliveryRamp()) {
                deliveryRamps_.emplace_back(x, y);
            }
            if (t.isChargingPad()) {
                if (static_cast<int>(chargingPads_.size()) < Config::MAX_CHARGERS_TRACKED) {
                    chargingPads_.emplace_back(x, y);
                }
            }
            if (t.isSlippery()) {
                ++rowIce;
                bestIceRun = std::max(bestIceRun, rowIce);
            } else {
                rowIce = 0;
            }
        }
    }

    for (int x = 0; x < width_; ++x) {
        int colIce = 0;
        for (int y = 0; y < height_; ++y) {
            if (cells_[y][x] && cells_[y][x]->isSlippery()) {
                ++colIce;
                bestIceRun = std::max(bestIceRun, colIce);
            } else {
                colIce = 0;
            }
        }
    }

    maxIceRunLength_ = bestIceRun;
}

void GridMap::finalize() {
    std::sort(rovers_.begin(), rovers_.end(), [](const Rover& a, const Rover& b) {
        return a.id() < b.id();
    });
    rebuildCaches();
}

bool GridMap::inBounds(Pos p) const {
    return p.x >= 0 && p.x < width_ && p.y >= 0 && p.y < height_;
}

const Terrain& GridMap::terrainAt(Pos p) const {
    return *cells_[p.y][p.x];
}

bool GridMap::hasActiveRoverAt(Pos p, int excludeRoverId) const {
    for (const auto& r : rovers_) {
        if (r.id() == excludeRoverId) {
            continue;
        }
        if (r.isOnMap() && r.pos() == p) {
            return true;
        }
    }
    return false;
}

const Rover* GridMap::findRover(int id) const {
    for (const auto& r : rovers_) {
        if (r.id() == id) {
            return &r;
        }
    }
    return nullptr;
}

int GridMap::chargerIndexAt(Pos p) const {
    for (size_t i = 0; i < chargingPads_.size(); ++i) {
        if (chargingPads_[i] == p) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

GridMap GridMap::fromFile(const std::string& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        throw MapParseException(filePath, 0, "Could not open map file.");
    }
    std::ostringstream buffer;
    buffer << file.rdbuf();
    return fromText(buffer.str(), filePath);
}

GridMap GridMap::fromText(const std::string& text, const std::string& sourceName) {
    std::istringstream stream(text);
    bool sizeRead = false;
    bool energyRead = false;
    bool mapStarted = false;

    int width = 0;
    int height = 0;
    int initialEnergy = 0;

    std::map<int, RoverHeaderInfo> declaredRovers;
    GridMap map;

    int mapRowCount = 0;
    int lineNo = 0;
    std::string rawLine;

    while (std::getline(stream, rawLine)) {
        ++lineNo;
        std::string line = stripCommentAndTrim(rawLine);
        if (line.empty()) {
            continue;
        }

        if (!mapStarted) {
            std::vector<std::string> tokens = splitTokens(line);
            if (tokens.empty()) {
                continue;
            }
            std::string key = toUpperAscii(tokens[0]);

            if (key == "SIZE" || key == "BOYUT") {
                if (sizeRead) {
                    throw MapParseException(sourceName, lineNo, "Duplicate SIZE/BOYUT declaration.");
                }
                if (tokens.size() != 3 ||
                    !parsePositiveInt(tokens[1], width) ||
                    !parsePositiveInt(tokens[2], height)) {
                    throw MapParseException(sourceName, lineNo,
                        "Invalid SIZE declaration. Expected: SIZE <width> <height>.");
                }
                if (width > 64 || height > 64) {
                    throw MapParseException(sourceName, lineNo,
                        "Map dimensions exceed maximum supported size (64x64).");
                }
                sizeRead = true;
            } else if (key == "ENERGY" || key == "ENERJI") {
                if (energyRead) {
                    throw MapParseException(sourceName, lineNo, "Duplicate ENERGY/ENERJI declaration.");
                }
                if (tokens.size() != 2 || !parsePositiveInt(tokens[1], initialEnergy)) {
                    throw MapParseException(sourceName, lineNo,
                        "Invalid ENERGY declaration. Expected: ENERGY <positive_integer>.");
                }
                energyRead = true;
            } else if (key == "ROVER" || key == "ROBOT") {
                if (tokens.size() != 3) {
                    throw MapParseException(sourceName, lineNo,
                        "Invalid ROVER declaration. Expected: ROVER <1-9> <CHASSIS>.");
                }
                int id = 0;
                if (!parsePositiveInt(tokens[1], id) ||
                    id < Config::MIN_ROVER_ID ||
                    id > Config::MAX_ROVER_ID) {
                    throw MapParseException(sourceName, lineNo,
                        "Rover ID must be between 1 and 9 (got '" + tokens[1] + "').");
                }
                if (declaredRovers.find(id) != declaredRovers.end()) {
                    throw MapParseException(sourceName, lineNo,
                        "Duplicate ROVER " + std::to_string(id) + " declaration.");
                }
                std::unique_ptr<Chassis> testChassis = ChassisFactory::create(tokens[2]);
                if (!testChassis) {
                    throw MapParseException(sourceName, lineNo,
                        "Unknown rover chassis: '" + tokens[2] + "'.");
                }
                RoverHeaderInfo info;
                info.id = id;
                info.chassisName = tokens[2];
                info.headerLine = lineNo;
                declaredRovers[id] = info;
            } else if (key == "MAP" || key == "HARITA") {
                if (tokens.size() != 1) {
                    throw MapParseException(sourceName, lineNo, "Unexpected tokens on MAP header line.");
                }
                if (!sizeRead) {
                    throw MapParseException(sourceName, lineNo, "SIZE must precede MAP header.");
                }
                if (!energyRead) {
                    throw MapParseException(sourceName, lineNo, "ENERGY must precede MAP header.");
                }
                if (declaredRovers.empty()) {
                    throw MapParseException(sourceName, lineNo, "At least one ROVER must precede MAP header.");
                }
                map.setDimensions(width, height);
                map.setInitialEnergy(initialEnergy);
                mapStarted = true;
            } else {
                throw MapParseException(sourceName, lineNo,
                    "Unknown header directive: '" + tokens[0] + "'.");
            }
        } else {
            if (mapRowCount >= height) {
                throw MapParseException(sourceName, lineNo,
                    "Grid row count exceeds declared height (" + std::to_string(height) + ").");
            }
            if (static_cast<int>(line.size()) != width) {
                throw MapParseException(sourceName, lineNo,
                    "Grid row length (" + std::to_string(line.size()) +
                    ") does not match declared width (" + std::to_string(width) + ").");
            }

            for (int x = 0; x < width; ++x) {
                char sym = line[x];
                std::unique_ptr<Terrain> terrain = TerrainFactory::create(sym);
                if (!terrain) {
                    throw MapParseException(sourceName, lineNo,
                        std::string("Invalid terrain symbol: '") + sym + "'.");
                }
                if (sym >= '1' && sym <= '9') {
                    int id = sym - '0';
                    auto it = declaredRovers.find(id);
                    if (it == declaredRovers.end()) {
                        throw MapParseException(sourceName, lineNo,
                            "Grid contains start cell '" + std::string(1, sym) +
                            "' for undeclared rover.");
                    }
                    if (it->second.foundInGrid) {
                        throw MapParseException(sourceName, lineNo,
                            "Duplicate start cell for rover '" + std::string(1, sym) + "'.");
                    }
                    it->second.foundInGrid = true;
                    it->second.startPos = Pos(x, mapRowCount);
                }
                map.setTerrain(Pos(x, mapRowCount), std::move(terrain));
            }
            ++mapRowCount;
        }
    }

    if (!mapStarted) {
        throw MapParseException(sourceName, lineNo, "Missing MAP/HARITA section.");
    }
    if (mapRowCount != height) {
        throw MapParseException(sourceName, lineNo,
            "Grid row count (" + std::to_string(mapRowCount) +
            ") does not match declared height (" + std::to_string(height) + ").");
    }

    for (const auto& [id, info] : declaredRovers) {
        if (!info.foundInGrid) {
            throw MapParseException(sourceName, info.headerLine,
                "Declared ROVER " + std::to_string(id) + " has no start cell on grid.");
        }
        map.addRover(Rover(id, ChassisFactory::create(info.chassisName), info.startPos, initialEnergy));
    }

    map.finalize();
    return map;
}

std::string GridMap::toMapText() const {
    std::ostringstream oss;
    oss << "SIZE " << width_ << " " << height_ << "\n";
    oss << "ENERGY " << initialEnergy_ << "\n";
    for (const auto& r : rovers_) {
        oss << "ROVER " << r.id() << " " << r.chassis().idName() << "\n";
    }
    oss << "MAP\n";

    std::vector<std::string> grid(height_, std::string(width_, '.'));
    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            if (cells_[y][x]) {
                grid[y][x] = cells_[y][x]->symbol();
            }
        }
    }
    for (const auto& r : rovers_) {
        Pos s = r.startPos();
        if (inBounds(s) && r.id() >= 1 && r.id() <= 9) {
            grid[s.y][s.x] = static_cast<char>('0' + r.id());
        }
    }
    for (const auto& row : grid) {
        oss << row << "\n";
    }
    return oss.str();
}

GridMap GridMap::generateProcedural(
    int width,
    int height,
    int numRovers,
    int energy,
    uint32_t seed,
    double hazardDensity) {

    width = std::clamp(width, 6, 32);
    height = std::clamp(height, 4, 24);
    numRovers = std::clamp(numRovers, 1, std::min(9, height));
    energy = std::max(6, energy);
    hazardDensity = std::clamp(hazardDensity, 0.05, 0.65);

    std::mt19937 rng(seed);
    std::uniform_real_distribution<double> prob(0.0, 1.0);
    const std::vector<std::string> chassisPool = {
        "SLED", "TRACKED", "HOVER", "JUMPER", "ACROBAT"
    };

    GridMap map(width, height, energy);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            if (x == width - 1) {
                map.setTerrain(Pos(x, y), TerrainFactory::create('H'));
            } else {
                map.setTerrain(Pos(x, y), TerrainFactory::create('.'));
            }
        }
    }

    // Spread rovers along column x = 0
    std::vector<Pos> startPositions;
    for (int i = 0; i < numRovers; ++i) {
        int y = (numRovers == 1)
            ? height / 2
            : (i * (height - 1)) / std::max(1, numRovers - 1);
        startPositions.emplace_back(0, y);
        std::string chName = chassisPool[i % chassisPool.size()];
        map.addRover(Rover(i + 1, ChassisFactory::create(chName), Pos(0, y), energy));
    }

    auto isStartOrExitAdjacent = [&](int x, int y) {
        if (x == 0 || x == width - 1) return true;
        for (const Pos& sp : startPositions) {
            if (x == 1 && y == sp.y) return true;
        }
        return false;
    };

    const char hazardChars[] = { 'T', 'K', '~', 'I', 'X', 'L' };
    std::uniform_int_distribution<int> hazardPick(0, 5);

    for (int y = 0; y < height; ++y) {
        for (int x = 1; x < width - 1; ++x) {
            if (isStartOrExitAdjacent(x, y)) continue;
            if (prob(rng) < hazardDensity) {
                char sym = hazardChars[hazardPick(rng)];
                map.setTerrain(Pos(x, y), TerrainFactory::create(sym));
                // Occasionally stretch ice into short 2-3 cell sliding lanes
                if (sym == 'I' && x + 1 < width - 1 && prob(rng) < 0.55) {
                    map.setTerrain(Pos(x + 1, y), TerrainFactory::create('I'));
                }
            }
        }
    }

    // Place 1-2 solar charging pads in mid-grid
    int chargerCount = (width >= 10) ? 2 : 1;
    for (int c = 0; c < chargerCount; ++c) {
        int cx = std::clamp(width / 3 + c * (width / 3), 2, width - 2);
        int cy = std::clamp((c * height / 2 + height / 4) % height, 0, height - 1);
        map.setTerrain(Pos(cx, cy), TerrainFactory::create('C'));
    }

    map.finalize();
    return map;
}

} // namespace roverfleet
