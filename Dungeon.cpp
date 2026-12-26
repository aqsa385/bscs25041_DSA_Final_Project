#include "Dungeon.h"
#include<iostream>
#include<stdexcept>
using namespace std;

Dungeon::Dungeon(int r, int c) {
    if (r <= 0 || c <= 0)
        throw invalid_argument("Invalid dungeon size");

    row = r;
    col = c;
    grid.resize(row, vector<char>(col, '#'));
}

bool Dungeon::isInside(int r, int c) const {
    if (r < 0 || r >= row || c < 0 || c >= col)
        return false;
    return true;
}

bool Dungeon::isWalkable(int r, int c) const {
    if (!isInside(r, c))
        return false;
    char val = grid[r][c];
    if (val == '#' || val == 'D')
        return false;
    return true;
}

void Dungeon::setCell(int r, int c, char val) {
    if (isInside(r, c))
        grid[r][c] = val;
}

char Dungeon::getCell(int r, int c) const {
    if (!isInside(r, c))
        return '#';
    return grid[r][c];
}

int Dungeon::getRows() const {
    return row;
}

int Dungeon::getCols() const {
    return col;
}

void Dungeon::display() const {
    for (int i = 0; i < row; i++) {
        for (int j = 0; j < col; j++)
            cout << grid[i][j] << " ";
        cout << endl;
    }
}