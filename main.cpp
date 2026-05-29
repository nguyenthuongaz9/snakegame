#include "raylib.h"
#include <deque>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <ctime>

// ─── Constants ────────────────────────────────────────────────────────────────
const int CELL    = 30;
const int COLS    = 20;
const int ROWS    = 20;
const int BOARD_W = COLS * CELL;   // 600
const int BOARD_H = ROWS * CELL;   // 600
const int WIN_W   = 900;
const int WIN_H   = 700;
const int OX      = (WIN_W - BOARD_W) / 2;   // 150 – board left edge
const int OY      = (WIN_H - BOARD_H) / 2;   // 50  – board top edge

// ─── Texture slots ─────────────────────────────────────────────────────────
enum TexIdx {
    T_HEAD_UP, T_HEAD_DOWN, T_HEAD_LEFT, T_HEAD_RIGHT,
    T_BODY_V, T_BODY_H, T_BODY_TR, T_BODY_TL, T_BODY_BL, T_BODY_BR,
    T_TAIL_UP, T_TAIL_DOWN, T_TAIL_LEFT, T_TAIL_RIGHT,
    T_APPLE, T_COUNT
};

// ─── Game types ───────────────────────────────────────────────────────────────
enum Dir   { DIR_UP = 0, DIR_DOWN, DIR_LEFT, DIR_RIGHT };
enum State { MENU, PLAYING, PAUSED, OVER };

struct Cell { int x, y; };

// ─── Global state ─────────────────────────────────────────────────────────────
Texture2D          tex[T_COUNT];
Sound              sndEat, sndDie;
State              gState   = MENU;
std::deque<Cell>   snake;
Dir                curDir, pendDir;
Cell               food;
int                score, best, prevBest;
float              moveTimer, moveDelay;

// ─── Sound generation (no external files needed) ─────────────────────────────
static Sound BuildSound(float* freqs, float* amps, int nFreqs,
                        float dur, bool sweepDown)
{
    // Use device sample rate (48000) to avoid resampling in LoadSoundFromWave
    const int   RATE = 48000;
    const int   n    = (int)(RATE * dur);

    // Allocate via MemAlloc so raylib's RL_FREE is safe to use on it
    short* buf = (short*)MemAlloc(n * sizeof(short));

    for (int i = 0; i < n; i++) {
        float t   = (float)i / RATE;
        float env = 1.0f - (float)i / n;
        float s   = 0;
        if (sweepDown) {
            float freq = freqs[0] - amps[0] * ((float)i / n);
            s = sinf(2.0f * PI * freq * t);
        } else {
            for (int j = 0; j < nFreqs; j++)
                s += amps[j] * sinf(2.0f * PI * freqs[j] * t);
        }
        buf[i] = (short)(env * env * 14000.0f * s);
    }

    Wave w       = {};
    w.frameCount = n;
    w.sampleRate = RATE;
    w.sampleSize = 16;
    w.channels   = 1;
    w.data       = buf;

    Sound snd = LoadSoundFromWave(w);
    // MemFree matches MemAlloc – avoids CRT mismatch with UnloadWave
    MemFree(buf);
    return snd;
}

Sound MakeEatSound() {
    float freqs[] = { 523.25f, 659.25f, 783.99f };
    float amps[]  = { 1.0f,    0.6f,    0.4f    };
    return BuildSound(freqs, amps, 3, 0.18f, false);
}

Sound MakeDieSound() {
    // Sweep from 380 Hz down to 100 Hz over 0.8 s
    float freqs[] = { 380.0f };
    float amps[]  = { 280.0f };   // sweep range
    return BuildSound(freqs, amps, 1, 0.8f, true);
}

// ─── Helpers ──────────────────────────────────────────────────────────────────
void DrawAtCell(Texture2D t, int cx, int cy) {
    DrawTexturePro(t,
        { 0, 0, (float)t.width, (float)t.height },
        { (float)(OX + cx * CELL), (float)(OY + cy * CELL), (float)CELL, (float)CELL },
        { 0, 0 }, 0.0f, WHITE);
}

void SpawnFood() {
    while (true) {
        Cell f = { GetRandomValue(0, COLS - 1), GetRandomValue(0, ROWS - 1) };
        bool hit = false;
        for (auto& c : snake)
            if (c.x == f.x && c.y == f.y) { hit = true; break; }
        if (!hit) { food = f; return; }
    }
}

void StartGame() {
    snake.clear();
    snake.push_back({ 10, 10 });
    snake.push_back({ 9,  10 });
    snake.push_back({ 8,  10 });
    curDir = pendDir = DIR_RIGHT;
    score = 0; moveDelay = 0.15f; moveTimer = 0;
    SpawnFood();
    gState = PLAYING;
}

