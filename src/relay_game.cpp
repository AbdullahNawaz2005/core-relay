#include "relay_game.hpp"

#include <algorithm>
#include <queue>

namespace relay {

Board Board::fromLevel(const Level& level) {
    Board b;
    b.rows = static_cast<int>(level.terrain.size());
    b.cols = static_cast<int>(level.terrain[0].size());
    b.tiles.assign(b.rows, std::vector<Tile>(b.cols));
    for (int r = 0; r < b.rows; ++r)
        for (int c = 0; c < b.cols; ++c)
            b.tiles[r][c] = level.terrain[r][c] == '#' ? Tile::Wall : Tile::Floor;

    auto set = [&](Cell c, Tile t) { b.tiles[c.row][c.col] = t; };
    set(level.plate, Tile::Plate);
    set(level.gate, Tile::Gate);
    set(level.switchTile, Tile::Switch);
    set(level.exit, Tile::Exit);
    set(level.cartParking, Tile::Parking);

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

std::optional<Route> findPath(const Board& board, Cell start, Cell goal, bool gateBlocked) {
    auto blocked = [&](Cell c) { return board.at(c) == Tile::Wall || (gateBlocked && c == board.gate); };
    if (blocked(goal)) return std::nullopt;
    if (start == goal) return Route{};

    const int dr[] = {-1, 0, 1, 0}, dc[] = {0, 1, 0, -1};
    std::vector<std::vector<bool>> visited(board.rows, std::vector<bool>(board.cols));
    std::vector<std::vector<Cell>> parent(board.rows, std::vector<Cell>(board.cols));
    std::queue<Cell> q;
    visited[start.row][start.col] = true;
    q.push(start);

    while (!q.empty() && !visited[goal.row][goal.col]) {
        Cell cur = q.front();
        q.pop();
        for (int d = 0; d < 4; ++d) {
            Cell next{cur.row + dr[d], cur.col + dc[d]};
            if (blocked(next) || visited[next.row][next.col]) continue;
            visited[next.row][next.col] = true;
            parent[next.row][next.col] = cur;
            q.push(next);
        }
    }
    if (!visited[goal.row][goal.col]) return std::nullopt;

    Route route;
    for (Cell c = goal; !(c == start); c = parent[c.row][c.col]) route.push_back(c);
    std::reverse(route.begin(), route.end());
    return route;
}

std::string cellName(Cell c) {
    return std::string(1, static_cast<char>('A' + c.col)) + std::to_string(c.row + 1);
}

Cell startOf(const Board& board, Robot robot) {
    switch (robot) {
        case Robot::Engineer: return board.engineerStart;
        case Robot::Scout: return board.scoutStart;
        default: return board.runnerStart;
    }
}

std::vector<Command>& commandsOf(Plans& plans, Robot robot) {
    switch (robot) {
        case Robot::Engineer: return plans.engineer;
        case Robot::Scout: return plans.scout;
        default: return plans.runner;
    }
}

const std::vector<Command>& commandsOf(const Plans& plans, Robot robot) {
    return commandsOf(const_cast<Plans&>(plans), robot);
}

Cell plannedEnd(const Board& board, const Plans& plans, Robot robot) {
    const auto& list = commandsOf(plans, robot);
    for (auto it = list.rbegin(); it != list.rend(); ++it)
        if (*it) return **it;
    return startOf(board, robot);
}

bool addWaypoint(const Board& board, Plans& plans, Robot robot, Cell goal) {
    auto route = findPath(board, plannedEnd(board, plans, robot), goal);
    if (!route) return false;
    auto& list = commandsOf(plans, robot);
    list.insert(list.end(), route->begin(), route->end());
    return true;
}

void addWait(Plans& plans, Robot robot) {
    commandsOf(plans, robot).push_back(std::nullopt);
}

void clearPlan(Plans& plans, Robot robot) {
    commandsOf(plans, robot).clear();
}

Queues makeQueues(const Plans& plans) {
    Queues queues;
    for (Robot robot : kRobots)
        for (const Command& command : commandsOf(plans, robot))
            queues[static_cast<int>(robot)].push(command);
    return queues;
}

Action takeAction(std::queue<Command>& queue, const std::function<bool(Cell)>& canEnter) {
    if (queue.empty()) return Action::Idle;
    if (!queue.front()) {
        queue.pop();
        return Action::Wait;
    }
    if (!canEnter(*queue.front())) return Action::Blocked;
    queue.pop();
    return Action::Move;
}

std::string robotName(Robot robot) {
    const char* names[] = {"Engineer", "Scout", "Runner"};
    return names[static_cast<int>(robot)];
}

void Simulation::reset(const Board& level, const Plans& plans) {
    board = level;
    queues = makeQueues(plans);
    for (Robot robot : kRobots) at(robot) = startOf(board, robot);
    cart = board.cartParking;
    cartFrozen = hasCore = false;
    gateOpen = at(Robot::Engineer) == board.plate;
    tick = 0;
    result = ReplayResult::Running;
    history.clear();
    blocked.clear();
}

ReplayResult Simulation::stepTick() {
    if (result != ReplayResult::Running) return result;
    ++tick;
    blocked.clear();
    for (Robot robot : kRobots) {
        stepRobot(robot);
        if (result == ReplayResult::Delivered) break;
    }
    if (result == ReplayResult::Running) stepCart();
    if (result == ReplayResult::Running && tick >= tickLimit) result = ReplayResult::Failed;

    const char* outcome[] = {"Running", "Delivered", "Failed"};
    log(std::string("gate ") + (gateOpen ? "open" : "closed") + " | core " +
        (hasCore ? "carried" : "at " + cellName(board.core)) + " | " + outcome[static_cast<int>(result)]);
    return result;
}

std::string Simulation::blockReason(Cell c) {
    if (board.at(c) == Tile::Wall) return "wall";
    if (c == board.gate && !gateOpen) return "closed gate";
    if (c == cart) return "cart";
    for (Robot robot : kRobots)
        if (at(robot) == c) return robotName(robot);
    return "";
}

void Simulation::stepRobot(Robot robot) {
    Cell& pos = at(robot);
    auto& queue = queues[static_cast<int>(robot)];
    Cell target = !queue.empty() && queue.front() ? *queue.front() : pos;
    std::string reason;
    Action action = takeAction(queue, [&](Cell c) { return (reason = blockReason(c)).empty(); });

    std::string line = robotName(robot);
    if (action == Action::Blocked) {
        blocked.push_back({target, reason});
        log(line + " at " + cellName(pos) + " | " + cellName(target) + " blocked by " + reason + " | Move retained");
        return;
    }
    if (action != Action::Move) {
        log(line + (action == Action::Wait ? " waits at " : " idle at ") + cellName(pos));
        return;
    }

    pos = target;
    line += " moves to " + cellName(pos);
    if (robot == Robot::Engineer && gateOpen != (pos == board.plate)) {
        gateOpen = !gateOpen;
        line += gateOpen ? " | gate opened" : " | gate closed";
    }
    if (robot == Robot::Scout && pos == board.switchTile && !cartFrozen) {
        cartFrozen = true;
        line += " | cart frozen at " + cellName(cart);
    }
    if (robot == Robot::Runner && pos == board.core && !hasCore) {
        hasCore = true;
        line += " | core collected";
    }
    if (robot == Robot::Runner && pos == board.exit && hasCore) {
        result = ReplayResult::Delivered;
        line += " | core delivered";
    }
    log(line);
}

void Simulation::stepCart() {
    if (cartFrozen) return log("Cart frozen at " + cellName(cart));
    Cell target = cart == board.cartParking ? board.exit : board.cartParking;
    std::string reason = blockReason(target);
    if (!reason.empty()) return log("Cart at " + cellName(cart) + " | " + cellName(target) + " occupied by " + reason);
    cart = target;
    log("Cart moves to " + cellName(cart));
}

void Simulation::log(const std::string& text) {
    history.push_back("Tick " + std::to_string(tick) + " | " + text);
}

}
