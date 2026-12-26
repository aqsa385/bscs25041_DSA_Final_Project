#include "Dungeon_Generator.h"
#include<stdexcept>
using namespace std;

DungeonGenerator::DungeonGenerator(uint64_t seed) {
    rng.seed(seed);
}

int DungeonGenerator::randomInt(int a, int b) {
    return a + rng() % (b - a + 1);
}

void DungeonGenerator::createRoom(Dungeon& d, int r, int c) {
    Room rm;

    rm.r = r * 8 + 1;
    rm.c = c * 10 + 1;
    rm.h = randomInt(3, 5);
    rm.w = randomInt(4, 7);

    for (int i = rm.r; i < rm.r + rm.h; i++)
        for (int j = rm.c; j < rm.c + rm.w; j++)
            d.setCell(i, j, '.');

    rooms.push_back(rm);
}

void DungeonGenerator::connectRooms(Dungeon& d, Room a, Room b) {
    int r = a.r + a.h / 2;
    int c = a.c + a.w / 2;

    int er = b.r + b.h / 2;
    int ec = b.c + b.w / 2;

    while (r != er) {
        d.setCell(r, c, '.');

        if (r < er)
            r++;
        else
            r--;
    }

    while (c != ec) {
        d.setCell(r, c, '.');

        if (c < ec)
            c++;
        else
            c--;
    }

    d.setCell(r, c, '.');
}

void DungeonGenerator::dfs(Dungeon& d, int r, int c) {
    vis[r][c] = 1;

    int xi[] = {-1, 0, 1, 0};
    int yi[] = {0, 1, 0, -1};

    int dir[] = {0, 1, 2, 3};

    for (int i = 3; i > 0; i--) {
        int j = randomInt(0, i);

        int temp = dir[i];
        dir[i] = dir[j];
        dir[j] = temp;
    }

    for (int i = 0; i < 4; i++) {
        int k = dir[i];

        int nr = r + xi[k];
        int nc = c + yi[k];

        if (nr < 0 || nr >= roomRow ||
            nc < 0 || nc >= roomCol)
            continue;

        int a = r * roomCol + c;
        int b = nr * roomCol + nc;

        if (b >= rooms.size())
            continue;

        if (vis[nr][nc])
            continue;

        connectRooms(d, rooms[a], rooms[b]);

        dfs(d, nr, nc);
    }
}

void DungeonGenerator::generate(Dungeon& d, int totalRooms) {
    if (totalRooms <= 0)
        throw invalid_argument("Invalid room count");

    roomCol = (d.getCols() - 1) / 10;
    roomRow = (d.getRows() - 1) / 8;

    if (roomRow * roomCol < totalRooms)
        throw invalid_argument("Dungeon is too small");

    rooms.clear();

    vis.assign(roomRow, vector<int>(roomCol, 0));

    for (int i = 0; i < d.getRows(); i++)
        for (int j = 0; j < d.getCols(); j++)
            d.setCell(i, j, '#');

    for (int i = 0; i < totalRooms; i++) {
        int r = i / roomCol;
        int c = i % roomCol;

        createRoom(d, r, c);
    }

    dfs(d, 0, 0);
}

const vector<Room>& DungeonGenerator::getRooms() const {
    return rooms;
}