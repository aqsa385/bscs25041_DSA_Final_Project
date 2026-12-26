
#include "Game_Engine.h"
#include<iostream>
using namespace std;
GameEngine::GameEngine(
    const Dungeon& d, cell start,
    uint64_t seed, int startingHealth)
    : dungeon(d),
      player(start.r, start.c, startingHealth) {
    turn = 0;
    won = false;
    rng.seed(seed);
    dungeon.setCell(start.r, start.c, '.');
    message = "Welcome to DreamDungeon";
}
bool GameEngine::movePlayer(char dir) {
    if (isFinished())
        return false;
    int r = player.getRow();
    int c = player.getCol();
    int nr = r;
    int nc = c;
    if (dir == 'u' || dir == 'U')
    nr--;
else if (dir == 'd' || dir == 'D')
    nr++;
else if (dir == 'l' || dir == 'L')
    nc--;
else if (dir == 'r' || dir == 'R')
    nc++;
else {
    message = "Invalid direction";
    return false;
    }

    if (!dungeon.isInside(nr, nc)) {
        message = "Invalid position";
        return false;
    }

    char val = dungeon.getCell(nr, nc);

    if (val == '#') {
        message = "Wall! Can't move";
        return false;
    }

    if (val == 'D') {
        if (!player.useKey()) {
            message = "Door is locked.......find a key";
            return false;
        }
        player.addScore(10);
        message = "Door unlocked!!!!!";
    }

    else if (val == 'K') {

        player.addKey();
        player.addScore(10);

        message = "Key collected!!!!";
    }

    else if (val == 'P') {
        player.addPotion();
        message = "Potion collected!!!!!";
    }

    else if (val == 'E') {
        player.takeDamage(15);
        if (!player.isAlive()) {
            turn++;
            message = "......Game over.....";
            return true;
        }

        player.addScore(20);

        message = "Enemy defeated! Lost 15 HP";

        if (rng() % 100 < 20) {

            player.addPotion();

            message += " Enemy dropped a potion!";
        }
    }

    else if (val == 'T') {

        player.takeDamage(10);

        message = "Trap triggered! Lost 10 HP";
    }

    else if (val == 'C') {

        player.addScore(30);

        message = "Chest opened!!!!!! Earned 30 points";
    }

    else if (val == 'X') {

        won = true;

        player.addScore(100);

        message = "Dungeon completed!!!!!!!!!!!";
    }

    else {

        message = "Player moved";
    }

    dungeon.setCell(nr, nc, '.');

    player.move(nr, nc);

    turn++;

    if (!player.isAlive())
        message = "Game over...";

    return true;
}

bool GameEngine::usePotion() {

    if (isFinished())
        return false;

    if (!player.usePotion()) {
        message = "Cannot use potion.";
        return false;
    }

    turn++;

    message = "Potion used! Health restored.";

    return true;
}

bool GameEngine::waitTurn() {

    if (isFinished())
        return false;

    turn++;

    message = "Player waited.";

    return true;
}

bool GameEngine::isFinished() const {
    return won || !player.isAlive();
}
bool GameEngine::hasWon() const {
    return won;
}
int GameEngine::getTurn() const {
    return turn;
}
const Player& GameEngine::getPlayer() const {
    return player;
}
void GameEngine::display() const {
    cout << endl;
    cout << "--------- DREAM DUNGEON ~~~~~~~~~" << endl;
    cout << "Health: " << player.getHealth();
    cout << " ....|.... Score: " << player.getScore();
    cout << " | Turn: " << turn << endl;
    cout << "Keys: " << player.getKeys();
    cout << " .........| Potions: " << player.getPotions();
    cout << endl << endl;
    for (int i = 0; i < dungeon.getRows(); i++) {
        for (int j = 0; j < dungeon.getCols(); j++) {
            if (i == player.getRow() &&
                j == player.getCol())

                cout << "@ ";
            else
                cout << dungeon.getCell(i, j) << " ";
        }
        cout << endl;
    }
    cout << endl;
    cout << message << endl;
}
