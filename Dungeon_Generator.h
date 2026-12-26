#pragma once
#include "Dungeon.h"
#include<vector>
#include<random>
#include<cstdint>

struct Room {
    int r, c;
    int h, w;
};

class DungeonGenerator {
    std::mt19937_64 rng;
    std::vector<Room> rooms;
    std::vector<std::vector<int>> vis;

    int roomRow, roomCol;

    int randomInt(int a, int b);
    void createRoom(Dungeon& d, int r, int c);
    void connectRooms(Dungeon& d, Room a, Room b);
    void dfs(Dungeon& d, int r, int c);

public:
    DungeonGenerator(std::uint64_t seed);
    void generate(Dungeon& d, int totalRooms = 12);
    const std::vector<Room>& getRooms() const;
};