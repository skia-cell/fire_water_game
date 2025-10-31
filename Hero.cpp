using namespace std;
#include "Hero.h"
#include "Maze.h"
#include <cstdlib>

Hero::Hero(char sym, Position start, int rows, int cols)
: symbol(sym), pos(start), hasKey(false), trapped(false),
  visited(0), rows_(rows), cols_(cols)
{
    visited = new bool[rows_ * cols_];
    for (int i=0;i<rows_*cols_;++i) visited[i]=false;
    visited[idx(pos)] = true;
}

Hero::~Hero() { delete[] visited; }

char Hero::getSymbol() const { return symbol; }
Position Hero::getPosition() const { return pos; }
void Hero::setPosition(Position p) { pos = p; visited[idx(p)] = true; }

bool Hero::isTrapped() const { return trapped; }
void Hero::setTrapped(bool v) { trapped = v; }

bool Hero::hasTheKey() const { return hasKey; }
void Hero::pickKey() { hasKey = true; }

int Hero::idx(Position p) const {
    return p.x * cols_ + p.y;
}
void Hero::step(Maze& maze) {
    if (trapped) return;

    static const int dx[4] = {-1, 1, 0, 0};
    static const int dy[4] = { 0, 0,-1, 1};

    Position opts[4]; int oc=0;
    for (int k=0;k<4;++k) {
        Position q{pos.x+dx[k], pos.y+dy[k]};
        if (maze.passableForHero(q, hasKey)) opts[oc++] = q;
    }
    if (oc==0) return;

    Position fresh[4]; int fc=0;
    for (int i=0;i<oc;++i) {
        Position q = opts[i];
        if (q.x>=0 && q.x<rows_ && q.y>=0 && q.y<cols_) {
            if (!visited[idx(q)]) fresh[fc++] = q;
        }
    }

    Position* pool = (fc>0 ? fresh : opts);
    int count = (fc>0 ? fc : oc);

    int choice = (count==1) ? 0 : (std::rand() % count);
    setPosition(pool[choice]);
}