// ─── Update ───────────────────────────────────────────────────────────────────
void Update(float dt) {
    // Direction input (arrows + WASD, no 180° reversal)
    if ((IsKeyPressed(KEY_UP)    || IsKeyPressed(KEY_W)) && curDir != DIR_DOWN)  pendDir = DIR_UP;
    if ((IsKeyPressed(KEY_DOWN)  || IsKeyPressed(KEY_S)) && curDir != DIR_UP)    pendDir = DIR_DOWN;
    if ((IsKeyPressed(KEY_LEFT)  || IsKeyPressed(KEY_A)) && curDir != DIR_RIGHT) pendDir = DIR_LEFT;
    if ((IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) && curDir != DIR_LEFT)  pendDir = DIR_RIGHT;

    moveTimer += dt;
    if (moveTimer < moveDelay) return;
    moveTimer = 0;
    curDir = pendDir;

    Cell nh = snake.front();
    switch (curDir) {
        case DIR_UP:    nh.y--; break;
        case DIR_DOWN:  nh.y++; break;
        case DIR_LEFT:  nh.x--; break;
        case DIR_RIGHT: nh.x++; break;
    }

    // Wall collision
    if (nh.x < 0 || nh.x >= COLS || nh.y < 0 || nh.y >= ROWS) {
        PlaySound(sndDie);
        prevBest = best;
        best     = std::max(best, score);
        gState   = OVER;
        return;
    }
    // Self collision (skip last segment – it will be removed)
    for (int i = 0; i < (int)snake.size() - 1; i++) {
        if (snake[i].x == nh.x && snake[i].y == nh.y) {
            PlaySound(sndDie);
            prevBest = best;
            best     = std::max(best, score);
            gState   = OVER;
            return;
        }
    }

    snake.push_front(nh);
    if (nh.x == food.x && nh.y == food.y) {
        score += 10;
        PlaySound(sndEat);
        moveDelay = std::max(0.05f, moveDelay - 0.003f);
        SpawnFood();
    } else {
        snake.pop_back();
    }
}

// ─── Draw helpers ─────────────────────────────────────────────────────────────
void DrawBoard() {
    for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++) {
            Color col = ((r + c) % 2 == 0)
                ? Color{ 173, 217, 82,  255 }
                : Color{ 162, 209, 73,  255 };
            DrawRectangle(OX + c * CELL, OY + r * CELL, CELL, CELL, col);
        }
    // Border
    DrawRectangleLinesEx(
        Rectangle{ (float)(OX - 2), (float)(OY - 2),
                   (float)(BOARD_W + 4), (float)(BOARD_H + 4) },
        3.0f, Color{ 50, 120, 50, 255 });
}

Texture2D BodyTex(Cell prev, Cell curr, Cell nxt) {
    int dx1 = prev.x - curr.x, dy1 = prev.y - curr.y;
    int dx2 = nxt.x  - curr.x, dy2 = nxt.y  - curr.y;

    if (dx1 != 0 && dx2 != 0) return tex[T_BODY_H];
    if (dy1 != 0 && dy2 != 0) return tex[T_BODY_V];

    bool goRight = (dx1 == 1  || dx2 == 1);
    bool goLeft  = (dx1 == -1 || dx2 == -1);
    bool goUp    = (dy1 == -1 || dy2 == -1);
    bool goDown  = (dy1 == 1  || dy2 == 1);

    if (goRight && goUp)   return tex[T_BODY_TR];
    if (goLeft  && goUp)   return tex[T_BODY_TL];
    if (goRight && goDown) return tex[T_BODY_BR];
                           return tex[T_BODY_BL];
}

void DrawSnake() {
    const Texture2D headTex[] = {
        tex[T_HEAD_UP], tex[T_HEAD_DOWN], tex[T_HEAD_LEFT], tex[T_HEAD_RIGHT]
    };

    int n = (int)snake.size();
    for (int i = 0; i < n; i++) {
        Texture2D t;
        if (i == 0) {
            t = headTex[curDir];
        } else if (i == n - 1) {
            int dx = snake[i].x - snake[i-1].x;
            int dy = snake[i].y - snake[i-1].y;
            if      (dx ==  1) t = tex[T_TAIL_RIGHT];
            else if (dx == -1) t = tex[T_TAIL_LEFT];
            else if (dy ==  1) t = tex[T_TAIL_DOWN];
            else               t = tex[T_TAIL_UP];
        } else {
            t = BodyTex(snake[i-1], snake[i], snake[i+1]);
        }
        DrawAtCell(t, snake[i].x, snake[i].y);
    }
}

void DrawHUD() {
    DrawText(TextFormat("SCORE: %d", score),
             OX, OY - 40, 26, WHITE);

    const char* b = TextFormat("BEST: %d", std::max(best, score));
    DrawText(b, OX + BOARD_W - MeasureText(b, 26), OY - 40, 26, YELLOW);

    const char* hint = "Arrows / WASD     P = Pause";
    DrawText(hint,
             OX + BOARD_W / 2 - MeasureText(hint, 15) / 2,
             OY + BOARD_H + 10, 15, DARKGRAY);
}

