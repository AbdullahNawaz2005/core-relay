#include "relay_game.hpp"

#include <algorithm>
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

static void task2() {
    std::cout << "\n=== Task 2 ===\n";
    Board board = Board::fromLevel(trainingLevel());
    Plans plans;

    addWaypoint(board, plans, Robot::Engineer, {1, 1});
    addWait(plans, Robot::Engineer);
    addWait(plans, Robot::Engineer);
    check(plannedEnd(board, plans, Robot::Engineer) == Cell{1, 1}, "wait keeps the planned endpoint");
    addWaypoint(board, plans, Robot::Engineer, {1, 0});
    addWaypoint(board, plans, Robot::Scout, {3, 1});
    addWaypoint(board, plans, Robot::Runner, {2, 4});
    Plans expected = trainingPlan();
    check(plans.engineer == expected.engineer && plans.scout == expected.scout && plans.runner == expected.runner,
          "mouse-style planning builds the training plan");

    Plans before = plans;
    check(!addWaypoint(board, plans, Robot::Runner, {1, 2}) && plans.runner == before.runner,
          "wall waypoint rejected, plan unchanged");
    check(addWaypoint(board, plans, Robot::Runner, {2, 4}) && plans.runner == before.runner,
          "current endpoint adds zero moves");

    clearPlan(plans, Robot::Scout);
    check(plans.scout.empty() && plans.engineer == before.engineer, "clear empties only that robot");

    Queues queues = makeQueues(trainingPlan());
    check(queues[0].size() == 4 && queues[1].size() == 1 && queues[2].size() == 4, "queues copied from plans");

    auto& runner = queues[2];
    check(takeAction(runner, [](Cell) { return false; }) == Action::Blocked && runner.size() == 4,
          "blocked move stays at the front");
    check(takeAction(runner, [](Cell) { return true; }) == Action::Move && runner.size() == 3,
          "legal move is removed");
    queues[0].pop();
    check(takeAction(queues[0], [](Cell) { return true; }) == Action::Wait && queues[0].size() == 2,
          "wait is removed");
    std::queue<Command> empty;
    check(takeAction(empty, [](Cell) { return true; }) == Action::Idle, "empty queue stays idle");
}

static ReplayResult runToEnd(Simulation& sim) {
    while (sim.stepTick() == ReplayResult::Running) {}
    return sim.result;
}

static void printTrace(const Simulation& sim) {
    for (const auto& line : sim.history) std::cout << "  " << line << '\n';
}

static void task3() {
    std::cout << "\n=== Task 3 ===\n";
    Board board = Board::fromLevel(trainingLevel());
    Simulation sim;

    sim.reset(board, trainingPlan());
    check(sim.tick == 0 && sim.at(Robot::Runner) == Cell{2, 0} && !sim.gateOpen, "reset starts at tick 0");
    runToEnd(sim);
    printTrace(sim);
    check(sim.result == ReplayResult::Delivered && sim.tick == 4, "training plan delivers on tick 4");
    check(sim.stepTick() == ReplayResult::Delivered && sim.tick == 4, "no ticks after the run ends");

    auto firstRun = sim.history;
    sim.reset(board, trainingPlan());
    check(sim.history.empty(), "reset clears the history");
    runToEnd(sim);
    check(sim.history == firstRun, "reset and repeat gives the same trace");

    Plans runnerOnly;
    runnerOnly.runner = trainingPlan().runner;
    sim.reset(board, runnerOnly);
    sim.stepTick();
    sim.stepTick();
    check(sim.blocked.size() == 1 && sim.blocked[0].reason == "closed gate" && sim.queues[2].size() == 3,
          "closed gate blocks C3 and the move is retained");
    check(runToEnd(sim) == ReplayResult::Failed && sim.tick == tickLimit, "unfinished run fails after tick 12");
}

static Simulation run(const Board& board, const Plans& plans, const std::string& title) {
    Simulation sim;
    sim.reset(board, plans);
    runToEnd(sim);
    std::cout << "-- " << title << " --\n";
    printTrace(sim);
    return sim;
}

static void task4() {
    std::cout << "\n=== Task 4 ===\n";
    Board board = Board::fromLevel(trainingLevel());
    const Plans success = trainingPlan();

    Simulation sim = run(board, success, "successful plan");
    check(sim.result == ReplayResult::Delivered && sim.tick == 4, "successful plan delivers on tick 4");

    Plans broken = success;
    broken.engineer = {Cell{1, 1}, Cell{1, 0}};
    Simulation probe;
    probe.reset(board, broken);
    while (probe.blocked.empty() && probe.stepTick() == ReplayResult::Running) {}
    check(probe.tick == 2 && probe.blocked[0].reason == "closed gate" && *probe.queues[2].front() == Cell{2, 2},
          "broken plan first blocks on tick 2 with C3 at the Runner's front");
    check(run(board, broken, "broken plan, 0 Engineer waits").result == ReplayResult::Failed, "broken plan fails");

    int waits = 1;
    Plans repaired = broken;
    repaired.engineer.insert(repaired.engineer.begin() + 1, std::nullopt);
    while (run(board, repaired, "repaired plan, " + std::to_string(waits) + " Engineer waits").result !=
           ReplayResult::Delivered) {
        repaired.engineer.insert(repaired.engineer.begin() + 1, std::nullopt);
        ++waits;
    }
    std::cout << "Minimum Engineer waits: " << waits << '\n';
    check(waits == 1, "one Engineer wait restores success");

    Plans noScout = success;
    noScout.scout.clear();
    sim = run(board, noScout, "Scout plan cleared");
    check(sim.result == ReplayResult::Delivered && sim.tick == 5, "cart blocks E3 on tick 4, Runner wins on tick 5");

    Plans lateScout = success;
    lateScout.scout.insert(lateScout.scout.begin(), std::nullopt);
    sim = run(board, lateScout, "Scout delayed one tick");
    check(sim.result == ReplayResult::Failed && sim.cartFrozen && sim.cart == board.exit,
          "cart frozen on E3, delivery fails");

    Plans withC2 = success;
    check(!addWaypoint(board, withC2, Robot::Runner, {1, 2}) && withC2.runner == success.runner,
          "waypoint C2 rejected, commands intact");

    Simulation again;
    again.reset(board, success);
    runToEnd(again);
    sim = run(board, success, "reset and repeat");
    check(again.history == sim.history, "reset and repeat gives the same events and outcome");
}

