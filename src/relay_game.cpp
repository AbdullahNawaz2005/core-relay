#include "relay_game.hpp"

#include <algorithm>
#include <queue>

namespace relay {

// ---------------------------------------------------------------------------
// Board
// ---------------------------------------------------------------------------

Board Board::fromLevel(const Level& level) {
    Board b;
    b.rows = static_cast<int>(level.terrain.size());
    b.cols = b.rows > 0 ? static_cast<int>(level.terrain[0].size()) : 0;

    b.tiles.assign(b.rows, std::vector<Tile>(b.cols, Tile::Wall));
    for (int r = 0; r < b.rows; ++r) {
        for (int c = 0; c < b.cols; ++c) {
            b.tiles[r][c] = level.terrain[r][c] == '#' ? Tile::Wall : Tile::Floor;
        }
    }

    // Objective tiles are part of the terrain. The core is not: it is an
    // object that disappears once collected, so only its position is kept.
    b.tiles[level.plate.row][level.plate.col] = Tile::Plate;
    b.tiles[level.gate.row][level.gate.col] = Tile::Gate;
    b.tiles[level.switchTile.row][level.switchTile.col] = Tile::Switch;
    b.tiles[level.exit.row][level.exit.col] = Tile::Exit;
    b.tiles[level.cartParking.row][level.cartParking.col] = Tile::Parking;

    b.plate = level.plate;
    b.gate = level.gate;
    b.switchTile = level.switchTile;
    b.core = level.core;
    b.exit = level.exit;
    b.cartParking = level.cartParking;

    b.engineerStart = level.engineer;
    b.scoutStart = level.scout;
    b.runnerStart = level.runner;
    return b;
}

bool Board::inBounds(Cell c) const {
    return c.row >= 0 && c.row < rows && c.col >= 0 && c.col < cols;
}

Tile Board::at(Cell c) const {
    return inBounds(c) ? tiles[c.row][c.col] : Tile::Wall;
}

bool Board::isWall(Cell c) const {
    return at(c) == Tile::Wall;
}

// ---------------------------------------------------------------------------
// BFS
// ---------------------------------------------------------------------------

std::optional<std::vector<Cell>> findPath(const Board& board, Cell start, Cell goal,
                                          bool gateBlocked) {
    auto blocked = [&](Cell c) {
        return board.isWall(c) || (gateBlocked && c == board.gate);
    };

    // Reject a wall or out-of-bounds target without touching anything.
    if (blocked(goal) || !board.inBounds(start)) return std::nullopt;

    // Selecting the current endpoint adds zero moves.
    if (start == goal) return std::vector<Cell>{};

    std::vector<std::vector<bool>> visited(board.rows, std::vector<bool>(board.cols, false));
    std::vector<std::vector<Cell>> parent(board.rows, std::vector<Cell>(board.cols, Cell{-1, -1}));

    std::queue<Cell> frontier;
    visited[start.row][start.col] = true; // mark when enqueuing
    frontier.push(start);

    bool found = false;
    while (!frontier.empty() && !found) {
        Cell cur = frontier.front();
        frontier.pop();

        for (int d = 0; d < 4; ++d) { // up, right, down, left
            Cell next{cur.row + kDirRow[d], cur.col + kDirCol[d]};
            if (blocked(next) || visited[next.row][next.col]) continue;

            visited[next.row][next.col] = true;
            parent[next.row][next.col] = cur;
            if (next == goal) {
                found = true;
                break;
            }
            frontier.push(next);
        }
    }

    if (!found) return std::nullopt; // unreachable waypoint

    // Walk parents back from the goal, stopping before the start tile.
    std::vector<Cell> route;
    for (Cell c = goal; !(c == start); c = parent[c.row][c.col]) {
        route.push_back(c);
    }
    std::reverse(route.begin(), route.end());
    return route;
}

std::string cellName(Cell c) {
    std::string name(1, static_cast<char>('A' + c.col));
    name += std::to_string(c.row + 1);
    return name;
}

} // namespace relay
