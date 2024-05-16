#ifndef GESTIONJEUSERVER_H
#define GESTIONJEUSERVER_H

#include <pthread.h>
#include "joueur.h"
#include "bomb.h"
#include "utiles.h"

#define SECOND_IN_MIL 1e6
#define MAX_PLAYER 4
#define ADDR_MDIFF "ff12::6:6:6"

typedef enum GRILLE
{
    MURS,
    BOMBES,
    EXPLOSION
} GRILLE;

// contient les informations réseaux nécessaire pour une partie
struct networkParam
{
    int *socket;
    int nbjoueurs;
    int port_mdiff;
    int portUDP;
    int modeequipes;
    int game_id;
    int freq;
    int bomb_time;
    int end_game;
    pthread_mutex_t mutex_end_game;
    pthread_mutex_t mutex_socket;
    pthread_mutex_t mutex_read_tcp;
    int *read_tcp_on;
    int grid_w;
    int grid_h;
};
typedef struct networkParam networkParam;

// contient les informations nécessaire pour la communication tchat client-server
struct paramTchat
{
    networkParam *networkparam;
    int writer;
};
typedef struct paramTchat paramTchat;

// contient le board côté serveur
typedef struct board_serv
{
    int *bombes;
    int *murs;
    int *explosion;
    joueur *joueurs;
    int w;
    int h;
    explosion_list *le;
    list_bomb *lb;
} board_serv;

// contient les information nécessaire pour la gestion du jeu bomberman
struct paramGame
{
    networkParam *networkparam;
    board_serv *bs;
    int *last_mv;
    int *last_num_mv;
    int *last_bomb;
    pthread_mutex_t mutex;
};
typedef struct paramGame paramGame;

// initialise une struct networkParam
networkParam *init_networkParam(int p_mdiff_snd, int p_mdiff_wr, int modeequipe, int game_id, int freq, int bomb_time,int grid_w,int grid_h);

// initialise une struct paramTchat
paramTchat *init_paramTchat(networkParam *p, int w);
// libere la mémoire d'une struct paramTchat
void free_paramTchat(paramTchat *param);
// libere la mémoire d'une struct networkParam
void free_networkParam(networkParam *param);
// affichage contenu networkParam
void affichage_networkParam(networkParam *p);
// initialise une struct paramGame
paramGame *init_paramGame(networkParam *ntp);
// libère la mémoire d'une struct paramGame
void free_paramGame(paramGame *param);
// initialise une partie avec un networkParam en argument (thread)
void *init_game(void *arg);
// démarre la partie
void start_game(networkParam *param);
// initialise un board_serv
board_serv *init_board_serv(int w ,int h );
// libere le board_serv
void free_board_serv(board_serv *b);
// construit le board côté serveur de la même manière que le board côté client
void build_board_serv(board_serv *b);
// get position
int get_grid_board_serv(board_serv *b, int x, int y, GRILLE grille);
// set position
void set_grid_board_serv(board_serv *board, int x, int y, int v, GRILLE grille);
// transformation de la mpa en int* pour envoie
int *board_serv_trad(board_serv *b);
// remplie le buffer pour l'envoyer au client
void fill_buffer_with_map(uint16_t *buf, board_serv *b);
// gère la réception et le renvoi des message entre joueurs (thread)
void *manage_tchat_client(void *param);
// recois les actions des joueurs
void *recv_UDP_action(void *param);
// envoie la map aux joueurs;
void *send_Mdiff_map(void *param);
// convertie un int* en un uint8_t
uint8_t *convert_int_to_uint8t(int *ba, int w,int h ,int size);
void get_available_explosion(board_serv *b, int x, int y, int *bufpos);
// met a jour les positions des joueurs
void maj_joueurs(board_serv *b, int bombe_time, int *p_action, int *p_bombe, uint8_t *p_map, int *p_indx);
// met a jour les bombes
void maj_bombe(board_serv *b, int bombe_time, uint8_t *p_map, int *p_indx);
// met a jour les explosions
void maj_explosion(board_serv *b, uint8_t *p_map, int *p_indx);
// ajoute une bombe a la board_serv
void add_bombe_bs(board_serv *b, int x, int y);
// met a jour l'etat (vivant/mort) des joueurs
void maj_statut_player(paramGame *pg, uint8_t *p_map, int *p_indx);
// maj de l'action bombe du joueur jid
void apply_action_bomb(board_serv *b, int bombe_time, int jid, int bomb, uint8_t *p_map, int *p_indx);
// maj de l'action move du joueur jid
void apply_action_move(board_serv *b, int jid, int action, uint8_t *p_map, int *p_indx);
// renvoi l'equipe gagante (0,1,4 si égalité) si le jeu est terminé ou >0 si mode solo , -1 si le jeu n'est pas terminé
int if_end_game(paramGame *pg);
// met a jour p_map
void maj_p_map(uint8_t *p_map, int x, int y, int v, int *p_indx);

#endif