void DrawOverlay(const char* title, Color col) {
    DrawRectangle(0, 0, WIN_W, WIN_H, Color{ 0, 0, 0, 150 });
    DrawText(title, WIN_W / 2 - MeasureText(title, 64) / 2, WIN_H / 2 - 110, 64, col);

    const char* sc = TextFormat("Score: %d", score);
    DrawText(sc, WIN_W / 2 - MeasureText(sc, 32) / 2, WIN_H / 2 - 15, 32, WHITE);

    if (gState == OVER && score > 0 && score > prevBest) {
        const char* hs = "NEW HIGH SCORE!";
        DrawText(hs, WIN_W / 2 - MeasureText(hs, 24) / 2, WIN_H / 2 + 30, 24, YELLOW);
    }

    const char* hint = (gState == OVER)
        ? "ENTER = Retry     ESC = Menu"
        : "P / ESC = Resume";
    DrawText(hint, WIN_W / 2 - MeasureText(hint, 20) / 2, WIN_H / 2 + 80, 20, LIGHTGRAY);
}

void DrawMenu() {
    // Title
    const char* title = "SNAKE";
    DrawText(title, WIN_W / 2 - MeasureText(title, 80) / 2, 160, 80, GREEN);

    // Decorative snake body below title
    for (int i = 0; i < 6; i++)
        DrawRectangle(WIN_W / 2 - 90 + i * 30, 260, 28, 28, Color{ 100, 200, 80, 200 });
    DrawRectangle(WIN_W / 2 - 90 + 6 * 30, 260, 28, 28, Color{ 80, 170, 60, 200 }); // apple

    DrawText("ENTER or SPACE  –  Start",
             WIN_W / 2 - MeasureText("ENTER or SPACE  –  Start", 24) / 2, 320, 24, WHITE);
    DrawText("Arrow Keys / WASD  |  P to Pause  |  ESC to Quit",
             WIN_W / 2 - MeasureText("Arrow Keys / WASD  |  P to Pause  |  ESC to Quit", 17) / 2,
             365, 17, LIGHTGRAY);

    if (best > 0) {
        const char* b = TextFormat("Best Score: %d", best);
        DrawText(b, WIN_W / 2 - MeasureText(b, 28) / 2, 430, 28, YELLOW);
    }
}

// ─── Main ─────────────────────────────────────────────────────────────────────
int main() {
    SetRandomSeed((unsigned int)time(nullptr));
    InitWindow(WIN_W, WIN_H, "Snake Game");
    SetTargetFPS(60);
    InitAudioDevice();

    // Load textures
    tex[T_HEAD_UP]    = LoadTexture("Graphics/head_up.png");
    tex[T_HEAD_DOWN]  = LoadTexture("Graphics/head_down.png");
    tex[T_HEAD_LEFT]  = LoadTexture("Graphics/head_left.png");
    tex[T_HEAD_RIGHT] = LoadTexture("Graphics/head_right.png");
    tex[T_BODY_V]     = LoadTexture("Graphics/body_vertical.png");
    tex[T_BODY_H]     = LoadTexture("Graphics/body_horizontal.png");
    tex[T_BODY_TR]    = LoadTexture("Graphics/body_topright.png");
    tex[T_BODY_TL]    = LoadTexture("Graphics/body_topleft.png");
    tex[T_BODY_BL]    = LoadTexture("Graphics/body_bottomleft.png");
    tex[T_BODY_BR]    = LoadTexture("Graphics/body_bottomright.png");
    tex[T_TAIL_UP]    = LoadTexture("Graphics/tail_up.png");
    tex[T_TAIL_DOWN]  = LoadTexture("Graphics/tail_down.png");
    tex[T_TAIL_LEFT]  = LoadTexture("Graphics/tail_left.png");
    tex[T_TAIL_RIGHT] = LoadTexture("Graphics/tail_right.png");
    tex[T_APPLE]      = LoadTexture("Graphics/apple.png");

    sndEat   = MakeEatSound();
    sndDie   = MakeDieSound();
    best     = 0;
    prevBest = 0;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();

        switch (gState) {
            case MENU:
                if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) StartGame();
                break;
            case PLAYING:
                if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE)) gState = PAUSED;
                else Update(dt);
                break;
            case PAUSED:
                if (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE)) gState = PLAYING;
                break;
            case OVER:
                if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) StartGame();
                if (IsKeyPressed(KEY_ESCAPE)) gState = MENU;
                break;
        }

        BeginDrawing();
        ClearBackground(Color{ 30, 30, 30, 255 });

        if (gState == MENU) {
            DrawMenu();
        } else {
            DrawBoard();
            DrawAtCell(tex[T_APPLE], food.x, food.y);
            DrawSnake();
            DrawHUD();
            if (gState == PAUSED) DrawOverlay("PAUSED",    WHITE);
            if (gState == OVER)   DrawOverlay("GAME OVER", RED);
        }

        EndDrawing();
    }

    for (int i = 0; i < T_COUNT; i++) UnloadTexture(tex[i]);
    UnloadSound(sndEat);
    UnloadSound(sndDie);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
