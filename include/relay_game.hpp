#pragma once

// Core Relay simulation code. Nothing in this header depends on raylib, so the
// console checks and the window share exactly the same rules.

#include "relay_support.hpp"

#include <optional>
#include <string>
#include <vector>

namespace relay {

// ---------------------------------------------------------------------------
// Task 1 - Board representation
// ---------------------------------------------------------------------------

// Static terrain. Moving objects (robots, cart) and changing state (gate open,
// core collected) are stored elsewhere, so a plate, switch or exit stays
// visible after a robot walks off it.
enum class Tile { Wall, Floor, Plate, Gate, Switch, Exit, Parking };

struct Board {
    int rows = 0;
    int cols = 0;
    std::vector<std::vector<Tile>> tiles; // tiles[row][col]

    // Objective positions.
    Cell plate{}, gate{}, switchTile{}, core{}, exit{}, cartParking{};

    // Starting positions of the moving objects.
    Cell engineerStart{}, scoutStart{}, runnerStart{};

    // Works for the fixed training map and for generated maps alike.
    static Board fromLevel(const Level& level);

    bool inBounds(Cell c) const;
    Tile at(Cell c) const;          // Tile::Wall when out of bounds
    bool isWall(Cell c) const;      // true for walls and out-of-bounds cells
};

// The four moves, in the order BFS must examine them: up, right, down, left.
inline constexpr int kDirRow[4] = {-1, 0, 1, 0};
inline constexpr int kDirCol[4] = {0, 1, 0, -1};

// BFS route from start to goal. The returned route omits the start tile and
// ends with the goal.
//   - start == goal           -> empty route (zero moves)
//   - goal is a wall / out of bounds, or unreachable -> std::nullopt
// Planning treats the gate as passable and ignores moving occupants; those are
// enforced during execution. Pass gateBlocked = true to treat the gate as a
// wall (used by level generation in Task 6).
std::optional<std::vector<Cell>> findPath(const Board& board, Cell start, Cell goal,
                                          bool gateBlocked = false);

// "A3"-style label: column letter, then 1-based row number.
std::string cellName(Cell c);

} // namespace relay
