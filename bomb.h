#ifndef BOMB_H
#define BOMB_H

#include <time.h>

typedef struct bomb
{
    int x;
    int y;
    time_t time; // Temps en ms ou en s (à décider)
} bomb;

typedef struct node_bomb
{
    bomb *data;
    struct node_bomb *next;
} node_bomb;

typedef struct list_bomb
{
    struct node_bomb *head; // Pointeur vers la prochaine bombe dans la liste chaînée
} list_bomb;

void remove_first_bomb(list_bomb *list);
void add_bomb(list_bomb *liste, bomb *nouvelle_bombe);

#endif
