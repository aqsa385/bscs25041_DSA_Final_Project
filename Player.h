
#pragma once

class Player {
    int r, c;
    int health;
    int maxHealth;
    int keys;
    int potions;
    int score;

public:
    Player(int row, int col, int hp = 100);

    int getRow() const;
    int getCol() const;
    int getHealth() const;
    int getKeys() const;
    int getPotions() const;
    int getScore() const;

    void move(int row, int col);

    void takeDamage(int damage);

    void addKey();
    bool useKey();

    void addPotion();
    bool usePotion();

    void addScore(int points);

    bool isAlive() const;
};
