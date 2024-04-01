#ifndef BOARD
#define BOARD

#include <ncurses.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

#include "bomb.h"
#include "utiles.h"

typedef enum CASE { EMPTY, BOMBE, DESTRUCTIBLE_WALL, UNDESTRUCTIBLE_WALL} CASE;

typedef struct board {
    char* grid;
    int w;
    int h;
} board;


void setup_board(board* board);
void free_board(board* board);
void set_grid(board* board, int x, int y, int v);
int get_grid(board* b, int x, int y);
void refresh_game(board* b, line* l);
void clear_board(board* b);




#endif