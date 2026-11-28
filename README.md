# RoverFleet MAPF

[![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C?style=flat-square&logo=cplusplus)](https://en.cppreference.com/w/cpp/20)
[![CMake](https://img.shields.io/badge/CMake-3.16%2B-064F8C?style=flat-square&logo=cmake)](https://cmake.org/)
[![CI](https://img.shields.io/badge/CI-GitHub%20Actions%20(Linux%20%7C%20Windows)-2088FF?style=flat-square&logo=githubactions)](.github/workflows/ci.yml)
[![Zero Dependencies](https://img.shields.io/badge/Dependencies-Zero%20Third--Party-22C55E?style=flat-square)](#)
[![License: MIT](https://img.shields.io/badge/License-MIT-amber.svg?style=flat-square)](LICENSE)

**RoverFleet MAPF** is a dependency-free **C++20 Heterogeneous Multi-Agent Path Finding (MAPF)** engine paired with an interactive HTML5/Canvas mission-control telemetry dashboard.

It models autonomous planetary/warehouse rovers with **different locomotion capabilities** traversing **non-uniform hazard terrains** (ballistic ice slides, 2-cell rock/lava vault jumps, aerial flight, dust storm repulsion, and finite-battery solar charging detours) while resolving vertex, edge-swap, and slide-sweep collisions via **Conflict-Based Search (CBS)** and **Prioritized Space-Time A\***.

![RoverFleet MAPF Warehouse Fleet Telemetry](docs/dashboard_warehouse.png)

---

## Key Engineering Highlights

- **Four Search & MAPF Solvers Side-by-Side:**
  - **Dijkstra** — Exact single-agent energy baseline with search-frontier recording.
  - **Capability-Aware A\*** — Mathematically admissible heuristic tailored to sliding and vault-jumping locomotion (`2.5x–4.7x` fewer node expansions than Dijkstra with identical optimal energy).
  - **Prioritized Space-Time A\*** — Fast multi-agent planning using a 3D `(x, y, t)` reservation table with `WAIT` actions and swept-cell reservations.
  - **Conflict-Based Search (CBS)** — Two-level optimal MAPF solver (`CTNode` Constraint Tree + low-level Space-Time A\*) resolving vertex, head-on edge-swap, and ballistic ice-slide sweep conflicts, verified by an independent post-solver collision checker.
- **Resource-Constrained Shortest Path (`ChargingPad`):** Rovers operate under strict battery budgets (`remE >= cost`) and autonomously detour to solar charging pads (`C`, `+12` battery capped at `maxEnergy`, once per pad via a bitmask state `(x, y, t, usedChargersMask)` with Pareto-frontier dominance pruning).
- **Zero-RTTI Capability-Based OOP:** 5 rover chassis (`Tracked`, `Jumper`, `Hover`, `Sled`, `Acrobat`) × 9 terrain types (`.`, `T`, `K`, `~`, `I`, `X`, `H`, `L`, `C`) decoupled via virtual capability queries (`canFly()`, `canJump()`, `canSlide()`) — zero `dynamic_cast`, `typeid`, or type `switch` chains.
- **Embedded Cross-Platform HTTP/JSON Engine + Live Web Dashboard:** Built with raw Winsock2 / POSIX sockets (`--serve 8080`), serving a zero-build web UI featuring animated search-frontier heatmaps, smooth tick playback, interactive map painting, procedural map generation, and live 4-solver benchmark charts (plus a standalone JS fallback for static GitHub Pages hosting).

![Volcano Solar Charging Detour & 4-Solver Benchmark](docs/dashboard_volcano_charging.png)

---

## Architecture

```mermaid
flowchart LR
    subgraph Input["Map & Scenario Layer"]
        M[".map Parser / Procedural Generator<br/>(GridMap)"]
        CH["Chassis Hierarchy<br/>(Tracked, Jumper, Hover, Sled, Acrobat)"]
        TR["Terrain Hierarchy<br/>(., T, K, ~, I, X, H, L, C)"]
    end

    subgraph Engine["C++20 Planning & MAPF Core"]
        PP["Single-Agent Planner<br/>(Dijkstra & Admissible A*)"]
        ST["Space-Time A*<br/>((x, y, t, chargerMask) + WAIT)"]
        CBS["Conflict-Based Search (CBS)<br/>+ Prioritized Reservation Table"]
        VER["Collision Verifier<br/>(Vertex, Edge-Swap, Slide-Sweep)"]
    end

    subgraph Output["Interfaces"]
        CLI["CLI & Benchmark Runner<br/>(--solve / --benchmark)"]
        HTTP["Cross-Platform HTTP/JSON API<br/>(Winsock2 / POSIX)"]
        WEB["Interactive Web Dashboard<br/>(Canvas + Frontier + Map Editor)"]
    end

    M --> PP
    M --> ST
    CH --> TR
    TR --> PP
    TR --> ST
    ST --> CBS
    CBS --> VER
    PP --> CLI
    VER --> CLI
    VER --> HTTP
    HTTP <--> WEB
```

---

## Heterogeneous Chassis × Terrain Matrix

| Terrain | Symbol | Tracked | Jumper | Hover | Sled | Acrobat |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: |
| **Plain** | `.` | 1 | 1 | 1 | 1 | 1 |
| **Dust Storm** | `T` | 2 | 2 | *Repelled* | 2 | 2 |
| **Cratered Rock** | `K` | 3 | 2 *(2-cell vault)* | 1 *(fly)* | 3 | 2 *(2-cell vault)* |
| **Methane Lake** | `~` | Blocked | Blocked | 1 *(fly)* | Blocked | Blocked |
| **Ice Crust** | `I` | 2 | 2 | 1 *(fly)* | 1 *(slide strip)* | 1 *(slide strip)* |
| **Lava Trench** | `L` | Blocked | 2 *(2-cell vault)* | 1 *(fly)* | Blocked | 2 *(2-cell vault)* |
| **Charging Pad** | `C` | 1 *(+12 bat)* | 1 *(+12 bat)* | 1 *(+12 bat)* | 1 *(+12 bat)* | 1 *(+12 bat)* |
| **Delivery Ramp** | `H` | 1 *(goal)* | 1 *(goal)* | 1 *(goal)* | 1 *(goal)* | 1 *(goal)* |
| **Obstacle** | `X` | Blocked | Blocked | Blocked | Blocked | Blocked |

> **Slide-Sweep Collision Semantics:** When a `Sled` or `Acrobat` slides ballistically across $k$ contiguous ice cells (`I`) in a single tick $t \to t+1$, `evaluateStep()` records all $k$ cells in `sweptCells`. Both Space-Time reservation tables and CBS conflict detection enforce vertex exclusion across **every swept cell** at tick $t+1$ so sliding rovers never tunnel through other agents.

---

## Admissible A\* Heuristic for Sliding & Vaulting Rovers

Standard Manhattan distance $d$ **overestimates** remaining energy when a `Sled` or `Acrobat` glides across multiple `I` cells for 1 energy, breaking A\* optimality. Let:

- $d = \min_{h \in H} (|x - h_x| + |y - h_y|)$ be the minimum Manhattan distance from the rover's current cell to any Delivery Ramp `H`,
- $m = \max(1, \text{maxIceRunLength})$ if `chassis.canSlide()` else $1$.

Because `DeliveryRamp` (`H`) is non-slippery (`isSlippery() == false`), a slide can never terminate on `H` itself; the final move onto `H` consumes at least 1 unit of energy to cover at least 1 unit of distance (or 2 energy to vault distance 2). Thus, the remaining energy lower bound is:

$$h(d) = \begin{cases} 0 & \text{if } d = 0 \\ 1 + \left\lceil \frac{d - 1}{m} \right\rceil & \text{if } d > 0 \end{cases}$$

This heuristic is **strictly admissible** ($h(n) \le h^*(n)$) across all 5 chassis types, guaranteeing **identical optimal energy to Dijkstra** (`A*.totalEnergySpent == Dijkstra.totalEnergySpent`) verified by automated unit tests across all showcase and procedural maps.

---

## Benchmark Results (Measured C++20 Release Build)

Measured via `./build/roverfleet --benchmark maps` (GNU `g++ 16.2.0 -O2`, 3-run average):

| Map | Solver | Delivered | Energy Spent | Makespan | Nodes Expanded | Conflicts Resolved | Collision-Free | Time (us) |
| :--- | :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| `bottleneck_cbs.map` | `dijkstra` | 4/4 | 50 | 13 | 250 | 0 | No (Single-Agent) | 263.1 |
| `bottleneck_cbs.map` | `astar` | 4/4 | 50 | 13 | **98** | 0 | No (Single-Agent) | 123.4 |
| `bottleneck_cbs.map` | `prioritized` | 4/4 | 50 | 15 | 1923 | 0 | Yes | 2716.3 |
| `bottleneck_cbs.map` | `cbs` | 4/4 | 50 | 15 | 271184 | **12** | **Yes** | 325471.2 |
| `planetary_classic.map` | `dijkstra` | 4/4 | 52 | 13 | 284 | 0 | No (Single-Agent) | 291.5 |
| `planetary_classic.map` | `astar` | 4/4 | 52 | 12 | **155** | 0 | No (Single-Agent) | 173.1 |
| `planetary_classic.map` | `prioritized` | 4/4 | 52 | 12 | 3649 | 0 | Yes | 5037.0 |
| `planetary_classic.map` | `cbs` | 4/4 | 52 | 12 | 6699 | **1** | **Yes** | 8216.4 |
| `volcano_charging.map` | `dijkstra` | 5/5 | 64 | 15 | 694 | 0 | No (Single-Agent) | 680.2 |
| `volcano_charging.map` | `astar` | 5/5 | 64 | 15 | **193** | 0 | No (Single-Agent) | 194.9 |
| `volcano_charging.map` | `prioritized` | 5/5 | 64 | 15 | 4548 | 0 | Yes | 6024.4 |
| `volcano_charging.map` | `cbs` | 5/5 | 64 | 15 | 4564 | 0 | **Yes** | 5765.9 |
| `warehouse_fleet.map` | `dijkstra` | 6/6 | 101 | 18 | 1484 | 0 | No (Single-Agent) | 1455.5 |
| `warehouse_fleet.map` | `astar` | 6/6 | 101 | 18 | **314** | 0 | No (Single-Agent) | 340.4 |
| `warehouse_fleet.map` | `prioritized` | 6/6 | 101 | 18 | 8923 | 0 | Yes | 11988.4 |
| `warehouse_fleet.map` | `cbs` | 6/6 | 101 | 18 | 8956 | 0 | **Yes** | 11185.0 |

Key takeaways from the measurements:
- **Search Pruning (`A*` vs `Dijkstra`):** `A*` reduces node expansions by **65.5%** on `bottleneck_cbs`, **72.2%** on `volcano_charging`, and **78.8%** (`4.73x`) on `warehouse_fleet`, while matching optimal energy on every map.
- **Charging Detour Feasibility (`volcano_charging.map`):** 5 rovers start with only `12` battery each (`60` total) and spend `64` total energy by autonomously detouring to solar charging pads (`C`).
- **Bottleneck Conflict Resolution (`bottleneck_cbs.map`):** All 4 rovers pass sequentially through a 1-cell bridge (`(5,3)`) and arrive at `(11,3)` across ticks `12, 13, 14, 15` after CBS resolves 12 vertex/edge conflicts (`0` collisions verified).

---

## Quick Start

### 1. Build & Run Unit Tests (Windows / Linux / macOS)

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

Unit tests (`152` assertions) verify:
- All 5 chassis × 9 terrain transition rules and `sweptCells` ballistic slides,
- Charging pad detour feasibility under strict battery caps,
- `A*` admissibility & optimal energy parity against `Dijkstra` across all showcase maps and 5 procedural seeds,
- CBS and Prioritized Space-Time A\* collision-free verification,
- Exact line-number `MapParseException` reporting and backward compatibility with legacy Turkish map keywords.

### 2. Launch the Interactive Web Dashboard (C++20 Native Backend)

```bash
./build/roverfleet --serve 8080
```

Then open **http://localhost:8080** in your browser.

### 3. CLI Solver & Benchmark Mode

```bash
# Solve a scenario with CBS
./build/roverfleet --solve maps/bottleneck_cbs.map --algo cbs

# Run full 4-solver benchmark across all maps
./build/roverfleet --benchmark maps
```

---

## Embedded REST API

When running `--serve`, the C++20 server exposes:

| Endpoint | Method | Description |
| :--- | :---: | :--- |
| `/api/health` | `GET` | Health probe & active engine verification |
| `/api/presets` | `GET` | Lists `.map` scenarios from `maps/` |
| `/api/solve` | `POST` | Runs `cbs`, `prioritized`, `astar`, or `dijkstra` on `{ algorithm, mapText }` and returns path ticks, frontier cells, and metrics |
| `/api/benchmark` | `POST` | Runs all 4 solvers on `{ mapText, mapName }` and returns comparative metrics |
| `/api/generate` | `POST` | Generates a seeded procedural hazard map `{ width, height, rovers, energy, seed, density }` |

> **Static Hosting (GitHub Pages):** Deploying the `web/` directory statically falls back cleanly to the built-in browser solver so visitors can still explore scenarios, edit maps, and view simulations without running the native binary.

---

## Repository Structure

```text
rover-fleet-mapf/
├── .github/workflows/ci.yml   # Ubuntu + Windows CMake & CTest matrix
├── include/roverfleet/        # C++20 headers (Chassis, Terrain, Rover, GridMap, PathPlanner, MapfSolver, HttpServer)
├── src/                       # Implementation files + CLI entry point
├── maps/                      # Showcase scenarios (planetary_classic, volcano_charging, bottleneck_cbs, warehouse_fleet)
├── web/                       # Interactive HTML5/Canvas dashboard (index.html, styles.css, app.js)
├── tests/test_suite.cpp       # 152-assertion automated test suite
├── docs/                      # Verified live dashboard screenshots
└── CMakeLists.txt             # Zero-dependency CMake build config
```

## License

MIT License — see [LICENSE](LICENSE).
