#include "Dungeon_Population.h"
#include<stdexcept>
using namespace std;
DungeonPopulation::DungeonPopulation(uint64_t seed) {
    rng.seed(seed);
    start = {-1, -1};
    exitCell = {-1, -1};
    key = {-1, -1};
    door = {-1, -1};
}
int DungeonPopulation::randomInt(int a, int b) {
    return a + rng() % (b - a + 1);
}
cell DungeonPopulation::roomCenter(const Room& rm) {
    return {
        rm.r + rm.h / 2,
        rm.c + rm.w / 2
    };
}
bool DungeonPopulation::placeItem(
    Dungeon& d, const Room& rm, char val) {
    vector<cell> available;
    for (int i = rm.r; i < rm.r + rm.h; i++) {
        for (int j = rm.c; j < rm.c + rm.w; j++) {
            if (d.getCell(i, j) == '.')
                available.push_back({i, j});
        }
    }
    if (available.empty())
        return false;
    int index = randomInt(0, available.size() - 1);
    cell pos = available[index];
    d.setCell(pos.r, pos.c, val);
    return true;
}
bool DungeonPopulation::placeDoorAndKey(Dungeon& d) {
    vector<cell> path =
        Pathfinding::findPath(d, start, exitCell);
    if (path.size() < 3)
        return false;
   for (int i = path.size() / 2;
     i < (int)path.size() - 1; i++) {

        cell pos = path[i];

        if (d.getCell(pos.r, pos.c) != '.')
            continue;

        d.setCell(pos.r, pos.c, 'D');

        if (Pathfinding::bfs(d, start, exitCell)) {

            d.setCell(pos.r, pos.c, '.');
            continue;
        }

        vector<vector<int>> dist =
            Pathfinding::distances(d, start);

        vector<cell> available;

        for (int r = 0; r < d.getRows(); r++) {
            for (int c = 0; c < d.getCols(); c++) {

                if (dist[r][c] > 0 &&
                    d.getCell(r, c) == '.') {

                    available.push_back({r, c});
                }
            }
        }

        if (available.empty()) {
            d.setCell(pos.r, pos.c, '.');
            continue;
        }

        door = pos;

        int index = randomInt(
            0, available.size() - 1);

        key = available[index];

        d.setCell(key.r, key.c, 'K');

        return true;
    }

    return false;
}

void DungeonPopulation::populate(
    Dungeon& d,
    const vector<Room>& rooms,
    float enemyDensity,
    float trapDensity,
    int potionDropPercent) {

    if (rooms.size() < 2)
        throw invalid_argument("Not enough rooms");

    if (!(enemyDensity >= 0 && enemyDensity <= 10) ||
        !(trapDensity >= 0 && trapDensity <= 10) ||
        potionDropPercent < 0 || potionDropPercent > 100)
        throw invalid_argument("Invalid population settings");

    start = roomCenter(rooms[0]);

    exitCell = roomCenter(rooms[rooms.size() - 1]);

    key = {-1, -1};
    door = {-1, -1};

    d.setCell(start.r, start.c, '@');

    d.setCell(exitCell.r, exitCell.c, 'X');

    if (!placeDoorAndKey(d))
        throw runtime_error("Could not place door and key");

    for (int i = 1; i < (int)rooms.size(); i++) {

        int enemies = (int)enemyDensity;
        int traps = (int)trapDensity;

        float enemyFraction = enemyDensity - enemies;
        float trapFraction = trapDensity - traps;

        if (randomInt(0, 999) < enemyFraction * 1000)
            enemies++;

        if (randomInt(0, 999) < trapFraction * 1000)
            traps++;

        for (int j = 0; j < enemies; j++)
            placeItem(d, rooms[i], 'E');

        for (int j = 0; j < traps; j++)
            placeItem(d, rooms[i], 'T');

        if (randomInt(1, 100) <= 40)
            placeItem(d, rooms[i], 'C');

        if (randomInt(1, 100) <= potionDropPercent)
            placeItem(d, rooms[i], 'P');
    }

    if (!validate(d))
        throw runtime_error("Invalid dungeon population");
}

bool DungeonPopulation::validate(
    const Dungeon& d) const {

    if (d.getCell(key.r, key.c) != 'K' ||
        d.getCell(door.r, door.c) != 'D')
        return false;

    // Key must be reachable with door locked.
    if (!Pathfinding::bfs(d, start, key))
        return false;

    // Exit must not be reachable with door locked.
    if (Pathfinding::bfs(d, start, exitCell))
        return false;

    // Simulate opening the door.
    Dungeon copy = d;

    copy.setCell(door.r, door.c, '.');

    // Exit and all other tiles must now be reachable.
    if (!Pathfinding::bfs(copy, start, exitCell))
        return false;

    return Pathfinding::allReachable(copy, start);
}

cell DungeonPopulation::getStart() const {
    return start;
}

cell DungeonPopulation::getExit() const {
    return exitCell;
}

cell DungeonPopulation::getKey() const {
    return key;
}

cell DungeonPopulation::getDoor() const {
    return door;
}