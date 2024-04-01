#ifndef JOUEUR
#define JOUEUR

#include <stdbool.h>

#include "board.h"

typedef enum ACTION { NONE, UP, DOWN, LEFT, RIGHT, QUIT } ACTION;

bool perform_action(board* b, pos* p, ACTION a);
ACTION control(line* l);

#endif