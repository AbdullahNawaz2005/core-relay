#include "raylib.h"

#include <string>

static bool button(Rectangle r, const char* label) {
    bool hover = CheckCollisionPointRec(GetMousePosition(), r);
    DrawRectangleRec(r, hover ? SKYBLUE : LIGHTGRAY);
    DrawRectangleLinesEx(r, 1, DARKGRAY);
    DrawText(label, static_cast<int>(r.x) + 12, static_cast<int>(r.y) + 10, 20, BLACK);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

int main() {
    const int size = 5, tile = 80, originX = 40, originY = 100;
    InitWindow(960, 640, "Core Relay Warm-up");
    SetTargetFPS(60);

    int selRow = -1, selCol = -1, tick = 0;
    bool running = false;
    float timer = 0;

    while (!WindowShouldClose()) {
        Vector2 m = GetMousePosition();
        int col = static_cast<int>((m.x - originX) / tile), row = static_cast<int>((m.y - originY) / tile);
        bool inside = m.x >= originX && m.y >= originY && col < size && row < size;
        if (inside && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            selRow = row;
            selCol = col;
        }

        if (running) {
            timer += GetFrameTime();
            while (timer >= 0.5f) {
                timer -= 0.5f;
                ++tick;
            }
        }

        BeginDrawing();
        ClearBackground(RAYWHITE);
        for (int r = 0; r < size; ++r)
            for (int c = 0; c < size; ++c) {
                Color color = r == selRow && c == selCol ? GOLD : ((r + c) % 2 ? LIGHTGRAY : Fade(LIGHTGRAY, 0.5f));
                DrawRectangle(originX + c * tile, originY + r * tile, tile - 2, tile - 2, color);
            }
        DrawText(("Tick " + std::to_string(tick)).c_str(), originX, 40, 32, DARKGRAY);
        DrawText(running ? "Running" : "Paused", 520, 40, 24, running ? DARKGREEN : MAROON);
        if (selRow >= 0)
            DrawText(("Selected row " + std::to_string(selRow) + ", col " + std::to_string(selCol)).c_str(), 520, 260,
                     20, DARKGRAY);

        if (button({520, 100, 100, 40}, "Step") && !running) ++tick;
        if (button({630, 100, 100, 40}, "Run")) running = true;
        if (button({740, 100, 100, 40}, "Pause")) {
            running = false;
            timer = 0;
        }
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
