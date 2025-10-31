#include "Maze.h"
#include "Hero.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <ncurses.h>

static void die(const char* msg) 
{
    fprintf(stderr, "Error: %s\n", msg);
    exit(1);
}

static void strip_newline_cr(char* s) 
{
    size_t n = strlen(s);
    if (n>0 && s[n-1]=='\n') { s[--n] = '\0'; }
    if (n>0 && s[n-1]=='\r') { s[--n] = '\0'; }
}

static int iabs(int x){ return x<0 ? -x : x; }
static int linIndex(Position p, int cols) { return p.x * cols + p.y; }

Maze::Maze(const char* file)
: map(NULL), nrows(0), ncols(0), ladder(0,0),
  key(0,0), keyOnMap(true),
  trap1(), trap2(),
  cage1Active(false), cage2Active(false),
  cage1Pos(0,0), cage2Pos(0,0),
  h1(NULL), h2(NULL)
{
    trap1.triggered = false;
    trap2.triggered = false;

    static int seeded = 0;
    if (!seeded) { std::srand((unsigned)std::time(NULL)); seeded = 1; }
    FILE* f = std::fopen(file, "rb");
    if (!f) die("Cannot open map file");
    char buf[4096];
    int width = -1;
    int lines = 0;
    int Lcount = 0;

    while (std::fgets(buf, sizeof(buf), f))
	 {
        strip_newline_cr(buf);
        int len = (int)std::strlen(buf);
        if (len == 0) continue; 
        if (width == -1) width = len;
        if (len != width) die("Ragged map lines (non-rectangular)");
        for (int j=0;j<len;++j) 
		{
            char ch = buf[j];
            if (ch!='*' && ch!=' ' && ch!='L') die("Invalid char in map");
            if (ch=='L') { ladder = Position(lines, j); ++Lcount; }
        }
        ++lines;
    }
    std::fclose(f);

    if (lines == 0) die("Empty map");
    if (Lcount != 1) die("Map must contain exactly one 'L'");
    nrows = lines; ncols = width;
    f = std::fopen(file, "rb");
    if (!f) die("Cannot reopen map file");

    map = (char**)std::malloc(sizeof(char*) * nrows);
    if (!map) die("Out of memory (rows)");

    int i = 0;
    while (i<nrows && std::fgets(buf, sizeof(buf), f)) 
	{
        strip_newline_cr(buf);
        if ((int)std::strlen(buf) == 0) continue; 
        if ((int)std::strlen(buf) != ncols) die("Unexpected line width on reload");
        map[i] = (char*)std::malloc((size_t)ncols);
        if (!map[i]) die("Out of memory (row alloc)");
        for (int j=0;j<ncols;++j) map[i][j] = buf[j];
        ++i;
    }
    std::fclose(f);
    if (i != nrows) die("Short read while loading map");
}

Maze::~Maze() 
{
    if (map) 
	{
        for (int i=0;i<nrows;++i) std::free(map[i]);
        std::free(map);
    }
}

int Maze::rows() const { return nrows; }
int Maze::cols() const { return ncols; }
bool Maze::inBounds(Position p) const
{
    return p.x>=0 && p.y>=0 && p.x<nrows && p.y<ncols;
}

char Maze::tileAt(Position p) const 
{
    return map[p.x][p.y];
}

bool Maze::isWalkable(Position p) const 
{
    if (!inBounds(p)) return false;
    char ch = tileAt(p);
    return (ch==' ' || ch=='L');
}

Position Maze::getLadder() const { return ladder; }
bool Maze::keyIsOnMap() const { return keyOnMap; }
Position Maze::keyPos() const { return key; }

void Maze::placeHero(Hero* h)
{
    if(!h1) h1 = h;
    else    h2 = h;
}

Position Maze::getFreePosition() 
{
    for (;;) 
	{
        Position p( std::rand()%nrows, std::rand()%ncols );
        if (isWalkable(p) && p!=ladder) return p;
    }
}

Position Maze::getFreePositionFarFrom(Position a, int dist) 
{
    for (;;) 
	{
        Position p( std::rand()%nrows, std::rand()%ncols );
        if (!isWalkable(p) || p==ladder) continue;
        if ( iabs(p.x-a.x)>=dist || iabs(p.y-a.y)>=dist ) return p;
    }
}

void Maze::placeElements() 
{
    do { trap1.p = getFreePosition(); }
    while ( (h1 && trap1.p==h1->getPosition()) || (h2 && trap1.p==h2->getPosition()) );
    trap1.triggered=false;
    do { trap2.p = getFreePosition(); }
    while ( trap2.p==trap1.p ||
            (h1 && trap2.p==h1->getPosition()) ||
            (h2 && trap2.p==h2->getPosition()) );
    trap2.triggered=false;

    do { key = getFreePosition(); }
    while ( key==trap1.p || key==trap2.p ||
            (h1 && key==h1->getPosition()) ||
            (h2 && key==h2->getPosition()) );
    keyOnMap = true;

    cage1Active=false; cage2Active=false;
    cage1Pos=Position(0,0); cage2Pos=Position(0,0);
}

bool Maze::passableForHero(Position p, bool heroHasKey) const 
{
    if (!inBounds(p) || !isWalkable(p)) return false;
    if (!heroHasKey) 
	{
        if ((cage1Active && p==cage1Pos) || (cage2Active && p==cage2Pos)) return false;
    }
    return true;
}

