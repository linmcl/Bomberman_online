#ifndef BOMB
#define BOMB

#include "utiles.h"

typedef struct bomb {
    pos p;
    int range; //range de la bombe
    int timer; //temps en ms ou en s (à décider)
} bomb;

#endif