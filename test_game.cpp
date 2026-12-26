#include<iostream>
#include "Dungeon.h"
#include "Dungeon_Generator.h"
#include "Dungeon_Population.h"
#include "Game_Engine.h"
using namespace std;
int main() {
    Dungeon d(25, 41);
    DungeonGenerator gen(42);
    gen.generate(d, 12);
    DungeonPopulation pop(42);
    pop.populate(d, gen.getRooms());
    GameEngine game(d, pop.getStart(), 42);
    char choice;
    while (!game.isFinished()) {
        game.display();
        cout << endl;
        cout << "Controls:" << endl;
        cout << "W - Up" << endl;
        cout << "S - Down" << endl;
        cout << "A - Left" << endl;
        cout << "D - Right" << endl;
        cout << "P - Use potion" << endl;
        cout << "F - Wait" << endl;
        cout << "Q - Quit" << endl;
        cout << endl;
        cout << "Enter action: ";
        if (!(cin >> choice))
            break;
        if (choice == 'q' || choice == 'Q')
            break;
        if (choice == 'p' || choice == 'P')
            game.usePotion();
        else if (choice == 'f' || choice == 'F')
            game.waitTurn();
        else
            game.movePlayer(choice);
    }
    game.display();
    cout << endl;
    if (game.hasWon())
        cout << "wow...YOU WON!" << endl;
    else if (game.isFinished())
        cout << "ooppss...GAME OVER!" << endl;
    else
        cout << "Game exited" << endl;
    cout << "Final score: " << game.getPlayer().getScore() << endl;
    return 0;
}