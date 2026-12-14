#pragma once

#include "relay_support.hpp"

#include <array>
#include <functional>
#include <optional>
#include <queue>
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

}
