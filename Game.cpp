using namespace std;
#include "Game.h"
#include <ncurses.h>

Game::Game(const char* mapFile)
: maze(mapFile), gregorakis(0), asimenia(0), turn(0)
{
    Position pG = maze.getFreePosition();
    Position pS = maze.getFreePositionFarFrom(pG, 7);

    gregorakis = new Hero('G', pG, maze.rows(), maze.cols());
    asimenia   = new Hero('S', pS, maze.rows(), maze.cols());

    maze.placeHero(gregorakis);
    maze.placeHero(asimenia);
    maze.placeElements();
}

Game::~Game() 
{
    delete gregorakis;
    delete asimenia;
}

void Game::run()
{
    initscr(); noecho(); cbreak(); curs_set(0); keypad(stdscr, TRUE);

    bool happy=false;
    while (true)
    {
        mvprintw(0,0, "Turn %d/%d  G%c%s  S%c%s",
                 turn, TURN_LIMIT,
                 gregorakis->getSymbol(), gregorakis->hasTheKey()?"{K}":"",
                 asimenia->getSymbol(),   asimenia->hasTheKey()?"{K}":"");
        maze.render();
        refresh();
        if (maze.heroesTogether(gregorakis, asimenia)) 
		{
            maze.clearWallsAnimated();
            Position L = maze.getLadder();
            while (gregorakis->getPosition()!=L || asimenia->getPosition()!=L) 
			{
                if (gregorakis->getPosition()!=L) 
				{
                    Position ng = maze.nextStepBFS(gregorakis->getPosition(), L, true);
                    gregorakis->setPosition(ng);
                }
                if (asimenia->getPosition()!=L) 
				{
                    Position ns = maze.nextStepBFS(asimenia->getPosition(), L, true);
                    asimenia->setPosition(ns);
                }
                mvprintw(0,0, "Happy path to L...");
                maze.render(); refresh();
                napms(40);
            }
            happy = true;
            break;
        }
        if (maze.gameOver(gregorakis, asimenia, turn, TURN_LIMIT)) break;
        gregorakis->step(maze);
        asimenia->step(maze);
        maze.applyTurnEffects(gregorakis, asimenia);
        ++turn;
        napms(60);
    }
    mvprintw(0,0, happy ? "Happy end!  Press any key..." : "Game over.  Press any key...");
    refresh(); timeout(-1); getch(); endwin();
}


