// ===========================================================================
//  Snakes & Ladders - game logic (implementation)
//
//  Pure logic: no rendering, no OS-specific calls.
// ===========================================================================
#include "game.h"

#include <cstdlib> // rand, exit
#include <fstream> // ifstream
#include <iostream>

using namespace std;

//----------------------- BOARD DATA (dynamic arrays) -----------------------
int **snakes = nullptr;
int **ladders = nullptr;
int snakeCount = 0;
int ladderCount = 0;

//----------------------------- PLAYERS -------------------------------------
char playerNames[NUM_PLAYERS][50] = {};
char playerSym[NUM_PLAYERS] = {};
int *playerPos = nullptr;
int currentTurn = 0;
int winner = -1;

//------------------------- LOAD BOARD FROM FILE ----------------------------
// File format: first line = number of pairs, then one "from to" pair per line.
int **loadPairs(const char *filename, int &count) {
  ifstream fin(filename);
  if (!fin) {
    cout << "Error: could not open " << filename << "\n";
    exit(1);
  }

  fin >> count; // first number is how many pairs follow

  int **arr = new int *[2];
  arr[0] = new int[count];
  arr[1] = new int[count];

  for (int i = 0; i < count; i++) {
    fin >> arr[0][i]; // from
    fin >> arr[1][i]; // to
  }

  fin.close();
  return arr;
}

void initGame() {
  snakes = loadPairs("Snakes.txt", snakeCount);
  ladders = loadPairs("Ladders.txt", ladderCount);

  playerPos = new int[NUM_PLAYERS];
  for (int i = 0; i < NUM_PLAYERS; i++)
    playerPos[i] = 0;

  currentTurn = 0;
  winner = -1;
}

void cleanupGame() {
  if (snakes) {
    delete[] snakes[0];
    delete[] snakes[1];
    delete[] snakes;
    snakes = nullptr;
  }
  if (ladders) {
    delete[] ladders[0];
    delete[] ladders[1];
    delete[] ladders;
    ladders = nullptr;
  }
  delete[] playerPos;
  playerPos = nullptr;
}

void resetGame() {
  for (int i = 0; i < NUM_PLAYERS; i++)
    playerPos[i] = 0;
  currentTurn = 0;
  winner = -1;
}

//------------------------------ DICE ---------------------------------------
int rollDice() { return rand() % 6 + 1; }

//--------------------- SNAKE / LADDER RESOLUTION ---------------------------
// The shipped board never puts a snake head and a ladder bottom on the same
// square. This precedence (snake checked first) is kept only as a safety net:
// if a hand-edited board ever creates such an overlap, the snake wins.
int resolvePosition(int square) {
  for (int i = 0; i < snakeCount; i++)
    if (square == snakes[0][i])
      return snakes[1][i];

  for (int i = 0; i < ladderCount; i++)
    if (square == ladders[0][i])
      return ladders[1][i];

  return square;
}

//------------------------------ WIN ----------------------------------------
bool checkWin(int position) { return position == WIN_SQUARE; }

//------------------------------ MOVE ---------------------------------------
// Rule: you must land exactly on 100. Rolling past 100 forfeits the move.
MoveResult applyMove(int dice) {
  MoveResult res;
  res.player = currentTurn;
  res.dice = dice;
  res.from = playerPos[currentTurn];
  res.rawTarget = res.from + dice;
  res.event = EVENT_NONE;
  res.won = false;

  if (res.rawTarget > WIN_SQUARE) {
    res.to = res.from; // overshoot: move forfeited
    res.event = EVENT_OVERSHOOT;
  } else {
    int landed = res.rawTarget;
    int resolved = resolvePosition(landed);
    res.to = resolved;

    if (resolved < landed)
      res.event = EVENT_SNAKE;
    else if (resolved > landed)
      res.event = EVENT_LADDER;

    playerPos[currentTurn] = res.to;

    if (checkWin(res.to)) {
      res.event = EVENT_WIN;
      res.won = true;
      winner = currentTurn;
    }
  }

  if (!res.won)
    currentTurn = (currentTurn + 1) % NUM_PLAYERS;

  return res;
}
