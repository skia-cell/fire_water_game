#pragma once
#include "Position.h"

class Maze; 

class Hero {
private:
    char symbol;
    Position pos;
    bool hasKey;
    bool trapped;
    bool* visited;
    int rows_, cols_;
    int idx(Position p) const;

public:
    Hero(char sym, Position start, int rows, int cols);
    ~Hero();
    Hero(const Hero&) = delete;
    Hero& operator=(const Hero&) = delete;

    char getSymbol() const;
    Position getPosition() const;
    void setPosition(Position p);
    bool isTrapped() const;
    void setTrapped(bool v);
    bool hasTheKey() const;
    void pickKey();
    void step(Maze& maze); 
};

