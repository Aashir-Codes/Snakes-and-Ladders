// ===========================================================================
//  Snakes & Ladders - game logic (declarations)
//
//  Pure logic: no rendering, no OS-specific calls. Both the console driver
//  (final.cpp) and the Raylib GUI (main.cpp) include this file.
// ===========================================================================
#ifndef GAME_H
#define GAME_H

//----------------------------- CONSTANTS -----------------------------------
const int NUM_PLAYERS = 2;
const int WIN_SQUARE = 100;

// Event codes describing what happened on a move (used by the UI).
const int EVENT_NONE = 0;      // normal move
const int EVENT_OVERSHOOT = 1; // rolled past 100, move forfeited
const int EVENT_SNAKE = 2;     // landed on a snake head, slid down
const int EVENT_LADDER = 3;    // landed on a ladder bottom, climbed up
const int EVENT_WIN = 4;       // landed exactly on 100

//------------------------- MOVE RESULT STRUCT ------------------------------
struct MoveResult {
  int player;    // who moved (0 or 1)
  int dice;      // dice value rolled
  int from;      // position before the move
  int rawTarget; // from + dice (before snake/ladder is applied)
  int to;        // final position after snake/ladder
  int event;     // one of the EVENT_* codes above
  bool won;      // true if this move won the game
};

//------------------------- SHARED GAME STATE -------------------------------
// snakes[0][i] = head (higher square), snakes[1][i] = tail (lower square)
// ladders[0][i] = bottom (lower square), ladders[1][i] = top (higher square)
extern int **snakes;
extern int **ladders;
extern int snakeCount;
extern int ladderCount;

extern char playerNames[NUM_PLAYERS][50];
extern char playerSym[NUM_PLAYERS];
extern int *playerPos;  // current square of each player (0 = start)
extern int currentTurn; // whose turn it is (0 or 1)
extern int winner;      // index of the winner, or -1 while nobody has won

//----------------------------- FUNCTIONS -----------------------------------
int **loadPairs(const char *filename, int &count);
void initGame();
void cleanupGame();
void resetGame(); // put both players back to the start

int rollDice();                // 1..6
int resolvePosition(int square); // apply snake/ladder, return final square
bool checkWin(int position);   // true if position == 100
MoveResult applyMove(int dice); // move current player, advance the turn

#endif // GAME_H
