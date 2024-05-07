#include "joueur.h"
#include "board.h"
#include "bomb.h"


joueur init_joueur(int id, int x, int y)
{
    joueur p;
    pos a = {x, y};
    p.coord = a;
    p.id = id;
    p.statut = 1;
    p.bomb_time = time(NULL) - 3;
    return p;
}
