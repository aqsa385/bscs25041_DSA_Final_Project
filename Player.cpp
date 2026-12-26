
#include "Player.h"
using namespace std;

Player::Player(int row, int col, int hp) {
    r = row;
    c = col;

    health = hp;
    maxHealth = hp;

    keys = 0;
    potions = 0;
    score = 0;
}

int Player::getRow() const {
    return r;
}

int Player::getCol() const {
    return c;
}

int Player::getHealth() const {
    return health;
}

int Player::getKeys() const {
    return keys;
}

int Player::getPotions() const {
    return potions;
}

int Player::getScore() const {
    return score;
}

void Player::move(int row, int col) {
    r = row;
    c = col;
}

void Player::takeDamage(int damage) {
    if (damage <= 0)
        return;

    health -= damage;

    if (health < 0)
        health = 0;
}

void Player::addKey() {
    keys++;
}

bool Player::useKey() {
    if (keys == 0)
        return false;

    keys--;

    return true;
}

void Player::addPotion() {
    potions++;
}

bool Player::usePotion() {
    if (potions == 0 || health == maxHealth
        || !isAlive())
        return false;

    potions--;

    health += 25;

    if (health > maxHealth)
        health = maxHealth;

    return true;
}

void Player::addScore(int points) {
    score += points;
}

bool Player::isAlive() const {
    return health > 0;
}
