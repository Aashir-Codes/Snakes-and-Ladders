// ===========================================================================
//  Snakes & Ladders - Raylib GUI (cross-platform: Linux / macOS / Windows)
//
//  Features:
//    - Menu: "AI vs Human" and "Human vs Human"
//    - Maximized, resizable window; the board scales to fit
//    - Bold sans-serif font (Roboto-Bold.ttf) for all text
//    - Sound effects for dice, snake, ladder, win, button click
//    - AI auto-rolls ~1 second after its turn begins
//
//  Controls (in game):
//    SPACE / click die  -> roll (human turns)
//    R                  -> restart the current match
//    M                  -> back to menu
//    ESC                -> quit
// ===========================================================================
#include "raylib.h"
#include "game.h"

#include <cmath>
#include <cstdio>  // snprintf
#include <cstdlib> // srand
#include <ctime>   // time
#include <cstring> // strcpy, strlen

// --------------------------- global assets ---------------------------------
static Font  gFont;
static Sound sfxDice, sfxSnake, sfxLadder, sfxWin, sfxClick;
static bool  gAudio = false; // true once the audio device is up

// --------------------------- small helpers ---------------------------------
static Vector2 vadd(Vector2 a, Vector2 b) { return {a.x + b.x, a.y + b.y}; }
static Vector2 vsub(Vector2 a, Vector2 b) { return {a.x - b.x, a.y - b.y}; }
static Vector2 vscale(Vector2 a, float s) { return {a.x * s, a.y * s}; }
static Vector2 vlerp(Vector2 a, Vector2 b, float t) {
  return {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t};
}
static float vlen(Vector2 a) { return sqrtf(a.x * a.x + a.y * a.y); }
static Vector2 vnorm(Vector2 a) {
  float l = vlen(a);
  return (l < 0.0001f) ? Vector2{0, 0} : Vector2{a.x / l, a.y / l};
}
static Vector2 vperp(Vector2 a) { return {-a.y, a.x}; }

static void text(const char *s, float x, float y, float size, Color c) {
  DrawTextEx(gFont, s, {x, y}, size, size * 0.05f, c);
}
static float textW(const char *s, float size) {
  return MeasureTextEx(gFont, s, size, size * 0.05f).x;
}
static void textCentered(const char *s, float cx, float y, float size, Color c) {
  text(s, cx - textW(s, size) / 2.0f, y, size, c);
}

static void playSfx(Sound s) {
  if (gAudio) PlaySound(s);
}

// ----------------------------- layout --------------------------------------
struct Layout {
  float boardX, boardY, boardSize, cell;
  Rectangle panel;
};

static Layout computeLayout() {
  float W = (float)GetScreenWidth();
  float H = (float)GetScreenHeight();
  float margin = 24.0f;
  float gap = 24.0f;
  float panelW = 360.0f;
  float availW = W - panelW - gap - margin * 2.0f;
  float availH = H - margin * 2.0f;
  float boardSize = fminf(availW, availH);
  if (boardSize < 200.0f) boardSize = 200.0f;

  // Center the whole board + panel group in the window.
  float totalW = boardSize + gap + panelW;
  float startX = (W - totalW) / 2.0f;
  if (startX < margin) startX = margin;

  Layout L;
  L.boardSize = boardSize;
  L.cell = boardSize / 10.0f;
  L.boardX = startX;
  L.boardY = (H - boardSize) / 2.0f;
  L.panel = {startX + boardSize + gap, L.boardY, panelW, boardSize};
  return L;
}

// Map a board square (1..100) to the pixel center of its cell.
// Square 1 = bottom-left, 100 = top-left, rows alternate direction.
static Vector2 squareCenter(int square, const Layout &L) {
  if (square < 1) square = 1;
  int idx = square - 1;
  int rowFromBottom = idx / 10;
  int inRow = idx % 10;
  int col = (rowFromBottom % 2 == 0) ? inRow : (9 - inRow);
  int screenRow = 9 - rowFromBottom;
  float x = L.boardX + col * L.cell + L.cell / 2.0f;
  float y = L.boardY + screenRow * L.cell + L.cell / 2.0f;
  return {x, y};
}

