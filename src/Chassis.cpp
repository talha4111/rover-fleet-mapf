#include "roverfleet/Chassis.hpp"

#include <algorithm>
#include <cctype>
#include <functional>
#include <unordered_map>

namespace roverfleet {

std::unique_ptr<Chassis> ChassisFactory::create(const std::string& name) {
    std::string upper = name;
    std::transform(upper.begin(), upper.end(), upper.begin(), [](unsigned char c) {
        return static_cast<char>(std::toupper(c));
    });

    using Creator = std::function<std::unique_ptr<Chassis>()>;
    static const std::unordered_map<std::string, Creator> registry = {
        { "TRACKED",  []() { return std::make_unique<TrackedChassis>(); } },
        { "PALETLI",  []() { return std::make_unique<TrackedChassis>(); } },
        { "JUMPER",   []() { return std::make_unique<JumperChassis>(); } },
        { "SICRAYAN", []() { return std::make_unique<JumperChassis>(); } },
        { "HOVER",    []() { return std::make_unique<HoverChassis>(); } },
        { "HAVALI",   []() { return std::make_unique<HoverChassis>(); } },
        { "SLED",     []() { return std::make_unique<SledChassis>(); } },
        { "KIZAKLI",  []() { return std::make_unique<SledChassis>(); } },
        { "ACROBAT",  []() { return std::make_unique<AcrobatChassis>(); } },
        { "AKROBAT",  []() { return std::make_unique<AcrobatChassis>(); } }
    };

    auto it = registry.find(upper);
    if (it != registry.end()) {
        return it->second();
    }
    return nullptr;
}

} // namespace roverfleet
