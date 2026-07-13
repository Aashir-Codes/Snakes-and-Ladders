// ===========================================================================
//  Snakes & Ladders - console test driver
//
//  A small text version used to verify the game logic in game.cpp.
//  The real GUI lives in main.cpp (Raylib). Build this with:
//      g++ -std=c++11 final.cpp game.cpp -o snl_console
// ===========================================================================
#include "game.h"

#include <cstdlib> // srand
#include <ctime>   // time
#include <iostream>

using namespace std;

void inputNames() {
  for (int i = 0; i < NUM_PLAYERS; i++) {
    cout << "Enter name for Player " << (i + 1) << ": ";
    cin.getline(playerNames[i], 50);
    cout << "Enter symbol for Player " << (i + 1) << ": ";
    cin >> playerSym[i];
    cin.ignore(); // drop the leftover newline before the next getline
  }
}

void reportMove(const MoveResult &m) {
  cout << playerNames[m.player] << " (" << playerSym[m.player] << ") rolled "
       << m.dice << " : " << m.from << " -> ";

  switch (m.event) {
  case EVENT_OVERSHOOT:
    cout << m.from << "  [need exact 100, move forfeited]";
    break;
  case EVENT_SNAKE:
    cout << m.to << "  [bitten by a snake! " << m.rawTarget << " -> " << m.to
         << "]";
    break;
  case EVENT_LADDER:
    cout << m.to << "  [climbed a ladder! " << m.rawTarget << " -> " << m.to
         << "]";
    break;
  case EVENT_WIN:
    cout << m.to << "  [reached 100 - WINS!]";
    break;
  default:
    cout << m.to;
    break;
  }
  cout << "\n";
}

int main() {
  srand((unsigned)time(nullptr));

  initGame();
  inputNames();

  cout << "\n=== Snakes & Ladders ===\n";
  cout << "Press ENTER to roll the dice.\n\n";

  while (winner == -1) {
    cout << "-- " << playerNames[currentTurn] << "'s turn (at square "
         << playerPos[currentTurn] << ") --";
    cin.get();

    int dice = rollDice();
    MoveResult m = applyMove(dice);
    reportMove(m);
    cout << "\n";
  }

  cout << "\n*** " << playerNames[winner] << " wins the game! ***\n";

  cleanupGame();
  return 0;
}
