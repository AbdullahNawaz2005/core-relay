#pragma once

#include "relay_support.hpp"

#include <array>
#include <functional>
#include <optional>
#include <queue>
#include <random>
#include <string>
#include <vector>

namespace relay {

enum class Tile { Wall, Floor, Plate, Gate, Switch, Exit, Parking };

struct Board {
    int rows = 0, cols = 0;
    std::vector<std::vector<Tile>> tiles;
    Cell plate{}, gate{}, switchTile{}, core{}, exit{}, cartParking{};
    Cell engineerStart{}, scoutStart{}, runnerStart{};

    static Board fromTerrain(const std::vector<std::string>& terrain);
    static Board fromLevel(const Level& level);
    bool inBounds(Cell c) const;
    Tile at(Cell c) const;
};

using Route = std::vector<Cell>;

std::optional<Route> findPath(const Board& board, Cell start, Cell goal, bool gateBlocked = false);
std::vector<Cell> reachableFrom(const Board& board, Cell start, bool gateBlocked = false);
std::string cellName(Cell c);

enum class Robot { Engineer, Scout, Runner };
inline constexpr std::array<Robot, 3> kRobots = {Robot::Engineer, Robot::Scout, Robot::Runner};

using Command = Plans::Command;
using Queues = std::array<std::queue<Command>, 3>;

Cell startOf(const Board& board, Robot robot);
std::vector<Command>& commandsOf(Plans& plans, Robot robot);
const std::vector<Command>& commandsOf(const Plans& plans, Robot robot);

Cell plannedEnd(const Board& board, const Plans& plans, Robot robot);
bool addWaypoint(const Board& board, Plans& plans, Robot robot, Cell goal);
void addWait(Plans& plans, Robot robot);
void clearPlan(Plans& plans, Robot robot);
Queues makeQueues(const Plans& plans);

enum class Action { Move, Blocked, Wait, Idle };
Action takeAction(std::queue<Command>& queue, const std::function<bool(Cell)>& canEnter);

std::string robotName(Robot robot);

struct Blocked {
    Cell cell;
    std::string reason;
};

class Simulation {
public:
    Board board;
    Queues queues;
    std::array<Cell, 3> robots{};
    Cell cart{};
    bool cartFrozen = false, gateOpen = false, hasCore = false;
    int tick = 0;
    ReplayResult result = ReplayResult::Running;
    std::vector<std::string> history;
    std::vector<Blocked> blocked;

    void reset(const Board& level, const Plans& plans);
    ReplayResult stepTick();
    Cell& at(Robot robot) { return robots[static_cast<int>(robot)]; }

private:
    std::string blockReason(Cell c);
    void stepRobot(Robot robot);
    void stepCart();
    void log(const std::string& text);
};

inline constexpr int kMazeSize = 7;

struct Maze {
    std::vector<std::string> terrain;
    int rooms = 0;
    int passages = 0;
    int reachable = 0;
    bool valid() const { return rooms == 9 && passages == 8 && reachable == 17; }
};

Maze carveMaze(std::mt19937& rng);

inline constexpr int kMaxAttempts = 100;

struct Generated {
    bool ok = false;
    unsigned seed = 0;
    int attempt = 0;
    Maze maze;
    Level level;
    WinningReplay replay;
};

std::optional<WinningReplay> placeMission(const Maze& maze, Cell runner, Level& level);
Generated generateLevel(unsigned seed, bool forceReject = false);

}
