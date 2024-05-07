#ifndef UTILE
#define UTILE

#include <time.h>

#define TEXT_SIZE 100

typedef struct line
{
    char data[TEXT_SIZE];
    int cursor;
} line;

typedef struct pos
{
    int x;
    int y;
} pos;

typedef struct explosion
{
    int x;
    int y;
    time_t time_delay;
} explosion;

typedef struct node_expl
{
    explosion *data;
    struct node_expl *next;
} node_expl;

typedef struct explosion_list
{
    node_expl *head;
} explosion_list;

explosion_list *init_explosion_list();
void add_explosion(explosion_list *list, explosion *new_explosion);
void free_explosion_list(explosion_list *list);
void remove_first_explosion(explosion_list *list);

// renvoie l'index de la valeur dans tab  si elle existe , -1 sinon
int get_index(int *tab, int sizetab, int value);
#endif