// ----------------------------- colours -------------------------------------
static const Color C_CREAM = {250, 247, 178, 255};
static const Color C_GREEN = {120, 200, 120, 255};
static const Color C_BLUE  = {125, 205, 235, 255};
static const Color C_REDHD = {231, 76, 60, 255};
static const Color C_NAVY  = {28, 40, 90, 255};
static const Color C_YELLOW = {247, 223, 60, 255};

static bool isSnakeHead(int square) {
  for (int i = 0; i < snakeCount; i++)
    if (snakes[0][i] == square) return true;
  return false;
}

static Color cellColor(int square) {
  if (isSnakeHead(square)) return C_REDHD; // snake-head cells are red
  int idx = square - 1;
  int row = idx / 10, col = idx % 10;
  int k = (row + col) % 3;
  return (k == 0) ? C_CREAM : (k == 1) ? C_GREEN : C_BLUE;
}

// ------------------------- board / pieces ----------------------------------
static void drawBoard(const Layout &L) {
  // Yellow frame behind the grid.
  DrawRectangle((int)(L.boardX - 10), (int)(L.boardY - 10),
                (int)(L.boardSize + 20), (int)(L.boardSize + 20), C_YELLOW);

  for (int s = 1; s <= 100; s++) {
    Vector2 c = squareCenter(s, L);
    Rectangle r = {c.x - L.cell / 2, c.y - L.cell / 2, L.cell, L.cell};
    DrawRectangleRec(r, cellColor(s));
    DrawRectangleLinesEx(r, 1.5f, Fade(BLACK, 0.55f));

    float fs = L.cell * 0.34f;
    Color numCol = isSnakeHead(s) ? WHITE : C_NAVY;
    textCentered(TextFormat("%d", s), c.x, c.y - fs / 2.0f, fs, numCol);
  }
}

static void drawLadder(Vector2 bottom, Vector2 top, float cell) {
  Vector2 dir = vnorm(vsub(top, bottom));
  Vector2 side = vscale(vperp(dir), cell * 0.16f);
  Color rail = {40, 120, 200, 255};   // blue ladder, like the reference
  Color rung = {30, 100, 175, 255};
  float railW = fmaxf(3.0f, cell * 0.06f);

  DrawLineEx(vadd(bottom, side), vadd(top, side), railW, rail);
  DrawLineEx(vsub(bottom, side), vsub(top, side), railW, rail);

  float len = vlen(vsub(top, bottom));
  int rungs = (int)(len / (cell * 0.32f));
  if (rungs < 2) rungs = 2;
  for (int i = 0; i <= rungs; i++) {
    float t = (float)i / rungs;
    Vector2 p = vlerp(bottom, top, t);
    DrawLineEx(vadd(p, side), vsub(p, side), railW * 0.8f, rung);
  }
}

