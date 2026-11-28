#pragma once

namespace roverfleet::Config {

    // Terrain traversal energy costs
    constexpr int PLAIN_COST          = 1;
    constexpr int DUST_STANDARD_COST  = 2;
    constexpr int DUST_FLY_COST       = 1;

    constexpr int ROCK_STANDARD_COST  = 3;
    constexpr int ROCK_JUMP_COST      = 2;
    constexpr int ROCK_FLY_COST       = 1;

    constexpr int LAKE_FLY_COST       = 1;

    constexpr int ICE_STANDARD_COST   = 2;
    constexpr int ICE_FLY_COST        = 1;
    constexpr int ICE_SLIDE_COST      = 1;

    constexpr int RAMP_COST           = 1;

    constexpr int LAVA_FLY_COST       = 1;
    constexpr int LAVA_JUMP_COST      = 2;

    constexpr int CHARGING_PAD_COST    = 1;
    constexpr int CHARGING_PAD_RESTORE = 12;

    constexpr int WAIT_ENERGY_COST    = 0;

    // Limits & safeguards
    constexpr int MIN_ROVER_ID          = 1;
    constexpr int MAX_ROVER_ID          = 9;
    constexpr int MAX_CHARGERS_TRACKED  = 16;
    constexpr int MAX_CBS_NODES         = 2500;
    constexpr int MAX_SPACETIME_HORIZON = 120;
    constexpr int MAX_SEARCH_EXPANSIONS = 250000;

} // namespace roverfleet::Config
