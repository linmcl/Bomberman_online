#ifndef BOARD
#define BOARD

#include <unistd.h>
#include <stdlib.h>
#include <string.h>

#define BORDER_WIDTH 2

typedef enum CASE
{
    EMPTY,
    UNDESTRUCTIBLE_WALL,
    DESTRUCTIBLE_WALL,
    BOMBE,
    EXPLODE,
    PLAYER0,
    PLAYER1,
    PLAYER2,
    PLAYER3
} CASE;

typedef struct board
{
    int *grid;
    int w;
    int h;
} board;

void free_board(board *board);

void clear_board(board *b);

#endif