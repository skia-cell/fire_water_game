#pragma once

#include "Maze.h"
#include "Hero.h"

class Game {
private:
    Maze maze;
    Hero* gregorakis;
    Hero* asimenia;
    int turn;
    static const int TURN_LIMIT = 1000;

public:
    explicit Game(const char* mapFile);
    ~Game();
    void run();
};

