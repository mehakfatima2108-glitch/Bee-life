#include "raylib.h"
#include <vector>
#include <string>

enum GameStage { HATCHING, CLEANER, NURSE, FORAGER, EXILED, QUEEN_RTS };

struct Cell {
    Rectangle rect;
    bool active;     // Dirty cell, hungry larva, or flower
    bool isPoison;   // Used in Forager stage
};

struct Worker {
    Vector2 pos;
    Vector2 target;
    bool selected;
    bool slacking;
};

int main() {
    InitWindow(800, 600, "Bee Life Simulator");
    SetTargetFPS(60);

    GameStage stage = HATCHING;
    int progress = 0;
    int hp = 100;
    std::vector<Cell> items;
    std::vector<Worker> workers;

    // Helper to spawn grid items for Cleaner / Nurse / Forager
    auto spawnItems = [&](int count, bool allowPoison) {
        items.clear();
        for (int i = 0; i < count; i++) {
            float x = 120 + (i % 4) * 150;
            float y = 180 + (i / 4) * 140;
            bool poison = allowPoison && (i == 2 || i == 5); // Specific flowers are toxic
            items.push_back({{x, y, 100, 100}, true, poison});
        }
    };

    while (!WindowShouldClose()) {
        Vector2 tap = GetMousePosition();
        bool tapped = IsMouseButtonPressed(MOUSE_LEFT_BUTTON);

        // --- UPDATE LOGIC ---
        if (stage == HATCHING) {
            if (tapped) {
                progress += 20;
                if (progress >= 100) {
                    stage = CLEANER;
                    progress = 0;
                    spawnItems(8, false);
                }
            }
        }
        else if (stage == CLEANER || stage == NURSE) {
            if (tapped) {
                for (auto& c : items) {
                    if (c.active && CheckCollisionPointRec(tap, c.rect)) {
                        c.active = false;
                        progress++;
                    }
                }
            }
            if (progress >= 8) {
                progress = 0;
                if (stage == CLEANER) { stage = NURSE; spawnItems(8, false); }
                else if (stage == NURSE) { stage = FORAGER; spawnItems(8, true); }
            }
        }
        else if (stage == FORAGER) {
            if (tapped) {
                for (auto& f : items) {
                    if (f.active && CheckCollisionPointRec(tap, f.rect)) {
                        f.active = false;
                        if (f.isPoison) {
                            stage = EXILED; // Caught bringing poison nectar!
                            hp = 100;
                            progress = 0;
                        } else {
                            progress++;
                            if (progress >= 5) {
                                stage = QUEEN_RTS;
                                workers = {
                                    {{200, 300}, {200, 300}, false, false},
                                    {{300, 350}, {300, 350}, false, true}, // Slacker bee!
                                    {{400, 300}, {400, 300}, false, false}
                                };
                            }
                        }
                    }
                }
            }
        }
        else if (stage == EXILED) {
            // Survive outside the hive by tapping safe green zones before HP drops
            hp -= 1; // Cold & hunger drain
            if (tapped) {
                hp += 25;
                if (hp > 100) hp = 100;
                progress++;
            }
            if (hp <= 0) { stage = HATCHING; progress = 0; } // Restart if defeated
            if (progress >= 10) {
                // Survived exile and founded a new colony as Queen!
                stage = QUEEN_RTS;
                workers = {
                    {{200, 300}, {200, 300}, false, false},
                    {{300, 350}, {300, 350}, false, true},
                    {{400, 300}, {400, 300}, false, false}
                };
            }
        }
        else if (stage == QUEEN_RTS) {
            if (tapped) {
                // Check if user tapped "Banish Slackers" button (top right)
                if (CheckCollisionPointRec(tap, {560, 20, 210, 50})) {
                    for (int i = workers.size() - 1; i >= 0; i--) {
                        if (workers[i].slacking) workers.erase(workers.begin() + i);
                    }
                } else {
                    // Select a worker or command selected workers to move
                    bool clickedBee = false;
                    for (auto& w : workers) {
                        if (CheckCollisionPointCircle(tap, w.pos, 25)) {
                            w.selected = !w.selected;
                            clickedBee = true;
                        }
                    }
                    if (!clickedBee) {
                        for (auto& w : workers) {
                            if (w.selected && !w.slacking) w.target = tap;
                        }
                    }
                }
            }
            // Move workers toward Queen's order
            for (auto& w : workers) {
                if (w.pos.x < w.target.x) w.pos.x += 2;
                if (w.pos.x > w.target.x) w.pos.x -= 2;
                if (w.pos.y < w.target.y) w.pos.y += 2;
                if (w.pos.y > w.target.y) w.pos.y -= 2;
            }
        }

        // --- DRAW GRAPHICS ---
        BeginDrawing();
        ClearBackground(stage == EXILED ? DARKBLUE : RAYWHITE);

        if (stage == HATCHING) {
            DrawText("STAGE 1: HATCHING", 240, 150, 30, BLACK);
            DrawText("Tap anywhere repeatedly to break out of your wax cell!", 130, 220, 20, DARKGRAY);
            DrawRectangle(250, 300, progress * 3, 40, GOLD);
            DrawRectangleLines(250, 300, 300, 40, BLACK);
        }
        else if (stage == CLEANER || stage == NURSE || stage == FORAGER) {
            const char* title = (stage == CLEANER) ? "STAGE 2: CLEANER (Tap dirty brown cells)" :
                                (stage == NURSE)   ? "STAGE 3: NURSE (Tap hungry larvae to feed)" :
                                                     "STAGE 4: FORAGER (Avoid dark purple toxic flowers!)";
            DrawText(title, 60, 50, 24, BLACK);

            for (const auto& c : items) {
                if (!c.active) continue;
                Color col = (stage == CLEANER) ? BROWN :
                            (stage == NURSE)   ? PINK :
                            (c.isPoison ? PURPLE : ORANGE);
                DrawRectangleRec(c.rect, col);
                DrawRectangleLinesEx(c.rect, 3, BLACK);
            }
        }
        else if (stage == EXILED) {
            DrawText("EXILED! You brought toxic nectar to the hive!", 120, 80, 26, RED);
            DrawText("Tap fast to forage safe food and survive the cold!", 130, 140, 20, WHITE);
            DrawText(TextFormat("Survival Health: %d | Days Survived: %d / 10", hp, progress), 160, 250, 24, YELLOW);
        }
        else if (stage == QUEEN_RTS) {
            DrawText("STAGE 5: QUEEN BEE COMMAND (Generals Mode)", 40, 30, 22, BLACK);
            DrawText("Tap bees to select, tap ground to send foraging. Red bees are slacking!", 40, 70, 18, DARKGRAY);

            // Banish button
            DrawRectangle(560, 20, 210, 50, RED);
            DrawText("BANISH SLACKERS", 575, 38, 18, WHITE);

            for (const auto& w : workers) {
                Color col = w.slacking ? RED : GOLD;
                DrawCircleV(w.pos, 22, col);
                if (w.selected) DrawCircleLines(w.pos.x, w.pos.y, 28, GREEN);
            }
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
