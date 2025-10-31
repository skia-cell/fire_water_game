#pragma once
#include "Position.h"

class Hero;
struct Trap { Position p; bool triggered; };

class Maze {
private:

    char** map;      
    int nrows, ncols;
    Position ladder;
    Position key; bool keyOnMap;
    Trap trap1, trap2;
    bool cage1Active, cage2Active;
    Position cage1Pos, cage2Pos;
    Hero* h1;
    Hero* h2;

public:
    explicit Maze(const char* file);
    ~Maze();
    int rows() const;
    int cols() const;
    bool inBounds(Position p) const;
    char tileAt(Position p) const;
    bool isWalkable(Position p) const;
    Position getLadder() const;

    void placeElements();
    void placeHero(Hero* h);
    
    Position getFreePosition();
    Position getFreePositionFarFrom(Position p, int dist);

    void applyTurnEffects(Hero* g, Hero* s);
    bool passableForHero(Position p, bool heroHasKey) const;
    bool heroesTogether(Hero* g, Hero* s) const;
    bool bothTrapped(Hero* g, Hero* s) const;
    bool gameOver(Hero* g, Hero* s, int turn, int TURN_LIMIT) const;

    void clearWalls();
    void clearWallsAnimated(); 
    Position nextStepBFS(Position start, Position goal, bool ignoreCages=false) const;

    void render() const;

    bool keyIsOnMap() const;
    Position keyPos() const;
};

