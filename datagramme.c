#include "datagramme.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <arpa/inet.h>

dataP1 *init_dataP1(uint16_t *dtg)
{
    for (int i = 0; i < 1; i++)
    {
        dtg[i] = ntohs(dtg[i]);
    }
    dataP1 *p = malloc(sizeof(dataP1));
    p->eq = (dtg[0] & mask_eq) >> 15;
    p->id = (dtg[0] & mask_id) >> 13;
    return p;
}
void free_dataP1(dataP1 *data)
{
    free(data);
}
void encodedatP1(uint16_t *buf, int codreq, int id, int eq)
{
    buf[0] = codreq | id << 13 | eq << 15;
    for (int i = 0; i < 1; i++)
    {
        buf[i] = htons(buf[i]);
    }
}

dataP2 *init_dataP2(uint16_t *dtg)
{
    for (int i = 0; i < 2; i++)
    {
        dtg[i] = ntohs(dtg[i]);
    }
    dataP2 *p = malloc(sizeof(dataP2));
    p->eq = (dtg[0] & mask_eq) >> 15;
    p->id = (dtg[0] & mask_id) >> 13;
    p->num = (dtg[1] & mask_num);
    p->action = (dtg[1] & mask_action) >> 13;
    return p;
}
void free_dataP2(dataP2 *data)
{
    free(data);
}
void encodedatP2(uint16_t *buf, int codreq, int id, int eq, int num, int action)
{
    buf[0] = codreq | id << 13 | eq << 15;
    buf[1] = num | action << 13;
    for (int i = 0; i < 2; i++)
    {
        buf[i] = htons(buf[i]);
    }
}

dataP3 *init_dataP3(uint16_t *dtg)
{
    for (int i = 0; i < 2; i++)
    {
        dtg[i] = ntohs(dtg[i]);
    }
    dataP3 *p = malloc(sizeof(dataP3));
    p->eq = (dtg[0] & mask_eq) >> 15;
    p->id = (dtg[0] & mask_id) >> 13;
    p->len = (dtg[1] & mask_len);
    return p;
}
void free_dataP3(dataP3 *data)
{
    free(data);
}
void encodedatP3(uint16_t *buf, int codreq, int id, int eq, int len)
{
    buf[0] = codreq | id << 13 | eq << 15;
    buf[1] = len;
    for (int i = 0; i < 2; i++)
    {
        buf[i] = htons(buf[i]);
    }
}

dataP4 *init_dataP4(uint16_t *dtg)
{

    for (int i = 0; i < 11; i++)
    {
        dtg[i] = ntohs(dtg[i]);
    }
    dataP4 *p = malloc(sizeof(dataP4));
    p->eq = (dtg[0] & mask_eq) >> 15;
    p->id = (dtg[0] & mask_id) >> 13;
    p->portUDP = dtg[1];
    p->port_mdiff = dtg[2];
    p->addr_mdiff = malloc(16);
    memcpy(p->addr_mdiff, dtg + 3, 16);
    return p;
}
void free_dataP4(dataP4 *data)
{
    free(data->addr_mdiff);
    free(data);
}
void encodedatP4(uint16_t *buf, int codreq, int id, int eq, int portUDP, int port_mdiff, uint8_t *addrmdiff)
{
    buf[0] = codreq | id << 13 | eq << 15;
    buf[1] = portUDP;
    buf[2] = port_mdiff;
    memcpy(buf + 3, addrmdiff, 16);
    for (int i = 0; i < 11; i++)
    {
        buf[i] = htons(buf[i]);
    }
}

dataP5 *init_dataP5(uint16_t *dtg)
{

    for (int i = 0; i < 3; i++)
    {
        dtg[i] = ntohs(dtg[i]);
    }
    dataP5 *p = malloc(sizeof(dataP5));
    p->eq = (dtg[0] & mask_eq) >> 15;
    p->id = (dtg[0] & mask_id) >> 13;
    p->num = dtg[1];
    p->hauteur = (dtg[2] & mask_hauteur);
    p->largeur = (dtg[2] & mask_largeur) >> 8;

    // Calcul de la taille du tableau de la carte
    int taille_tab = p->hauteur * p->largeur;

    // Allouer de la mémoire pour le tableau d'octets
    p->tab = malloc(taille_tab * sizeof(uint8_t));
    memset(p->tab, 0, taille_tab);
    if (p->tab == NULL)
    {
        free(p);
        return NULL;
    }
    memcpy(p->tab, dtg + 3, taille_tab);

    return p;
}
void free_dataP5(dataP5 *data)
{
    free(data->tab);
    free(data);
}
void encodedatP5(uint16_t *buf, int codreq, int id, int eq, int num, int hauteur, int largeur, uint8_t *tab)
{
    buf[0] = codreq | id << 13 | eq << 15;
    buf[1] = num;
    buf[2] = hauteur | largeur << 8;
    memmove(buf + 3, tab, hauteur * largeur * sizeof(uint8_t));
    for (int i = 0; i < 3; i++)
    {
        buf[i] = htons(buf[i]);
    }
}

dataP6 *init_dataP6(uint16_t *dtg)
{
    for (int i = 0; i < 2; i++)
    {
        dtg[i] = ntohs(dtg[i]);
    }
    dataP6 *p = malloc(sizeof(dataP6));
    p->eq = (dtg[0] & mask_eq) >> 15;
    p->id = (dtg[0] & mask_id) >> 13;
    p->num = dtg[1];
    p->nb = (dtg[2] & mask_nb);
    p->tab = malloc(3 * p->nb);

    memset(p->tab, 0, 3 * p->nb);
    memmove(p->tab, (uint8_t *)dtg + 5, p->nb * 3);
    return p;
}
void free_dataP6(dataP6 *data)
{
    free(data->tab);
    free(data);
}

void encodedatP6(uint16_t *buf, int codreq, int id, int eq, int num, int nb, uint8_t *tab)
{
    buf[0] = codreq | id << 13 | eq << 15;
    buf[1] = num;
    buf[2] = nb;
    memmove((uint8_t *)buf + 5, tab, 3 * nb);
    for (int i = 0; i < 2; i++)
    {
        buf[i] = htons(buf[i]);
    }
}