static void drawSnake(Vector2 head, Vector2 tail, Color body, float cell) {
  Vector2 dir = vnorm(vsub(tail, head));
  Vector2 perp = vperp(dir);
  int seg = 40;
  float amp = cell * 0.32f;
  float baseR = cell * 0.20f;

  Color outline = {(unsigned char)(body.r * 0.55f),
                   (unsigned char)(body.g * 0.55f),
                   (unsigned char)(body.b * 0.55f), 255};

  // Body: outline pass then fill pass, so it reads as a cartoon snake.
  for (int pass = 0; pass < 2; pass++) {
    Vector2 prev = head;
    for (int i = 0; i <= seg; i++) {
      float t = (float)i / seg;
      Vector2 base = vlerp(head, tail, t);
      float wob = sinf(t * PI * 3.0f) * amp * (1.0f - t * 0.35f);
      Vector2 p = vadd(base, vscale(perp, wob));
      float rr = baseR * (1.0f - t * 0.6f) + cell * 0.05f;
      float r = (pass == 0) ? rr + cell * 0.05f : rr;
      Color col = (pass == 0) ? outline : body;
      DrawCircleV(p, r, col);
      if (i > 0) DrawLineEx(prev, p, r * 2.0f, col);
      prev = p;
    }
  }

  // Head with eyes + forked tongue.
  DrawCircleV(head, baseR * 1.4f, body);
  DrawCircleV(head, baseR * 1.4f, Fade(outline, 0.0f));
  DrawCircleLines((int)head.x, (int)head.y, baseR * 1.4f, outline);
  Vector2 eo = vscale(perp, baseR * 0.55f);
  Vector2 fwd = vscale(dir, -baseR * 0.4f);
  float er = fmaxf(2.0f, baseR * 0.35f);
  DrawCircleV(vadd(vadd(head, eo), fwd), er, WHITE);
  DrawCircleV(vadd(vsub(head, eo), fwd), er, WHITE);
  DrawCircleV(vadd(vadd(head, eo), fwd), er * 0.5f, BLACK);
  DrawCircleV(vadd(vsub(head, eo), fwd), er * 0.5f, BLACK);
  Vector2 tb = vadd(head, vscale(dir, -baseR * 1.4f));
  Vector2 tt = vadd(head, vscale(dir, -baseR * 2.4f));
  DrawLineEx(tb, tt, fmaxf(1.5f, cell * 0.03f), RED);
}

static Color snakeColor(int i) {
  static const Color cols[] = {
      {150, 80, 200, 255}, {60, 140, 220, 255}, {70, 170, 90, 255},
      {235, 150, 40, 255}, {210, 70, 70, 255},  {90, 190, 160, 255},
  };
  return cols[i % (int)(sizeof(cols) / sizeof(cols[0]))];
}

static Color tokenColor(int player) {
  return player == 0 ? (Color){20, 20, 20, 255} : (Color){235, 235, 235, 255};
}

static void drawToken(Vector2 pos, int player, float cell) {
  Vector2 off = {player == 0 ? -cell * 0.18f : cell * 0.18f, cell * 0.14f};
  Vector2 p = vadd(pos, off);
  float r = cell * 0.20f;
  DrawCircleV(p, r + 2, WHITE);
  DrawCircleV(p, r, tokenColor(player));
  DrawCircleLines((int)p.x, (int)p.y, r, DARKGRAY);
  float fs = cell * 0.26f;
  textCentered(TextFormat("%c", playerSym[player]), p.x, p.y - fs / 2, fs,
               player == 0 ? WHITE : BLACK);
}

static void drawDie(Rectangle box, int value) {
  DrawRectangleRounded(box, 0.2f, 8, RAYWHITE);
  DrawRectangleRoundedLinesEx(box, 0.2f, 8, 2.0f, DARKGRAY);
  float cx = box.x + box.width / 2, cy = box.y + box.height / 2;
  float dx = box.width * 0.26f, dy = box.height * 0.26f;
  float pr = box.width * 0.08f;
  Color pip = C_NAVY;

  bool corners = (value >= 4);
  bool diag2 = (value == 2 || value == 3);
  bool center = (value % 2 == 1);
  bool mids = (value == 6);

  if (corners) {
    DrawCircle((int)(cx - dx), (int)(cy - dy), pr, pip);
    DrawCircle((int)(cx + dx), (int)(cy - dy), pr, pip);
    DrawCircle((int)(cx - dx), (int)(cy + dy), pr, pip);
    DrawCircle((int)(cx + dx), (int)(cy + dy), pr, pip);
  }
  if (diag2) {
    DrawCircle((int)(cx - dx), (int)(cy - dy), pr, pip);
    DrawCircle((int)(cx + dx), (int)(cy + dy), pr, pip);
  }
  if (center) DrawCircle((int)cx, (int)cy, pr, pip);
  if (mids) {
    DrawCircle((int)(cx - dx), (int)cy, pr, pip);
    DrawCircle((int)(cx + dx), (int)cy, pr, pip);
  }
}

// ------------------------------ screens ------------------------------------
enum Screen { SCREEN_MENU, SCREEN_GAME, SCREEN_INSTRUCTIONS };
enum Mode { MODE_AI, MODE_HUMAN };

