using namespace std;
#include "Game.h"
#include <cstdio>

int main(int argc, char* argv[]) 
{
    if (argc != 2) 
	{
        printf("Usage: %s mapfile\n", argv[0]);
        return 1;
    }
    Game game(argv[1]);
    game.run();
    return 0;
}

