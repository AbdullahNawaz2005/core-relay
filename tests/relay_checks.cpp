#include "relay_game.hpp"

#include <iostream>

using namespace relay;

static int failures = 0;

static void check(bool ok, const std::string& what) {
    std::cout << (ok ? "[PASS] " : "[FAIL] ") << what << '\n';
    failures += !ok;
}

static std::string show(const std::optional<Route>& route) {
    if (!route) return "rejected";
    std::string s;
    for (Cell c : *route) s += cellName(c) + " ";
    return s.empty() ? "no moves" : s;
}

static void task1() {
    std::cout << "\n=== Task 1 ===\n";
    Board board = Board::fromLevel(trainingLevel());

    auto route = findPath(board, {2, 0}, {2, 4});
    std::cout << "A3 -> E3: " << show(route) << '\n';
    check(route == Route{{2, 1}, {2, 2}, {2, 3}, {2, 4}}, "A3 -> E3 is B3 C3 D3 E3");
    check(findPath(board, {1, 1}, {2, 0}) == Route{{2, 1}, {2, 0}}, "neighbor order up, right, down, left");
    check(findPath(board, {1, 0}, {3, 0}) == Route{{2, 0}, {3, 0}}, "planning ignores robots");
    check(!findPath(board, {2, 0}, {1, 2}), "wall C2 rejected");
    check(!findPath(board, {2, 0}, {2, 5}), "out of bounds rejected");
    check(findPath(board, {2, 0}, {2, 0}) == Route{}, "current endpoint adds zero moves");
    check(!findPath(board, {2, 0}, {2, 3}, true), "core unreachable with gate blocked");
}

int main() {
    task1();
    std::cout << '\n' << (failures ? "Some checks FAILED." : "All checks passed.") << '\n';
    return failures != 0;
}
