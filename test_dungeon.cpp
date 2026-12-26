#include<iostream>
#include "E:/UNI_WORK_ALL.LABS/DSA-FINAL-PROJECT/backend/game/Dungeon.h"
#include "E:/UNI_WORK_ALL.LABS/DSA-FINAL-PROJECT/backend/game/Dungeon_Generator.h"
#include "E:/UNI_WORK_ALL.LABS/DSA-FINAL-PROJECT/backend/game/Path_finding.h"
using namespace std;

int main() {
    Dungeon d(25, 41);

    DungeonGenerator gen(42);
    gen.generate(d, 12);

    vector<Room> rooms = gen.getRooms();

    Room first = rooms[0];
    Room last = rooms[rooms.size() - 1];

    cell s, e;

    s.r = first.r + first.h / 2;
    s.c = first.c + first.w / 2;

    e.r = last.r + last.h / 2;
    e.c = last.c + last.w / 2;

    cout << "Total rooms: " << rooms.size() << endl;

    if (Pathfinding::allReachable(d, s))
        cout << "All rooms are reachable." << endl;
    else
        cout << "Some rooms are unreachable." << endl;

    vector<cell> path = Pathfinding::findPath(d, s, e);

    if (path.empty()) {
        cout << "No path found." << endl;
        return 0;
    }

    cout << "Path found successfully." << endl;
    cout << "Shortest distance: " << path.size() - 1 << endl;

    for (int i = 0; i < path.size(); i++)
        d.setCell(path[i].r, path[i].c, '*');

    d.setCell(s.r, s.c, '@');
    d.setCell(e.r, e.c, 'X');

    cout << endl;

    d.display();

    return 0;
}