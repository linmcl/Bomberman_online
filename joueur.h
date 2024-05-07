#ifndef JOUEUR
#define JOUEUR

#include <stdbool.h>

#include "utiles.h"
#include "board.h"

typedef enum ACTION { NONE, UP, DOWN, LEFT, RIGHT, QUIT, POS_BOMBE } ACTION;

typedef struct joueur {
    int id;
    pos coord;
    time_t bomb_time;
    int statut; //1 vivant ,0 mort 
} joueur;

joueur init_joueur(int id, int x , int y);
#endif