#include "raylib.h"
#include "relay_game.hpp"

#include <algorithm>
#include <iostream>
#include <string>

using namespace relay;

namespace {

const int kBoardX = 50, kBoardY = 90, kBoardPx = 520, kPanelX = 610;
const Color kRobotColors[] = {BLUE, DARKGREEN, ORANGE};

enum class Mode { Planning, Running, Paused, Ended };

struct Game {
    Level level;
    Board board;
    Plans plans;
    Simulation sim;
    std::optional<Plans> winningPlan;
    std::optional<Robot> selected;
    std::string seedText = "2026";
    bool editingSeed = false;
    std::string message;
    Mode mode = Mode::Planning;
    float timer = 0;

    void load(const Level& next, const std::string& text) {
        level = next;
        board = Board::fromLevel(level);
        plans = Plans{};
        selected.reset();
        message = text;
        reset();
    }

    void reset() {
        mode = Mode::Planning;
        timer = 0;
        sim.reset(board, plans);
    }

    void begin() {
        if (mode == Mode::Planning) sim.reset(board, plans);
    }

    void tick() {
        size_t printed = sim.history.size();
        if (sim.stepTick() != ReplayResult::Running) mode = Mode::Ended;
        for (size_t i = printed; i < sim.history.size(); ++i) std::cout << sim.history[i] << std::endl;
    }

    void run() {
        if (mode == Mode::Ended) return;
        begin();
        mode = Mode::Running;
    }

    void pause() {
        if (mode == Mode::Running) mode = Mode::Paused;
    }

    void step() {
        if (mode != Mode::Planning && mode != Mode::Paused) return;
        begin();
        mode = Mode::Paused;
        tick();
    }

    void update(float dt) {
        if (mode != Mode::Running) return;
        timer += dt;
        while (timer >= 0.5f && mode == Mode::Running) {
            timer -= 0.5f;
            tick();
        }
    }

