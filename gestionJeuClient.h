#ifndef GESTIONCLIENTJEU_H
#define GESTIONJEUCLIENT_H
#include <unistd.h>
#include <stdint.h>
#include <arpa/inet.h>
#include "utiles.h"
#include "board.h"
#include <pthread.h>
struct paramTchatClient
{
    int socket_server;
    int id;
    int eq;
    int portUDP;
    int port_mdiff;
    char *addr_mdiff;
    int modeequipes; // 0 pour solo , 1 equipes
    int quit;
    pthread_mutex_t mutex_quit;
    int end_game;
    pthread_mutex_t mutex_end_game;
    char end_text[100];
    // pour l'affichage tchat
    int max_x;
    int max_y;
    pthread_mutex_t mutex_ncurse;
};
typedef struct paramTchatClient paramtc;
// initialise une struct paramTchatClient
paramtc *init_paramtc();

// libere la mémoire alloulé par un paramTchatClient
void free_paramtc(paramtc *param);

// gere l'envoi des action du joueurs au serveur (action jeu par UDP / tchat par TCP )
void *send_action(void *arg);
// gere la réception des messages tchat recu par TCP du server
void *recv_tcp_server(void *args);

// envoi a la socket le message buf par tcp;
int send_tchat_tcp(char *msg, paramtc *param);
// recupere la socket d'envoi UDP IPV6
int get_socketsnd_UDPIPV6(char *addrbin, int port, struct sockaddr_in6 *gradrsend);

// gere la reception des messages tchat recu par UDP sur le serveur mdiff
void *recv_mdiff_serv(void *args);

// affiche côté client la map
void refresh_game(board *b, line *l);

// acces au board côté serveur
int get_grid(board *b, int x, int y);

void set_grid(board *board, int x, int y, int v);

void uint8ArrayToIntArray(const uint8_t *uint8Array, size_t uint8ArraySize, int *intArray);

// réaffiche le nouveau contenu du buff
void refresh_tchat(line *l, int max_x, int chat_start_y);

// affiche l'historique du chat
void affiche_tchat_historique(line l[], int max_x, int chat_start_y, int idx);

// modulo pour les indices du chat
int modulo(int a, int b);

#endif