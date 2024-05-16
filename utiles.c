
#include <stdio.h>
#include <stdlib.h>
#include "utiles.h"

explosion_list *init_explosion_list()
{
    explosion_list *el = malloc(sizeof(explosion_list));
    el->head = NULL;
    return el;
}

// Fonction pour ajouter une bombe à la fin de la liste
void add_explosion(explosion_list *list, explosion *new_explosion)
{
    node_expl *new_node = malloc(sizeof(node_expl));
    if (new_node == NULL)
    {
        fprintf(stderr, "Erreur : échec de l'allocation de mémoire.\n");
        exit(EXIT_FAILURE);
    }
    new_node->data = new_explosion;
    new_node->next = NULL;
    if (list->head == NULL)
    {
        // Si la liste est vide, le nouveau nœud devient la tête de liste
        list->head = new_node;
    }
    else
    {
        // Sinon, on parcourt la liste pour atteindre le dernier nœud
        node_expl *current = list->head;
        while (current->next != NULL)
        {
            current = current->next;
        }
        // On relie le dernier nœud au nouveau nœud
        current->next = new_node;
    }
}

// Fonction pour libérer la mémoire occupée par la liste
void free_explosion_list(explosion_list *list)
{
    node_expl *current = list->head;
    while (current != NULL)
    {
        node_expl *next = current->next;
        free(current->data);
        free(current);
        current = next;
    }
    list->head = NULL; // On met la tête de liste à NULL pour marquer que la liste est vide
    free(list);
}

void remove_first_explosion(explosion_list *list)
{
    if (list == NULL || list->head == NULL)
    {
        // Si la liste est vide, ou si la tête de liste est NULL, il n'y a rien à retirer
        return;
    }
    node_expl *first_node = list->head;
    list->head = first_node->next; // Met à jour la tête de liste
    free(first_node->data);
    free(first_node); // Libère la mémoire du premier nœud
}

int get_index(int *tab, int size_tab, int value)
{
    for (int i = 0; i < size_tab; i++)
    {
        if (tab[i] == value)
        {
            return i;
        }
    }
    return -1;
}