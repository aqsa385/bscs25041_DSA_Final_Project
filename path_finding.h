#pragma once
#include "Dungeon.h"
#include<vector>

struct cell {
    int r, c;
};

class Pathfinding {
public:
    static bool bfs(const Dungeon& d, cell s, cell e);

    static std::vector<cell> findPath(
        const Dungeon& d, cell s, cell e);

    static std::vector<std::vector<int>> distances(
        const Dungeon& d, cell s);

    static bool allReachable(const Dungeon& d, cell s);
};