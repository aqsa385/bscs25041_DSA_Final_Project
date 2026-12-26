#include<iostream>
#include "../backend/game/Dungeon.h"
#include "../backend/game/Dungeon_Generator.h"
#include "../backend/game/path_finding.h"
#include "../backend/game/Dungeon_Population.h"

using namespace std;

int main() {

    Dungeon d(25, 41);

    DungeonGenerator gen(42);

    gen.generate(d, 12);

    cout << "Total rooms: "
         << gen.getRooms().size() << endl;

    cell s = {
        gen.getRooms()[0].r +
        gen.getRooms()[0].h / 2,

        gen.getRooms()[0].c +
        gen.getRooms()[0].w / 2
    };

    if (Pathfinding::allReachable(d, s))
        cout << "All rooms are reachable." << endl;

    DungeonPopulation pop(42);

    pop.populate(d, gen.getRooms());

    d.display();

    cout << endl;

    cell start = pop.getStart();
    cell key = pop.getKey();
    cell exitCell = pop.getExit();
    cell door = pop.getDoor();

    cout << "Player: "
         << start.r << ", " << start.c << endl;

    cout << "Key: "
         << key.r << ", " << key.c << endl;

    cout << "Door: "
         << door.r << ", " << door.c << endl;

    cout << "Exit: "
         << exitCell.r << ", " << exitCell.c << endl;

    if (Pathfinding::bfs(d, start, key))
        cout << "Key is reachable." << endl;

    if (!Pathfinding::bfs(d, start, exitCell))
        cout << "Exit is locked." << endl;

    if (pop.validate(d))
        cout << "Dungeon validation successful." << endl;

    return 0;
}