static void task5() {
    std::cout << "\n=== Task 5 ===\n";
    const unsigned seed = 2026;
    std::mt19937 rng(seed);
    Maze maze = carveMaze(rng);

    std::cout << "Seed " << seed << '\n';
    for (const auto& row : maze.terrain) std::cout << "  " << row << '\n';
    std::cout << "Rooms " << maze.rooms << ", passages " << maze.passages << ", reachable floor " << maze.reachable
              << '\n';
    check(maze.valid(), "9 rooms, 8 passages, 17 reachable floor tiles");

    bool border = true;
    for (int i = 0; i < kMazeSize; ++i)
        border = border && maze.terrain[0][i] == '#' && maze.terrain[kMazeSize - 1][i] == '#' &&
                 maze.terrain[i][0] == '#' && maze.terrain[i][kMazeSize - 1] == '#';
    check(border, "outer border intact");

    std::mt19937 again(seed);
    check(carveMaze(again).terrain == maze.terrain, "same seed gives the same maze");
    check(carveMaze(rng).terrain != maze.terrain || carveMaze(rng).terrain != maze.terrain,
          "reusing the generator gives new mazes");

    bool allValid = true;
    for (unsigned s = 0; s < 200; ++s) {
        std::mt19937 r(s);
        allValid = allValid && carveMaze(r).valid();
    }
    check(allValid, "200 seeds all produce valid mazes");
}

static void printLevel(const Level& level) {
    auto grid = level.terrain;
    auto put = [&](Cell c, char ch) { grid[c.row][c.col] = ch; };
    put(level.plate, 'P');
    put(level.gate, 'G');
    put(level.switchTile, 'W');
    put(level.core, 'C');
    put(level.exit, 'X');
    put(level.cartParking, 'K');
    put(level.engineer, 'E');
    put(level.scout, 'S');
    put(level.runner, 'R');
    for (const auto& row : grid) std::cout << "  " << row << '\n';
}

static bool sameLevel(const Level& a, const Level& b) {
    return a.terrain == b.terrain && a.engineer == b.engineer && a.scout == b.scout && a.runner == b.runner &&
           a.plate == b.plate && a.gate == b.gate && a.switchTile == b.switchTile && a.core == b.core &&
           a.exit == b.exit && a.cartParking == b.cartParking;
}

static void task6() {
    std::cout << "\n=== Task 6 ===\n";
    const unsigned seed = 2026;
    Generated g = generateLevel(seed);
    std::cout << "Seed " << g.seed << ", accepted attempt " << g.attempt << ", delivery tick "
              << g.replay.deliveryTick << ", Scout waits "
              << std::count(g.replay.plans.scout.begin(), g.replay.plans.scout.end(), std::nullopt) << '\n';
    printLevel(g.level);
    check(g.ok && g.attempt <= kMaxAttempts, "seed produces an accepted level");

    Board board = Board::fromLevel(g.level);
    auto route = findPath(board, g.level.runner, g.level.exit);
    int moves = static_cast<int>(route->size());
    check(moves >= 4 && (*route)[moves / 2 - 1] == g.level.gate && (*route)[moves / 2] == g.level.core,
          "gate at floor(L/2), core at the next index");
    check(!findPath(board, g.level.runner, g.level.core, true), "core unreachable with the gate blocked");
    check(findPath(board, g.level.engineer, g.level.plate, true) && findPath(board, g.level.scout, g.level.switchTile, true),
          "support robots reach their objectives with the gate closed");

    Simulation sim;
    sim.reset(board, g.replay.plans);
    while (sim.stepTick() == ReplayResult::Running) {}
    printTrace(sim);
    check(sim.result == ReplayResult::Delivered && sim.tick == g.replay.deliveryTick && sim.tick <= tickLimit,
          "winning replay delivers by tick 12");

    Generated again = generateLevel(seed);
    check(again.attempt == g.attempt && sameLevel(again.level, g.level), "same seed gives the same level");

    Generated rejected = generateLevel(seed, true);
    std::cout << "Forced rejection: ok " << rejected.ok << ", attempts " << rejected.attempt << '\n';
    check(!rejected.ok && rejected.attempt == kMaxAttempts, "forced rejection stops after 100 attempts");
    Simulation fallback;
    fallback.reset(Board::fromLevel(trainingLevel()), trainingPlan());
    while (fallback.stepTick() == ReplayResult::Running) {}
    check(fallback.result == ReplayResult::Delivered, "fixed map still runs after exhaustion");

    int accepted = 0;
    for (unsigned s = 0; s < 50; ++s) accepted += generateLevel(s).ok;
    std::cout << "Accepted seeds: " << accepted << " of 50\n";
    check(accepted == 50, "50 seeds all generate a winning level");
}

int main() {
    task1();
    task2();
    task3();
    task4();
    task5();
    task6();
    std::cout << '\n' << (failures ? "Some checks FAILED." : "All checks passed.") << '\n';
    return failures != 0;
}
