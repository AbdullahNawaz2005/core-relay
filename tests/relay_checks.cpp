// Console checks for the Core Relay simulation. Builds without raylib.

#include "relay_game.hpp"

#include <iostream>
#include <string>
#include <vector>

using namespace relay;

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    std::cout << (ok ? "[PASS] " : "[FAIL] ") << what << '\n';
    if (!ok) ++failures;
}

std::string routeText(const std::optional<std::vector<Cell>>& route) {
    if (!route) return "<rejected>";
    if (route->empty()) return "<no moves>";
    std::string s;
    for (size_t i = 0; i < route->size(); ++i) {
        if (i) s += ", ";
        s += cellName((*route)[i]);
    }
    return s;
}

bool same(const std::optional<std::vector<Cell>>& route, const std::vector<Cell>& expected) {
    return route && *route == expected;
}

void task1() {
    std::cout << "\n=== Task 1 - Board and BFS routing ===\n";
    const Board board = Board::fromLevel(trainingLevel());

    check(board.rows == 5 && board.cols == 5, "training board is 5 x 5");
    check(board.at({1, 1}) == Tile::Plate && board.at({2, 2}) == Tile::Gate &&
              board.at({3, 1}) == Tile::Switch && board.at({2, 4}) == Tile::Exit &&
              board.at({3, 4}) == Tile::Parking,
          "objective tiles stored in terrain");
    check(board.at({2, 3}) == Tile::Floor && board.core == Cell{2, 3},
          "core is an object on floor D3, not terrain");

    // Checkpoint: A3 -> E3 gives B3, C3, D3, E3 even though the gate starts closed.
    auto route = findPath(board, {2, 0}, {2, 4});
    std::cout << "  A3 -> E3: " << routeText(route) << '\n';
    check(same(route, {{2, 1}, {2, 2}, {2, 3}, {2, 4}}), "checkpoint A3 -> E3 = B3, C3, D3, E3");

    route = findPath(board, {1, 0}, {1, 1});
    std::cout << "  A2 -> B2: " << routeText(route) << '\n';
    check(same(route, {{1, 1}}), "Engineer A2 -> plate B2 is one move");

    route = findPath(board, {3, 0}, {3, 1});
    check(same(route, {{3, 1}}), "Scout A4 -> switch B4 is one move");

    route = findPath(board, {1, 0}, {3, 0});
    std::cout << "  A2 -> A4: " << routeText(route) << '\n';
    check(same(route, {{2, 0}, {3, 0}}), "BFS ignores moving occupants (passes through A3)");

    route = findPath(board, {1, 1}, {2, 0});
    std::cout << "  B2 -> A3: " << routeText(route) << '\n';
    // From B2, "down" (B3) is examined before "left" (A2), so the route goes via B3.
    check(same(route, {{2, 1}, {2, 0}}), "tie broken by up, right, down, left order");

    check(!findPath(board, {2, 0}, {1, 2}), "wall destination C2 rejected");
    check(!findPath(board, {2, 0}, {-1, 0}), "out-of-bounds destination rejected");
    check(!findPath(board, {2, 0}, {2, 5}), "out-of-bounds destination rejected (right edge)");

    route = findPath(board, {2, 0}, {2, 0});
    check(route && route->empty(), "selecting the current endpoint adds zero moves");

    check(!findPath(board, {2, 0}, {2, 3}, /*gateBlocked=*/true),
          "core unreachable when the gate is blocked");
    check(same(findPath(board, {2, 0}, {3, 1}, true), {{2, 1}, {3, 1}}),
          "switch still reachable when the gate is blocked");
}

} // namespace

int main() {
    task1();

    std::cout << '\n' << (failures == 0 ? "All checks passed." : "Some checks FAILED.") << '\n';
    return failures == 0 ? 0 : 1;
}
