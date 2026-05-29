# 🐍 Snake Game

A polished, classic Snake game built in modern **C++** with the [raylib](https://www.raylib.com/) graphics library. Featuring sprite-based rendering, procedurally generated sound effects, smooth grid movement, and a clean menu / pause / game-over flow.

<p align="center">
  <img src="https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white" alt="C++17">
  <img src="https://img.shields.io/badge/raylib-6.0-white?logo=raylib&logoColor=black" alt="raylib 6.0">
  <img src="https://img.shields.io/badge/platform-Windows-0078D6?logo=windows&logoColor=white" alt="Windows">
</p>

---

## ✨ Features

- **Sprite-based snake** — head, body, tail and corner segments are drawn with directional textures for a smooth, connected look.
- **Procedural audio** — eat and death sound effects are generated at runtime from sine waves (no external `.wav`/`.mp3` files needed).
- **Progressive difficulty** — the snake speeds up slightly every time it eats.
- **Smart food spawning** — apples never spawn on top of the snake.
- **Full game-state flow** — Menu → Playing → Paused → Game Over, with a high-score tracker and a "New High Score!" celebration.
- **Responsive controls** — Arrow keys *or* WASD, with built-in protection against instant 180° self-reversal.

---

## 🎮 Controls

| Action          | Keys                       |
| --------------- | -------------------------- |
| Move            | `↑ ↓ ← →` or `W A S D`     |
| Start game      | `Enter` / `Space`          |
| Pause / Resume  | `P` or `Esc`               |
| Retry (on death)| `Enter` / `Space`          |
| Back to menu    | `Esc`                      |

---

## 🛠️ Build & Run (Windows)

### Prerequisites

- A C++ compiler with C++17 support — **MinGW-w64 `g++`** is recommended.
- The **raylib** development library. The included `build.bat` expects raylib installed via [Scoop](https://scoop.sh/):

  ```powershell
  scoop install raylib-mingw
  ```

  If raylib lives somewhere else, edit the `RAYLIB` path at the top of `build.bat`.

### Build

```powershell
build.bat            # builds main.cpp -> main.exe (default)
```

The script automatically copies `raylib.dll` into the project folder on first run.

### Run

```powershell
main.exe
```

---

## 📁 Project Structure

```
snakegame/
├── main.cpp          # Game logic, rendering, audio, and entry point
├── build.bat         # One-command build script (MinGW + raylib)
├── raylib.dll        # raylib runtime library (Windows)
└── Graphics/         # Snake & apple sprites
    ├── head_*.png
    ├── body_*.png
    ├── tail_*.png
    └── apple.png
```

---

## 🧩 How It Works

The game runs on a **20 × 20 grid** of 30 px cells, centered inside a 900 × 700 window. The snake is stored as a `std::deque<Cell>` — each tick the head advances one cell (`push_front`) and the tail is removed (`pop_back`), unless an apple was just eaten. Body and corner sprites are chosen on the fly by comparing each segment's neighbours, so the snake always renders as one continuous shape.

Sound effects are synthesized in `BuildSound()` by summing sine waves into a 16-bit PCM buffer and loading it as a raylib `Wave` — meaning the game ships with audio but **zero audio asset files**.

---

## 📜 License

This project is open source and free to use for learning and personal projects.

---

<p align="center">Made with 🐍 and C++</p>
