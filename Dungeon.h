#pragma once
#include<vector>
using namespace std;

class Dungeon {
    int row, col;
    vector<vector<char>> grid;

public:
    Dungeon(int r, int c);
    bool isInside(int r, int c) const;
    bool isWalkable(int r, int c) const;
    void setCell(int r, int c, char val);
    char getCell(int r, int c) const;
    int getRows() const;
    int getCols() const;
    void display() const;
};