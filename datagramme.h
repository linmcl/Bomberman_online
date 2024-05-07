#ifndef DATAGRAMME_H
#define DATAGRAMME_H

#include <unistd.h>
#include <stdint.h>

#define mask_id 0b0110000000000000
#define mask_eq 0b1000000000000000
#define mask_codreq 0b0001111111111111
#define mask_action 0b1110000000000000
#define mask_num 0b0001111111111111
#define mask_len 0b0000000011111111
#define mask_hauteur 0b0000000011111111
#define mask_largeur 0b1111111100000000
#define mask_nb 0b0000000011111111

// pour les datagrammes d'initialisation et de fin
struct dataP1
{
    int id;
    int eq;
};
typedef struct dataP1 dataP1;

dataP1 *init_dataP1(uint16_t *dtg);
void free_dataP1(dataP1 *data);

void encodedatP1(uint16_t *buf, int codreq, int id, int eq);

// pour les datagrammes d'envoi d'action du joueurs
struct dataP2
{
    int id;
    int eq;
    int num;
    int action;
};
typedef struct dataP2 dataP2;

dataP2 *init_dataP2(uint16_t *dtg);
void free_dataP2(dataP2 *data);
void encodedatP2(uint16_t *buf, int codreq, int id, int eq, int num, int action);

// pour les datagramme avec une data (tchat)
struct dataP3
{
    int id;
    int eq;
    int len;
};
typedef struct dataP3 dataP3;

dataP3 *init_dataP3(uint16_t *dtg);
void free_dataP3(dataP3 *data);
void encodedatP3(uint16_t *buf, int codreq, int id, int eq, int len);

// pour les datagrammes d'initialisation des ports
struct dataP4
{
    int id;
    int eq;
    int portUDP;
    int port_mdiff;
    uint8_t *addr_mdiff;
};
typedef struct dataP4 dataP4;

dataP4 *init_dataP4(uint16_t *dtg);
void free_dataP4(dataP4 *data);
void encodedatP4(uint16_t *buf, int codreq, int id, int eq, int portUDP, int port_mdiff, uint8_t *addrmdiff);

// pour les datagrammes d'envoi de la map entiere
struct dataP5
{
    int id;
    int eq;
    int num;
    int hauteur;
    int largeur;
    uint8_t *tab;
};
typedef struct dataP5 dataP5;

dataP5 *init_dataP5(uint16_t *dtg);
void free_dataP5(dataP5 *data);
void encodedatP5(uint16_t *buf, int codreq, int id, int eq, int num, int hauteur, int largeur, uint8_t *tab);

// pour les datagrammes d'envoi des maps partielles
struct dataP6
{
    int eq;
    int id;
    int num;
    int nb;
    uint8_t *tab;
};
typedef struct dataP6 dataP6;

dataP6 *init_dataP6(uint16_t *dtg);
void free_dataP6(dataP6 *data);
void encodedatP6(uint16_t *buf, int codreq, int id, int eq, int num, int nb, uint8_t *tab);

#endif