// A menu button with hover state.
struct MenuButton {
  Rectangle rect;
  const char *label;
  Color base;
};

static bool drawMenuButton(const MenuButton &b, Vector2 mouse) {
  bool hover = CheckCollisionPointRec(mouse, b.rect);
  Rectangle r = b.rect;
  if (hover) { r.x -= 6; r.y -= 4; r.width += 12; r.height += 8; }
  // drop shadow
  DrawRectangleRounded({r.x + 4, r.y + 6, r.width, r.height}, 0.35f, 10,
                       Fade(BLACK, 0.35f));
  Color c = hover ? (Color){(unsigned char)fminf(255, b.base.r + 30),
                            (unsigned char)fminf(255, b.base.g + 30),
                            (unsigned char)fminf(255, b.base.b + 30), 255}
                  : b.base;
  DrawRectangleRounded(r, 0.35f, 10, c);
  DrawRectangleRoundedLinesEx(r, 0.35f, 10, 3.0f, Fade(BLACK, 0.5f));
  return hover;
}

// Per-turn phase machine.
enum Phase { PH_IDLE, PH_DICE, PH_MOVE };

int main() {
  srand((unsigned)time(nullptr));
  initGame();

  SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
  InitWindow(1280, 800, "Snakes & Ladders");
  SetWindowState(FLAG_WINDOW_MAXIMIZED); // open scaled to the screen
  SetTargetFPS(60);

  InitAudioDevice();
  gAudio = IsAudioDeviceReady();

  // Load assets (fall back gracefully if any are missing).
  gFont = LoadFontEx("resources/Roboto-Bold.ttf", 72, nullptr, 0);
  if (gFont.texture.id == 0) gFont = GetFontDefault();
  SetTextureFilter(gFont.texture, TEXTURE_FILTER_BILINEAR);

  if (gAudio) {
    sfxDice   = LoadSound("resources/sound.wav");
    sfxSnake  = LoadSound("resources/weird.wav");
    sfxLadder = LoadSound("resources/spring.wav");
    sfxWin    = LoadSound("resources/target.ogg");
    sfxClick  = LoadSound("resources/coin.wav");
  }

  Screen screen = SCREEN_MENU;
  Mode   mode   = MODE_HUMAN;

  // Turn state
  Phase phase = PH_IDLE;
  float phaseT = 0;
  int   shownDie = 1;
  int   animPhase = 0; // 0 = walk from->rawTarget, 1 = jump snake/ladder
  MoveResult pending{};
  float aiTimer = 0;
  char message[160] = "";

  while (!WindowShouldClose()) {
    float dt = GetFrameTime();
    Layout L = computeLayout();
    Vector2 mouse = GetMousePosition();

    // ======================= MENU SCREEN ================================
    if (screen == SCREEN_MENU) {
      float W = (float)GetScreenWidth(), H = (float)GetScreenHeight();

      // Proportioned button stack, centered.
      float bw = fminf(W * 0.42f, 520.0f);
      float bh = fminf(H * 0.11f, 84.0f);
      float bx = W / 2 - bw / 2;
      float spacing = bh * 1.32f;
      float startY = H * 0.44f;

      MenuButton btns[3] = {
          {{bx, startY, bw, bh}, "AI  vs  Human", {214, 69, 55, 255}},
          {{bx, startY + spacing, bw, bh}, "Human  vs  Human",
           {41, 170, 100, 255}},
          {{bx, startY + spacing * 2, bw, bh}, "Game Instructions",
           {52, 120, 200, 255}},
      };
      bool click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

      BeginDrawing();
      // Warm green backdrop like the reference art.
      ClearBackground((Color){70, 130, 55, 255});
      DrawRectangleGradientV(0, 0, (int)W, (int)H, (Color){95, 160, 70, 255},
                             (Color){45, 95, 40, 255});

      // Title with shadow.
      float ts = fminf(W * 0.09f, 110.0f);
      textCentered("SNAKES & LADDERS", W / 2 + 4, H * 0.16f + 4, ts,
                   Fade(BLACK, 0.4f));
      textCentered("SNAKES & LADDERS", W / 2, H * 0.16f, ts, C_YELLOW);
      textCentered("A Programming Fundamentals Project", W / 2, H * 0.16f + ts,
                   fminf(W * 0.022f, 26.0f), RAYWHITE);

      int hovered = -1;
      for (int i = 0; i < 3; i++) {
        bool hov = drawMenuButton(btns[i], mouse);
        if (hov) hovered = i;
        float fs = bh * 0.42f;
        textCentered(btns[i].label, btns[i].rect.x + btns[i].rect.width / 2,
                     btns[i].rect.y + btns[i].rect.height / 2 - fs / 2, fs,
                     WHITE);
      }

      textCentered("ESC to quit", W / 2, startY + spacing * 3 + 10,
                   fminf(W * 0.02f, 22.0f), Fade(RAYWHITE, 0.8f));

      if (click && hovered >= 0) {
        playSfx(sfxClick);
        if (hovered == 2) {
          screen = SCREEN_INSTRUCTIONS;
        } else {
          mode = (hovered == 0) ? MODE_AI : MODE_HUMAN;
          resetGame();
          phase = PH_IDLE;
          aiTimer = 0;
          if (mode == MODE_AI) {
            strcpy(playerNames[0], "You");
            strcpy(playerNames[1], "Computer");
          } else {
            strcpy(playerNames[0], "Player 1");
            strcpy(playerNames[1], "Player 2");
          }
          playerSym[0] = 'X';
          playerSym[1] = 'O';
          strcpy(message, "Roll the dice to begin!");
          screen = SCREEN_GAME;
        }
      }
      EndDrawing();
      continue;
    }

    // =================== INSTRUCTIONS SCREEN ============================
    if (screen == SCREEN_INSTRUCTIONS) {
      float W = (float)GetScreenWidth(), H = (float)GetScreenHeight();
      Rectangle back = {W / 2 - 130, H * 0.82f, 260, 64};
      bool hb = CheckCollisionPointRec(mouse, back);
      bool click = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
      if ((click && hb) || IsKeyPressed(KEY_M) || IsKeyPressed(KEY_BACKSPACE)) {
        playSfx(sfxClick);
        screen = SCREEN_MENU;
      }

      BeginDrawing();
      ClearBackground((Color){35, 60, 95, 255});
      textCentered("HOW TO PLAY", W / 2, H * 0.08f, fminf(W * 0.06f, 72.0f),
                   C_YELLOW);

      const char *lines[] = {
          "- Two players take turns rolling a die (1-6).",
          "- Move forward by the number you roll.",
          "- Land on a LADDER bottom  ->  climb up.",
          "- Land on a SNAKE head     ->  slide down.",
          "- You must land EXACTLY on 100 to win.",
          "- Rolling past 100 forfeits that move.",
          "",
          "AI vs Human  : the computer rolls automatically.",
          "Human vs Human : two players share the keyboard.",
          "",
          "Controls:  SPACE / click die = roll",
          "           R = restart   M = menu   ESC = quit",
      };
      int n = (int)(sizeof(lines) / sizeof(lines[0]));
      float fs = fminf(W * 0.026f, 30.0f);
      float lx = W * 0.22f;
      float ly = H * 0.22f;
      for (int i = 0; i < n; i++)
        text(lines[i], lx, ly + i * fs * 1.5f, fs, RAYWHITE);

      // Back button.
      Rectangle r = back;
      if (hb) { r.x -= 4; r.y -= 3; r.width += 8; r.height += 6; }
      DrawRectangleRounded(r, 0.35f, 8, hb ? (Color){231, 76, 60, 255}
                                           : (Color){190, 55, 45, 255});
      textCentered("Back to Menu", r.x + r.width / 2,
                   r.y + r.height / 2 - 15, 30, WHITE);
      EndDrawing();
      continue;
    }

    // ======================= GAME SCREEN ================================
    if (IsKeyPressed(KEY_M)) { screen = SCREEN_MENU; continue; }
    if (IsKeyPressed(KEY_R)) {
      resetGame();
      phase = PH_IDLE;
      aiTimer = 0;
      strcpy(message, "New match! Roll the dice.");
    }

    Rectangle dieBox = {L.panel.x + L.panel.width / 2 - 55,
                        L.panel.y + L.panel.height * 0.34f, 110, 110};
    bool clickDie = IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                    CheckCollisionPointRec(mouse, dieBox);
    bool curIsAI = (mode == MODE_AI && currentTurn == 1);

    // ---- decide whether to start a roll ----
    bool startRoll = false;
    if (phase == PH_IDLE && winner == -1) {
      if (curIsAI) {
        aiTimer += dt;
        if (aiTimer >= 1.0f) { startRoll = true; aiTimer = 0; }
      } else if (IsKeyPressed(KEY_SPACE) || clickDie) {
        startRoll = true;
      }
    }

    if (startRoll) {
      int dice = rollDice();
      pending = applyMove(dice); // logic applied; we animate from stored fields
      shownDie = dice;
      playSfx(sfxDice);
      phase = PH_DICE;
      phaseT = 0;
    }

    // ---- dice spin phase ----
    if (phase == PH_DICE) {
      phaseT += dt;
      if (((int)(phaseT * 20)) % 2 == 0) shownDie = rand() % 6 + 1;
      if (phaseT >= 0.5f) {
        shownDie = pending.dice;
        if (pending.event == EVENT_OVERSHOOT) {
          snprintf(message, sizeof(message),
                   "%s rolled %d - need exact 100, move forfeited. %s to roll.",
                   playerNames[pending.player], pending.dice,
                   playerNames[currentTurn]);
          phase = PH_IDLE;
        } else {
          animPhase = 0;
          phaseT = 0;
          phase = PH_MOVE;
        }
      }
    }

    // ---- token move phase ----
    if (phase == PH_MOVE) {
      phaseT += dt * 3.0f;
      if (phaseT >= 1.0f) {
        phaseT = 0;
        bool hasJump = (pending.event == EVENT_SNAKE ||
                        pending.event == EVENT_LADDER);
        if (animPhase == 0 && hasJump) {
          animPhase = 1; // now slide down snake / climb ladder
        } else {
          if (pending.event == EVENT_WIN) {
            playSfx(sfxWin);
            snprintf(message, sizeof(message), "%s reached 100 and WINS!",
                     playerNames[pending.player]);
          } else if (pending.event == EVENT_SNAKE) {
            playSfx(sfxSnake);
            snprintf(message, sizeof(message),
                     "%s hit a snake: %d -> %d! %s to roll.",
                     playerNames[pending.player], pending.rawTarget, pending.to,
                     playerNames[currentTurn]);
          } else if (pending.event == EVENT_LADDER) {
            playSfx(sfxLadder);
            snprintf(message, sizeof(message),
                     "%s climbed a ladder: %d -> %d! %s to roll.",
                     playerNames[pending.player], pending.rawTarget, pending.to,
                     playerNames[currentTurn]);
          } else {
            snprintf(message, sizeof(message), "%s moved to %d. %s to roll.",
                     playerNames[pending.player], pending.to,
                     playerNames[currentTurn]);
          }
          phase = PH_IDLE;
        }
      }
    }

    // Position of the token currently animating.
    Vector2 movePos = {0, 0};
    if (phase == PH_MOVE) {
      int a = (animPhase == 0) ? pending.from : pending.rawTarget;
      int b = (animPhase == 0) ? pending.rawTarget : pending.to;
      movePos = vlerp(squareCenter(a, L), squareCenter(b, L), phaseT);
    }

    // ============================ DRAW ==================================
    BeginDrawing();
    ClearBackground((Color){250, 250, 240, 255});

    drawBoard(L);
    for (int i = 0; i < ladderCount; i++)
      drawLadder(squareCenter(ladders[0][i], L), squareCenter(ladders[1][i], L),
                 L.cell);
    for (int i = 0; i < snakeCount; i++)
      drawSnake(squareCenter(snakes[0][i], L), squareCenter(snakes[1][i], L),
                snakeColor(i), L.cell);

    for (int p = 0; p < NUM_PLAYERS; p++) {
      bool animThis = (phase == PH_MOVE && p == pending.player);
      bool dicing = (phase == PH_DICE && p == pending.player);
      if (animThis)
        drawToken(movePos, p, L.cell);
      else if (dicing)
        drawToken(squareCenter(pending.from, L), p, L.cell);
      else
        drawToken(squareCenter(playerPos[p], L), p, L.cell);
    }

    // ------------------------------ panel -------------------------------
    DrawRectangleRounded(L.panel, 0.03f, 6, (Color){35, 60, 95, 255});
    float px = L.panel.x + 22;
    float py = L.panel.y + 20;
    text("SNAKES & LADDERS", px, py, 30, C_YELLOW);
    text(mode == MODE_AI ? "AI vs Human" : "Human vs Human", px, py + 40, 20,
         Fade(RAYWHITE, 0.85f));

    for (int p = 0; p < NUM_PLAYERS; p++) {
      Color hi = (p == currentTurn && winner == -1) ? C_YELLOW : RAYWHITE;
      text(TextFormat("%s (%c) : square %d", playerNames[p], playerSym[p],
                      playerPos[p]),
           px, py + 90 + p * 30, 22, hi);
    }

    text(winner == -1 ? TextFormat("Turn: %s", playerNames[currentTurn])
                      : "Game over",
         px, py + 160, 24, WHITE);

    drawDie(dieBox, shownDie);
    if (winner == -1 && !curIsAI && phase == PH_IDLE)
      textCentered("SPACE / click to roll", dieBox.x + dieBox.width / 2,
                   dieBox.y + dieBox.height + 12, 18, Fade(RAYWHITE, 0.85f));
    else if (curIsAI && phase == PH_IDLE)
      textCentered("Computer is thinking...", dieBox.x + dieBox.width / 2,
                   dieBox.y + dieBox.height + 12, 18, C_YELLOW);

    // Message (wrapped onto up to two lines).
    {
      float maxw = L.panel.width - 44;
      char line1[160] = "", line2[160] = "";
      int cut = (int)strlen(message);
      if (textW(message, 18) > maxw) {
        for (int i = (int)strlen(message) - 1; i > 0; i--) {
          if (message[i] == ' ') {
            char tmp[160];
            strncpy(tmp, message, i);
            tmp[i] = '\0';
            if (textW(tmp, 18) <= maxw) { cut = i; break; }
          }
        }
      }
      strncpy(line1, message, cut);
      line1[cut] = '\0';
      if (cut < (int)strlen(message)) strcpy(line2, message + cut + 1);
      text(line1, px, L.panel.y + L.panel.height - 150, 18, RAYWHITE);
      text(line2, px, L.panel.y + L.panel.height - 126, 18, RAYWHITE);
    }

    text("R = restart", px, L.panel.y + L.panel.height - 74, 18,
         Fade(RAYWHITE, 0.8f));
    text("M = menu    ESC = quit", px, L.panel.y + L.panel.height - 50, 18,
         Fade(RAYWHITE, 0.8f));

    // Win banner.
    if (winner != -1) {
      Rectangle bn = {L.boardX, L.boardY + L.boardSize / 2 - 50, L.boardSize,
                      100};
      DrawRectangleRec(bn, Fade(BLACK, 0.78f));
      textCentered(TextFormat("%s WINS!", playerNames[winner]),
                   L.boardX + L.boardSize / 2, bn.y + 12, 44, GOLD);
      textCentered("Press R to play again  -  M for menu",
                   L.boardX + L.boardSize / 2, bn.y + 62, 22, RAYWHITE);
    }

    EndDrawing();
  }

  // --------------------------- cleanup -------------------------------------
  if (gAudio) {
    UnloadSound(sfxDice);
    UnloadSound(sfxSnake);
    UnloadSound(sfxLadder);
    UnloadSound(sfxWin);
    UnloadSound(sfxClick);
    CloseAudioDevice();
  }
  UnloadFont(gFont);
  CloseWindow();
  cleanupGame();
  return 0;
}
