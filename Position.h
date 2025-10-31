#pragma once

struct Position {
    int x, y;
    Position():x(0),y(0) {}
    Position(int xx,int yy):x(xx),y(yy) {}
    bool operator == (const Position& o) const { return x == o.x && y == o.y; }
    bool operator!=(const Position& o) const { return !(*this == o); }
};

