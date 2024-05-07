#include "bomb.h"
#include <stdlib.h>

list_bomb *init_list_bomb()
{
    list_bomb *lb = malloc(sizeof(list_bomb));
    lb->head = NULL;
    return lb;
}

void remove_first_bomb(list_bomb *list)
{
    if (list == NULL || list->head == NULL)
    {
        // Si la liste est vide, ou si la tête de liste est NULL, il n'y a rien à retirer
        return;
    }

    node_bomb *first_bomb = list->head;
    list->head = first_bomb->next; // Met à jour la tête de liste
    free(first_bomb->data);
    free(first_bomb); // Libère la mémoire de la première bombe
}

void add_bomb(list_bomb *liste, bomb *nouvelle_bombe)
{
    node_bomb *nouveau_node = (node_bomb *)malloc(sizeof(node_bomb));
    if (nouveau_node == NULL)
    {
        // Gestion de l'erreur d'allocation mémoire
        exit(1);
    }
    nouveau_node->data = nouvelle_bombe;
    nouveau_node->next = NULL;

    if (liste->head == NULL)
    {
        // Si la liste est vide, la nouvelle bombe devient la tête de la liste
        liste->head = nouveau_node;
    }
    else
    {
        // Sinon, parcourir la liste jusqu'à trouver le dernier élément
        node_bomb *temp = liste->head;
        while (temp->next != NULL)
        {
            temp = temp->next;
        }
        // Ajouter la nouvelle bombe à la fin de la liste
        temp->next = nouveau_node;
    }
}