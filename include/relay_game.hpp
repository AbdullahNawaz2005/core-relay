#pragma once

#include "relay_support.hpp"

#include <optional>
#include <string>
#include <vector>

namespace relay {

enum class Tile { Wall, Floor, Plate, Gate, Switch, Exit, Parking };

struct Board {
    int rows = 0, cols = 0;
    std::vector<std::vector<Tile>> tiles;
    Cell plate{}, gate{}, switchTile{}, core{}, exit{}, cartParking{};
    Cell engineerStart{}, scoutStart{}, runnerStart{};

    static Board fromLevel(const Level& level);
    bool inBounds(Cell c) const;
    Tile at(Cell c) const;
};

using Route = std::vector<Cell>;

std::optional<Route> findPath(const Board& board, Cell start, Cell goal, bool gateBlocked = false);
std::string cellName(Cell c);

}
