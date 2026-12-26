#pragma once
#include "Dungeon.h"
#include "Dungeon_Generator.h"
#include "path_finding.h"
#include<vector>
#include<random>
#include<cstdint>

class DungeonPopulation {
    std::mt19937_64 rng;

    cell start, exitCell, key, door;

    int randomInt(int a, int b);

    cell roomCenter(const Room& rm);

    bool placeDoorAndKey(Dungeon& d);

    bool placeItem(Dungeon& d,
                   const Room& rm, char val);

public:
    DungeonPopulation(std::uint64_t seed);

    void populate(Dungeon& d,
                  const std::vector<Room>& rooms,
                  float enemyDensity = 1.0f,
                  float trapDensity = 1.0f,
                  int potionDropPercent = 20);

    bool validate(const Dungeon& d) const;

    cell getStart() const;
    cell getExit() const;
    cell getKey() const;
    cell getDoor() const;
};