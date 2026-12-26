
#pragma once
#include "Dungeon.h"
#include "Player.h"
#include "path_finding.h"
#include<string>
#include<random>
#include<cstdint>

class GameEngine {
    Dungeon dungeon;
    Player player;

    int turn;
    bool won;

    std::string message;
    std::mt19937_64 rng;

public:
    GameEngine(const Dungeon& d, cell start,
               std::uint64_t seed = 42,
               int startingHealth = 100);

    bool movePlayer(char dir);

    bool usePotion();

    bool waitTurn();

    bool isFinished() const;

    bool hasWon() const;

    int getTurn() const;

    const Player& getPlayer() const;

    void display() const;
};