    void generate() {
        unsigned seed = seedText.empty() ? 0 : static_cast<unsigned>(std::stoul(seedText));
        Generated g = generateLevel(seed);
        if (!g.ok) {
            load(trainingLevel(), "Generation failed after 100 attempts. Fixed map loaded.");
            winningPlan.reset();
            return;
        }
        load(g.level, "Seed " + seedText + ", attempt " + std::to_string(g.attempt) + ", replay wins on tick " +
                          std::to_string(g.replay.deliveryTick));
        winningPlan = g.replay.plans;
    }
};

int tileSize(const Board& b) {
    return kBoardPx / std::max(b.rows, b.cols);
}

Rectangle tileRect(const Board& b, Cell c) {
    float t = static_cast<float>(tileSize(b));
    return {kBoardX + c.col * t, kBoardY + c.row * t, t, t};
}

Vector2 tileCenter(const Board& b, Cell c) {
    Rectangle r = tileRect(b, c);
    return {r.x + r.width / 2, r.y + r.height / 2};
}

void text(const std::string& s, float x, float y, int size = 20, Color color = DARKGRAY) {
    DrawText(s.c_str(), static_cast<int>(x), static_cast<int>(y), size, color);
}

void centeredText(const std::string& s, Vector2 at, int size, Color color) {
    text(s, at.x - MeasureText(s.c_str(), size) / 2.0f, at.y - size / 2.0f, size, color);
}

bool button(Rectangle r, const std::string& label) {
    bool hover = CheckCollisionPointRec(GetMousePosition(), r);
    DrawRectangleRec(r, hover ? SKYBLUE : LIGHTGRAY);
    DrawRectangleLinesEx(r, 1, DARKGRAY);
    centeredText(label, {r.x + r.width / 2, r.y + r.height / 2}, 18, BLACK);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

std::optional<Cell> cellAt(const Board& b, Vector2 m) {
    int t = tileSize(b);
    if (m.x < kBoardX || m.y < kBoardY) return std::nullopt;
    Cell c{static_cast<int>(m.y - kBoardY) / t, static_cast<int>(m.x - kBoardX) / t};
    if (!b.inBounds(c)) return std::nullopt;
    return c;
}

void handleBoardClick(Game& g) {
    if (g.mode != Mode::Planning || !IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return;
    auto cell = cellAt(g.board, GetMousePosition());
    if (!cell) return;
    for (Robot robot : kRobots)
        if (g.sim.at(robot) == *cell && g.selected != robot) {
            g.selected = robot;
            g.message = robotName(robot) + " selected";
            return;
        }
    if (!g.selected) return;
    bool added = addWaypoint(g.board, g.plans, *g.selected, *cell);
    g.message = cellName(*cell) + (added ? " added to " + robotName(*g.selected) : " rejected: wall or unreachable");
}

void drawRoutes(const Game& g) {
    int t = tileSize(g.board);
    for (Robot robot : kRobots) {
        int i = static_cast<int>(robot);
        Vector2 offset{(i - 1) * t * 0.08f, (i - 1) * t * 0.08f};
        auto shift = [&](Vector2 v) { return Vector2{v.x + offset.x, v.y + offset.y}; };
        Vector2 from = shift(tileCenter(g.board, startOf(g.board, robot)));
        float width = g.selected == robot ? 6.0f : 3.0f;
        for (const Command& command : commandsOf(g.plans, robot)) {
            if (!command) continue;
            Vector2 to = shift(tileCenter(g.board, *command));
            DrawLineEx(from, to, width, Fade(kRobotColors[i], 0.8f));
            DrawCircleV(to, width, kRobotColors[i]);
            from = to;
        }
    }
}

std::string commandText(const Command& command) {
    return command ? cellName(*command) : "W";
}

void drawCommandRows(const Game& g, float y) {
    for (Robot robot : kRobots) {
        int i = static_cast<int>(robot);
        float x = kPanelX + 100;
        DrawCircle(kPanelX + 6, static_cast<int>(y) + 9, 6, kRobotColors[i]);
        text(robotName(robot), kPanelX + 18, y, 18, BLACK);
        if (g.selected == robot) DrawRectangleLines(kPanelX - 6, static_cast<int>(y) - 4, 380, 26, kRobotColors[i]);
        for (const Command& command : commandsOf(g.plans, robot)) {
            std::string token = commandText(command);
            if (x + MeasureText(token.c_str(), 18) > kPanelX + 370) {
                x = kPanelX + 100;
                y += 20;
            }
            text(token, x, y, 18, BLACK);
            x += MeasureText(token.c_str(), 18) + 8;
        }
        y += 28;
    }
}

void drawBoard(const Game& g) {
    const Board& b = g.board;
    const Simulation& s = g.sim;
    int t = tileSize(b);
    for (int r = 0; r < b.rows; ++r) {
        centeredText(std::to_string(r + 1), {kBoardX - 18.0f, kBoardY + r * t + t / 2.0f}, 20, GRAY);
        for (int c = 0; c < b.cols; ++c) {
            Cell cell{r, c};
            Rectangle rect = tileRect(b, cell);
            Color color = RAYWHITE;
            std::string label;
            switch (b.at(cell)) {
                case Tile::Wall: color = DARKGRAY; break;
                case Tile::Plate: color = GOLD; label = "Plate"; break;
                case Tile::Gate: color = s.gateOpen ? LIME : MAROON; label = s.gateOpen ? "Open" : "Closed"; break;
                case Tile::Switch: color = VIOLET; label = "Switch"; break;
                case Tile::Exit: color = GREEN; label = "Exit"; break;
                case Tile::Parking: color = SKYBLUE; label = "Park"; break;
                case Tile::Floor: break;
            }
            DrawRectangleRec(rect, color);
            DrawRectangleLinesEx(rect, 1, GRAY);
            if (!label.empty()) text(label, rect.x + 4, rect.y + 4, 14, BLACK);
        }
    }
    for (int c = 0; c < b.cols; ++c)
        centeredText(std::string(1, static_cast<char>('A' + c)), {kBoardX + c * t + t / 2.0f, kBoardY - 18.0f}, 20, GRAY);

    if (!s.hasCore) DrawPoly(tileCenter(b, b.core), 4, t * 0.18f, 45, RED);

    Rectangle cart = tileRect(b, s.cart);
    DrawRectangleRec({cart.x + t * 0.15f, cart.y + t * 0.3f, t * 0.7f, t * 0.4f}, BROWN);
    centeredText(s.cartFrozen ? "Frozen" : "Cart", tileCenter(b, s.cart), 14, WHITE);

    drawRoutes(g);

    for (const Blocked& blocked : s.blocked) {
        Rectangle r = tileRect(b, blocked.cell);
        DrawRectangleLinesEx(r, 5, RED);
        DrawRectangle(static_cast<int>(r.x), static_cast<int>(r.y + r.height) - 20, static_cast<int>(r.width), 20,
                      Fade(BLACK, 0.75f));
        text(blocked.reason, r.x + 4, r.y + r.height - 17, 14, YELLOW);
    }

    const char* letters[] = {"E", "S", "R"};
    for (Robot robot : kRobots) {
        int i = static_cast<int>(robot);
        Vector2 at = tileCenter(b, s.robots[i]);
        if (g.selected == robot) DrawCircleV(at, t * 0.4f, YELLOW);
        DrawCircleV(at, t * 0.3f, kRobotColors[i]);
        centeredText(letters[i], at, 22, WHITE);
        if (robot == Robot::Runner && s.hasCore) DrawPoly({at.x + t * 0.22f, at.y - t * 0.22f}, 4, t * 0.1f, 45, RED);
    }
}

void drawPanel(Game& g) {
    const Simulation& s = g.sim;
    float y = 20;
    text("Core Relay", kPanelX, y, 30, BLACK);

    y = 70;
    if (button({kPanelX, y, 130, 34}, "Fixed map")) {
        g.load(trainingLevel(), "Fixed training map");
        g.winningPlan.reset();
    }
    Rectangle seedBox{kPanelX + 140, y, 100, 34};
    DrawRectangleRec(seedBox, g.editingSeed ? WHITE : Fade(LIGHTGRAY, 0.5f));
    DrawRectangleLinesEx(seedBox, g.editingSeed ? 2 : 1, g.editingSeed ? BLACK : DARKGRAY);
    text(g.seedText, seedBox.x + 8, y + 8, 20, BLACK);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) g.editingSeed = CheckCollisionPointRec(GetMousePosition(), seedBox);
    if (button({kPanelX + 250, y, 110, 34}, "Generate")) g.generate();

    text(g.message, kPanelX, y + 44, 16, DARKGRAY);

    y = 150;
    text(std::string("Gate: ") + (s.gateOpen ? "open" : "closed"), kPanelX, y, 20, s.gateOpen ? DARKGREEN : MAROON);
    text(std::string("Cart: ") + (s.cartFrozen ? "frozen" : "moving"), kPanelX, y + 26);
    text(std::string("Runner: ") + (s.hasCore ? "carrying core" : "no core"), kPanelX, y + 52, 20,
         s.hasCore ? RED : DARKGRAY);

    y = 240;
    bool editing = g.mode == Mode::Planning;
    if (button({kPanelX, y, 110, 32}, "Wait") && editing && g.selected) addWait(g.plans, *g.selected);
    if (button({kPanelX + 120, y, 120, 32}, "Clear Plan") && editing && g.selected) clearPlan(g.plans, *g.selected);
    if (button({kPanelX + 250, y, 120, 32}, "Sample plan") && editing)
        g.plans = g.winningPlan ? *g.winningPlan : trainingPlan();
    drawCommandRows(g, y + 44);

    y = 400;
    if (button({kPanelX, y, 90, 34}, "Run")) g.run();
    if (button({kPanelX + 100, y, 90, 34}, "Pause")) g.pause();
    if (button({kPanelX + 200, y, 90, 34}, "Step")) g.step();
    if (button({kPanelX + 300, y, 90, 34}, "Reset")) g.reset();

    const char* modes[] = {"Planning", "Running", "Paused", "Ended"};
    std::string outcome = s.result == ReplayResult::Delivered ? "Delivered on tick " + std::to_string(s.tick)
                          : s.result == ReplayResult::Failed  ? "Failed: deadline passed"
                                                              : modes[static_cast<int>(g.mode)];
    text("Tick " + std::to_string(s.tick) + " / " + std::to_string(tickLimit), kPanelX, y + 46, 24, BLACK);
    text(outcome, kPanelX + 160, y + 48, 20,
         s.result == ReplayResult::Delivered ? DARKGREEN : s.result == ReplayResult::Failed ? RED : BLACK);

    std::string next = "Next:";
    for (Robot robot : kRobots) {
        const auto& queue = g.sim.queues[static_cast<int>(robot)];
        const auto& list = commandsOf(g.plans, robot);
        std::string command = g.mode == Mode::Planning ? (list.empty() ? "-" : commandText(list.front()))
                                                       : (queue.empty() ? "-" : commandText(queue.front()));
        next += "  " + robotName(robot).substr(0, 1) + " " + command;
    }
    text(next, kPanelX, y + 80, 18);

    float ey = y + 108;
    size_t first = s.history.size() > 7 ? s.history.size() - 7 : 0;
    for (size_t i = first; i < s.history.size(); ++i, ey += 20)
        text(s.history[i], kPanelX, ey, 16, s.history[i].find("blocked") != std::string::npos ? RED : DARKGRAY);
}

void readSeedInput(Game& g) {
    if (!g.editingSeed) return;
    for (int ch = GetCharPressed(); ch; ch = GetCharPressed())
        if (ch >= '0' && ch <= '9' && g.seedText.size() < 9) g.seedText += static_cast<char>(ch);
    if (IsKeyPressed(KEY_BACKSPACE) && !g.seedText.empty()) g.seedText.pop_back();
    if (IsKeyPressed(KEY_ENTER)) {
        g.editingSeed = false;
        g.generate();
    }
}

}

int main() {
    InitWindow(1200, 680, "Core Relay");
    SetTargetFPS(60);
    Game game;
    game.load(trainingLevel(), "Fixed training map");

    while (!WindowShouldClose()) {
        readSeedInput(game);
        handleBoardClick(game);
        game.update(GetFrameTime());
        BeginDrawing();
        ClearBackground(Color{235, 235, 235, 255});
        drawBoard(game);
        drawPanel(game);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