bool Maze::heroesTogether(Hero* g, Hero* s) const { return g->getPosition()==s->getPosition(); }
bool Maze::bothTrapped(Hero* g, Hero* s) const { return g->isTrapped() && s->isTrapped(); }
bool Maze::gameOver(Hero* g, Hero* s, int turn, int TURN_LIMIT) const 
{
    if (turn>=TURN_LIMIT) return true;
    if (bothTrapped(g,s))  return true;
    return false;
}

void Maze::applyTurnEffects(Hero* g, Hero* s) 
{
    if (keyOnMap) 
	{
        if (g->getPosition()==key) { g->pickKey(); keyOnMap=false; }
        if (s->getPosition()==key) { s->pickKey(); keyOnMap=false; }
    }
    if (!trap1.triggered && g->getPosition()==trap1.p) { trap1.triggered=true; cage1Active=true; cage1Pos=trap1.p; g->setTrapped(true); }
    if (!trap2.triggered && g->getPosition()==trap2.p) { trap2.triggered=true; cage2Active=true; cage2Pos=trap2.p; g->setTrapped(true); }
    if (!trap1.triggered && s->getPosition()==trap1.p) { trap1.triggered=true; cage1Active=true; cage1Pos=trap1.p; s->setTrapped(true); }
    if (!trap2.triggered && s->getPosition()==trap2.p) { trap2.triggered=true; cage2Active=true; cage2Pos=trap2.p; s->setTrapped(true); }

    if (cage1Active) 
	{
        if (g->hasTheKey() && g->getPosition()==cage1Pos && s->isTrapped()) { s->setTrapped(false); cage1Active=false; }
        if (s->hasTheKey() && s->getPosition()==cage1Pos && g->isTrapped()) { g->setTrapped(false); cage1Active=false; }
    }
    if (cage2Active) 
	{
        if (g->hasTheKey() && g->getPosition()==cage2Pos && s->isTrapped()) { s->setTrapped(false); cage2Active=false; }
        if (s->hasTheKey() && s->getPosition()==cage2Pos && g->isTrapped()) { g->setTrapped(false); cage2Active=false; }
    }
}

void Maze::clearWalls() 
{
    for (int i=0;i<nrows;++i)
        for (int j=0;j<ncols;++j)
            if (map[i][j]=='*') map[i][j]=' ';
}

void Maze::clearWallsAnimated() 
{
    for (int i=0;i<nrows;++i) 
	{
        for (int j=0;j<ncols;++j) 
		{
            if (map[i][j]=='*') 
			{
                map[i][j]=' ';
                move(i+1, j);
                addch(' ');
                refresh();
                napms(10);
            }
        }
    }
}

Position Maze::nextStepBFS(Position start, Position goal, bool ignoreCages) const 
{
    if (start==goal) return start;
    const int N = nrows * ncols;
    bool*     vis = (bool*)    std::malloc(sizeof(bool)    * N);
    Position* par = (Position*)std::malloc(sizeof(Position)* N);
    int*      qx  = (int*)     std::malloc(sizeof(int)     * N);
    int*      qy  = (int*)     std::malloc(sizeof(int)     * N);
    if (!vis || !par || !qx || !qy)
	 {
        std::free(vis); std::free(par); std::free(qx); std::free(qy);
        die("Out of memory (BFS)");
    }
    for (int i=0;i<N;++i){ vis[i]=false; par[i]=Position(-1,-1); }

    int head=0, tail=0;
    vis[ linIndex(start, ncols) ] = true;
    qx[tail]=start.x; qy[tail]=start.y; ++tail;

    const int DX[4] = {-1, 1,  0, 0};
    const int DY[4] = { 0, 0, -1, 1};

    while (head < tail) {
        Position u(qx[head], qy[head]); ++head;
        for (int k=0;k<4;++k) 
		{
            Position v(u.x + DX[k], u.y + DY[k]);
            if (!inBounds(v) || !isWalkable(v)) continue;
            if (!ignoreCages) 
			{
                if ((cage1Active && v==cage1Pos) || (cage2Active && v==cage2Pos)) continue;
            }
            int vid = linIndex(v, ncols);
            if (vis[vid]) continue;
            vis[vid] = true; par[vid] = u;
            qx[tail] = v.x;  qy[tail] = v.y; ++tail;

            if (v == goal) 
			{
                Position cur = v;
                while (!(par[ linIndex(cur, ncols) ] == start)) 
				{
                    cur = par[ linIndex(cur, ncols) ];
                }
                std::free(vis); std::free(par); std::free(qx); std::free(qy);
                return cur;
            }
        }
    }
    std::free(vis); std::free(par); std::free(qx); std::free(qy);
    return start; 
}

void Maze::render() const
{
    for (int i=0;i<nrows;++i) 
	{
        move(i+1, 0);
        for (int j=0;j<ncols;++j) 
		{
            Position p(i,j);
            char ch = map[i][j];
            if (keyOnMap && p==key) ch='K';
            if (cage1Active && p==cage1Pos) ch='C';
            if (cage2Active && p==cage2Pos) ch='C';
            if (!cage1Active && p==trap1.p && !trap1.triggered) ch='T';
            if (!cage2Active && p==trap2.p && !trap2.triggered) ch='T';
            if (h1 && h1->getPosition()==p) ch = h1->getSymbol();
            if (h2 && h2->getPosition()==p) ch = h2->getSymbol();
            addch(ch);
        }
    }
}

