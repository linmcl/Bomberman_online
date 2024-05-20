#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include <stdint.h>
#include <net/if.h>
#include <sys/time.h>
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include "datagramme.h"
#include "gestionJeuServer.h"
#include "sendrecv.h"
#include "joueur.h"
#include "board.h"
#include "utiles.h"

networkParam *init_networkParam(int p_mdiff, int p_udp, int modeequipe, int game_id, int freq, int bomb_time, int grid_w, int grid_h)
{
    networkParam *p = malloc(sizeof(networkParam));
    p->socket = malloc(sizeof(int) * 4);
    p->nbjoueurs = 0;
    p->port_mdiff = p_mdiff;
    p->portUDP = p_udp;
    p->modeequipes = modeequipe;
    p->game_id = game_id;
    p->freq = freq;
    p->bomb_time = bomb_time;
    p->end_game = 0;
    pthread_mutex_init(&(p->mutex_socket), NULL);
    pthread_mutex_init(&(p->mutex_end_game), NULL);
    pthread_mutex_init(&(p->mutex_read_tcp), NULL);
    p->grid_w = grid_w;
    p->grid_h = grid_h;
    p->read_tcp_on = malloc(sizeof(int) * 4);
    for (int i = 0; i < 4; i++)
    {
        p->read_tcp_on[i] = 1;
    }
    return p;
}

void free_networkParam(networkParam *param)
{
    pthread_mutex_destroy(&param->mutex_end_game);
    pthread_mutex_destroy(&param->mutex_read_tcp);
    pthread_mutex_destroy(&param->mutex_socket);
    free(param->socket);
    free(param->read_tcp_on);
    free(param);
}

paramTchat *init_paramTchat(networkParam *param, int w)
{
    paramTchat *p = malloc(sizeof(paramTchat));
    p->networkparam = param;
    p->writer = w;
    return p;
}
void free_paramTchat(paramTchat *param)
{
    free(param);
}

void affichage_networkParam(networkParam *p)
{
    printf("networkParam, nbj:%d,[ ", p->nbjoueurs);
    for (int i = 0; i < p->nbjoueurs; i++)
    {
        printf("%d ", p->socket[i]);
    }
    printf("], mdiff:%d, mdiff_UDP:%d modeequipe:%d\n", p->port_mdiff, p->portUDP, p->modeequipes);
}

void *init_game(void *arg)
{
    printf("init_game\n");
    networkParam *param = (networkParam *)arg;
    // verification si les clients sont pret ou pas
    uint16_t buf[1];
    for (int i = 0; i < 4; i++)
    {
        memset(buf, 0, sizeof(buf));
        int recu = recv_tcp((char *)buf, param->socket[i], sizeof(uint16_t));
        if (recu < 0)
        {
            perror("recu 5");
        }
        else if (recu == 0)
        {
            printf("player %d disconnected\n", i);
        }
        else
        {
            printf("player %d ready\n", i);
        }
    }
    start_game(param);
    for (int i = 0; i < param->nbjoueurs; i++)
    {
        close(param->socket[i]);
    }
    free_networkParam(param);
    return 0;
}

board_serv *init_board_serv(int w, int h)
{
    board_serv *b = malloc(sizeof(board_serv));
    b->h = h;
    b->w = w;
    b->bombes = calloc((b->w) * (b->h), sizeof(int));
    b->explosion = calloc((b->w) * (b->h), sizeof(int));
    b->murs = calloc((b->w) * (b->h), sizeof(int));
    b->lb = malloc(sizeof(list_bomb));
    b->lb->head = 0;
    b->le = malloc(sizeof(explosion_list));
    b->le->head = 0;
    b->joueurs = malloc(sizeof(joueur) * 4);
    b->joueurs[0] = init_joueur(0, 0, 0);
    b->joueurs[1] = init_joueur(1, b->w - 1, 0);
    b->joueurs[2] = init_joueur(2, b->w - 1, b->h - 1);
    b->joueurs[3] = init_joueur(3, 0, b->h - 1);
    build_board_serv(b);
    return b;
}

void free_board_serv(board_serv *b)
{
    free(b->bombes);
    free(b->explosion);
    free(b->murs);
    free(b->lb);
    free_explosion_list(b->le);
    free(b->joueurs);
    free(b);
}

void build_board_serv(board_serv *b)
{
    int x, y;
    for (y = 0; y < b->h; y++)
    {
        for (x = 0; x < b->w; x++)
        {
            if (x != 0 && y != 0 && x != b->w - 1 && y != b->h - 1)
            {
                if (y % 2 == 1 && x % 2 == 1)
                {
                    set_grid_board_serv(b, x, y, UNDESTRUCTIBLE_WALL, MURS);
                }
                if (y % 2 == 1 && x % 2 == 0)
                {
                    set_grid_board_serv(b, x, y, DESTRUCTIBLE_WALL, MURS);
                }
            }
        }
    }
}

int get_grid_board_serv(board_serv *b, int x, int y, GRILLE grille)
{
    switch (grille)
    {
    case MURS:
        return b->murs[y * b->w + x];
        break;
    case BOMBES:
        return b->bombes[y * b->w + x];
        break;
    default:
        return b->explosion[y * b->w + x];
        break;
    }
}

void set_grid_board_serv(board_serv *board, int x, int y, int v, GRILLE grille)
{
    switch (grille)
    {
    case MURS:
        board->murs[y * board->w + x] = v;
        break;
    case BOMBES:
        board->bombes[y * board->w + x] = v;
        break;
    default:
        board->explosion[y * board->w + x] = v;
        break;
    }
}

int *board_serv_trad(board_serv *b)
{
    int total_size = b->w * b->h;
    int *trad_board = malloc(sizeof(int) * total_size);
    if (trad_board == NULL)
    {
        perror("Erreur lors de l'allocation mémoire pour trad_board");
        exit(EXIT_FAILURE);
    }

    for (int i = 0; i < total_size; i++)
    {
        if (b->bombes[i] > 0)
        {
            trad_board[i] = BOMBE;
        }
        else if (b->murs[i] > 0)
        {
            // Si un mur est présent, utiliser UNDESTRUCTIBLE_WALL ou DESTRUCTIBLE_WALL
            if (b->murs[i] == UNDESTRUCTIBLE_WALL)
            {
                trad_board[i] = UNDESTRUCTIBLE_WALL;
            }
            else
            {
                trad_board[i] = DESTRUCTIBLE_WALL;
            }
        }
        else if (b->explosion[i] > 0)
        {
            trad_board[i] = EXPLODE;
        }
        else
        {
            trad_board[i] = EMPTY;
        }
    }
    for (int i = 0; i < 4; i++)
    {
        if (b->joueurs[i].statut)
            trad_board[b->joueurs[i].coord.y * b->w + b->joueurs[i].coord.x] = i + 5;
    }

    return trad_board;
}

uint8_t *convert_int_to_uint8t(int *ba, int w, int h, int size)
{
    uint8_t *b = malloc(size);
    if (b == NULL)
    {
        perror("Erreur lors de l'allocation de mémoire pour b");
        exit(EXIT_FAILURE);
    }

    for (int y = 0; y < h; y++)
    {
        for (int x = 0; x < w; x++)
        {
            if (ba[y * w + x] >= 0 && ba[y * w + x] <= 255)
            {
                b[y * w + x] = ba[y * w + x];
            }
        }
    }
    return b;
}

paramGame *init_paramGame(networkParam *ntp)
{
    paramGame *p = malloc(sizeof(paramGame));
    p->networkparam = ntp;
    p->bs = init_board_serv(ntp->grid_w, ntp->grid_h);
    p->last_mv = malloc(sizeof(int) * 4);
    memset(p->last_mv, -1, sizeof(int) * 4);
    p->last_bomb = calloc(4, sizeof(int));
    p->last_num_mv = calloc(4, sizeof(int));
    pthread_mutex_init(&(p->mutex), NULL);
    return p;
}

void free_paramGame(paramGame *param)
{
    free(param->last_bomb);
    free(param->last_mv);
    free(param->last_num_mv);
    free_board_serv(param->bs);
    free(param);
}

void start_game(networkParam *param)
{
    // ecoute les sockets TCP des joueurs
    pthread_t tpthread[param->nbjoueurs];
    for (int i = 0; i < param->nbjoueurs; i++)
    {
        paramTchat *p = init_paramTchat(param, param->socket[i]);
        if (pthread_create(&tpthread[i], NULL, manage_tchat_client, p))
        {
            perror("pthread_create");
        }
    }

    paramGame *paramG = init_paramGame(param);
    pthread_t recv_thread, send_thread;
    if (pthread_create(&recv_thread, NULL, recv_UDP_action, paramG))
    {
        perror("pthread_create recv_udp_action");
    }

    if (pthread_create(&send_thread, NULL, send_Mdiff_map, paramG))
    {
        perror("pthread_create recv_udp_action");
    }
    for (int i = 0; i < param->nbjoueurs; i++)
    {
        pthread_join(tpthread[i], NULL);
    }
    printf("Fin de partie \n");
    pthread_join(send_thread, NULL);
    pthread_join(recv_thread, NULL);
    printf("cloture de la partie\n");
    free_paramGame(paramG);
}

void *manage_tchat_client(void *arg)
{
    paramTchat *param = (paramTchat *)arg;
    int *socket = param->networkparam->socket;
    signal(SIGPIPE, SIG_IGN);
    while (1)
    {
        // On récupere l'entete du message
        uint8_t buf[4];
        memset(buf, 0, 4);
        int recu = recv_tcp((char *)buf, param->writer, 4);
        if (recu == 0)
        {
            printf("Fermeture tcp joueur %d\n", param->writer);
            pthread_mutex_lock(&param->networkparam->mutex_read_tcp);
            param->networkparam->read_tcp_on[get_index(param->networkparam->socket, 4, param->writer)] = -1;
            pthread_mutex_unlock(&param->networkparam->mutex_read_tcp);
            break;
        }
        if (recu < 0)
        {
            perror("recv_tcp\n");
            break;
        }

        // decodage
        uint16_t *entete = (uint16_t *)buf;
        dataP3 *p = init_dataP3(entete);
        int codreq = entete[0] & mask_codreq;

        // reception du message
        char msg[p->len + 1];
        memset(msg, 0, sizeof(msg));
        recu = recv_tcp(msg, param->writer, p->len);
        if (recu == 0)
            printf("Déconection du joueur %d\n", param->writer);
        if (recu < 0)
            perror("recv_tcp\n");
        printf("recv : %s\n", msg);

        // envoie des messages aux destinataires
        for (int i = 0; i < MAX_PLAYER; i++)
        {
            if (codreq == 8 && i % 2 != p->eq)
                continue;
            /*gestion des joueurs deconnecter*/
            pthread_mutex_lock(&param->networkparam->mutex_socket);
            int still_on = param->networkparam->socket[i];
            if (still_on == -1)
            {
                printf("%d\n", i);
                pthread_mutex_unlock(&param->networkparam->mutex_socket);
                continue;
            }
            pthread_mutex_unlock(&param->networkparam->mutex_socket);

            // envoie de l'entete
            uint16_t buf[3];
            memset(buf, 0, sizeof(buf));
            encodedatP3(buf, 13, p->id, p->eq, strlen(msg));
            // envoie de l'entete
            int sent = send_tcp((char *)buf, socket[i], 4);
            if (sent < 0)
            {
                perror("sent1");
                pthread_mutex_lock(&param->networkparam->mutex_socket);
                param->networkparam->socket[i] = -1;
                pthread_mutex_unlock(&param->networkparam->mutex_socket);
                pthread_mutex_lock(&param->networkparam->mutex_read_tcp);
                param->networkparam->read_tcp_on[i] = -1;
                pthread_mutex_unlock(&param->networkparam->mutex_read_tcp);
                continue;
            }
            // envoie du message
            sent = send_tcp(msg, socket[i], strlen(msg));
            if (sent < 0)
            {
                printf("Deconnection du joueur %d\n", i);
                pthread_mutex_lock(&param->networkparam->mutex_socket);
                param->networkparam->socket[i] = -1;
                pthread_mutex_unlock(&param->networkparam->mutex_socket);
                pthread_mutex_lock(&param->networkparam->mutex_read_tcp);
                param->networkparam->read_tcp_on[i] = -1;
                pthread_mutex_unlock(&param->networkparam->mutex_read_tcp);
                continue;
            }
        }
        free_dataP3(p);
    }
    free_paramTchat(param);
    printf("fermeture de la connection tcp\n");
    return 0;
}

void *recv_UDP_action(void *arg)
{
    paramGame *param = (paramGame *)arg;
    printf("début de recv_UDP_action\n");

    // connection au port de reception udp mdiff
    int sockrcv = get_socketrcv_UDPIPV6_s(ADDR_MDIFF, param->networkparam->portUDP);
    if (sockrcv <= 0)
    {
        perror("sockrcv");
    }

    // Mettre le socket en mode non bloquant
    int flags = fcntl(sockrcv, F_GETFL, 0);
    if (flags == -1)
    {
        perror("fcntl");
        exit(EXIT_FAILURE);
    }
    if (fcntl(sockrcv, F_SETFL, flags | O_NONBLOCK) == -1)
    {
        perror("fcntl");
        exit(EXIT_FAILURE);
    }

    while (1)
    {
        pthread_mutex_lock(&param->networkparam->mutex_end_game);
        int end_game = param->networkparam->end_game;
        if (end_game == 1)
        {
            pthread_mutex_unlock(&param->networkparam->mutex_end_game);
            break;
        }
        pthread_mutex_unlock(&param->networkparam->mutex_end_game);

        //  decoder
        uint16_t bufrcv[2];
        memset(bufrcv, 0, 3);
        int recu;
        if ((recu = recvfrom(sockrcv, &bufrcv, sizeof(bufrcv), 0, 0, 0)) < 0)
        {
            if (errno == EAGAIN)
            {
                continue;
            }
            perror("echec de recvfrom.");
        }
        int codreq = ntohs(bufrcv[0]) & mask_codreq;
        // verification de l'intégrité
        if ((codreq == 5 && param->networkparam->modeequipes) || (codreq == 6 && !param->networkparam->modeequipes))
        {
            continue;
        }
        // Décodage de l'entête
        dataP2 *p = init_dataP2(bufrcv);

        // remplace dernier action joueur / bombe
        pthread_mutex_lock(&param->mutex);
        if (param->last_mv[p->id] == -1 || p->num > param->last_num_mv[p->id])
        {
            if (p->action == 4)
            {
                param->last_bomb[p->id] = 1;
            }
            else if (p->action == 5)
            {
                param->last_mv[p->id] = -1;
            }
            else
            {
                param->last_mv[p->id] = p->action;
            }
            param->last_num_mv[p->id] = p->num;
        }
        printf("id: %d act: %d num: %d \n", p->id, p->action, p->num);
        // libere mutex
        pthread_mutex_unlock(&param->mutex);
        free_dataP2(p);
    }
    close(sockrcv);
    printf("fin de recv_udp_action\n");
    return 0;
}

void *send_Mdiff_map(void *arg)
{
    paramGame *param = (paramGame *)arg;
    printf("début de send_Mdiff_map\n");
    struct sockaddr_in6 gradrsend;
    int socksnd = get_socketsnd_mdiffIPV6_s(ADDR_MDIFF, param->networkparam->port_mdiff, &gradrsend);
    struct timeval total_map, freq_map, now;
    gettimeofday(&total_map, NULL);
    long long elapsed_milliseconds;
    long long freq = param->networkparam->freq;
    uint8_t *p_map = malloc(param->bs->w * param->bs->h * 3);
    memset(p_map, 0, param->bs->w * param->bs->h * 3);
    int p_indx = 0;
    unsigned short freq_num = 0;
    unsigned short sec_num = 0;
    while (1)
    {
        // Gestion de fin de jeu
        int r = if_end_game(param);
        if (r >= 0)
        {
            uint16_t buf = 0;
            if (param->networkparam->modeequipes)
            {
                encodedatP1(&buf, 16, 0, r);
            }
            else
            {
                encodedatP1(&buf, 15, r, 0);
            }
            for (int i = 0; i < MAX_PLAYER; i++)
            {
                if (param->networkparam->socket[i] > 0)
                {
                    send_tcp((char *)&buf, param->networkparam->socket[i], 2);
                }
            }
            pthread_mutex_lock(&param->networkparam->mutex_end_game);
            param->networkparam->end_game = 1;
            pthread_mutex_unlock(&param->networkparam->mutex_end_game);
            break;
        }
        p_indx = 0;
        memset(p_map, 0, param->bs->w * param->bs->h * 3);
        gettimeofday(&now, NULL);
        elapsed_milliseconds = (now.tv_sec - freq_map.tv_sec) * 1000000LL + (now.tv_usec - freq_map.tv_usec);
        if (elapsed_milliseconds > freq) // toutes les freq microsec
        {
            pthread_mutex_lock(&param->mutex);
            // appliquer des déplacements joueur+ bombe
            maj_joueurs(param->bs, param->networkparam->bomb_time, param->last_mv, param->last_bomb, p_map, &p_indx);
            maj_bombe(param->bs, param->networkparam->bomb_time, p_map, &p_indx);
            maj_explosion(param->bs, p_map, &p_indx);
            maj_statut_player(param, p_map, &p_indx);
            memset(param->last_mv, -1, sizeof(int) * 4);

            memset(param->last_bomb, 0, sizeof(int) * 4);
            pthread_mutex_unlock(&param->mutex);

            // envoi toute les secondes
            elapsed_milliseconds = (now.tv_sec - total_map.tv_sec) * SECOND_IN_MIL + (now.tv_usec - total_map.tv_usec);
            if (elapsed_milliseconds >= SECOND_IN_MIL)
            {
                //  convertir la map serveur en int*
                int *ba = board_serv_trad(param->bs);
                //  créer le datagramme a envoyer
                uint16_t buf[3 + param->bs->w * param->bs->h]; // Taille maximale du datagramme(surestimation)
                memset(buf, 2, sizeof(buf));

                uint8_t *b = convert_int_to_uint8t(ba, param->bs->w, param->bs->h, param->bs->h * param->bs->w);
                // Encoder l'entête
                encodedatP5(buf, 11, 0, 0, sec_num++, param->bs->h, param->bs->w, b);
                int s = sendto(socksnd, buf, (param->bs->h * param->bs->w) + 6, 0, (struct sockaddr *)&gradrsend, sizeof(gradrsend));
                if (s <= 0)
                {
                    perror("sendto");
                }
                free(ba);
                free(b);
                gettimeofday(&total_map, NULL);
                gettimeofday(&freq_map, NULL);

                memset(p_map, 0, param->bs->w * param->bs->h * 3);
            }
            // envoi tout les freq microseconde
            else
            {
                // créer le datagramme a envoyer
                uint16_t buf[3 + 3 * (param->bs->w * param->bs->h)]; // Taille maximale du datagramme(surestimation)
                memset(buf, 2, sizeof(buf));

                // Encoder l'entête
                encodedatP6(buf, 12, 0, 0, freq_num++, p_indx, p_map);

                int s = sendto(socksnd, buf, 3 * +p_indx + 5, 0, (struct sockaddr *)&gradrsend, sizeof(gradrsend));
                if (s <= 0)
                {
                    perror("sendto");
                }
                gettimeofday(&freq_map, NULL);
            }
        }
    }
    close(socksnd);
    free(p_map);
    return 0;
}

void get_available_explosion(board_serv *b, int x, int y, int *bufpos)
{

    memset(bufpos, 0, 13);
    if (b->bombes[y * b->w + x] == 0)
    {
        perror("erreur pas de bombe ici");
    }
    pos explode_pos[13] = {{0, 0}, {0, -1}, {1, 0}, {0, 1}, {-1, 0}, {1, -1}, {-1, -1}, {-1, 1}, {1, 1}, {0, -2}, {2, 0}, {0, 2}, {-2, 0}};

    for (int i = 0; i < 5; i++)
    {
        int nx = x + explode_pos[i].x;
        int ny = y + explode_pos[i].y;
        if (nx >= b->w || ny >= b->h || nx < 0 || ny < 0)
        {
            continue;
        }
        int mur = b->murs[ny * b->w + nx];
        if (mur == UNDESTRUCTIBLE_WALL)
        {
            bufpos[i] = 0;
        }
        else if (mur == DESTRUCTIBLE_WALL)
        {
            bufpos[i] = 1;
        }
        else
        {
            bufpos[i] = 2;
        }
    }
    int nx = x + explode_pos[5].x;
    int ny = y + explode_pos[5].y;
    if (!(nx >= b->w || ny >= b->h || nx < 0 || ny < 0))
    {
        int mur = b->murs[ny * b->w + nx];
        if (bufpos[1] == 2 && bufpos[4] == 2)
        {
            if (mur == UNDESTRUCTIBLE_WALL)
            {
                bufpos[5] = 0;
            }
            else if (mur == DESTRUCTIBLE_WALL)
            {
                bufpos[5] = 1;
            }
            else
            {
                bufpos[5] = 2;
            }
        }
    }
    for (int i = 6; i < 9; i++)
    {
        int nx = x + explode_pos[i].x;
        int ny = y + explode_pos[i].y;
        if (nx >= b->w || ny >= b->h || nx < 0 || ny < 0)
        {
            continue;
        }
        int mur = b->murs[ny * b->w + nx];
        if (bufpos[i - 5] == 2 && bufpos[i - 4] == 2)
        {
            if (mur == UNDESTRUCTIBLE_WALL)
            {
                bufpos[i] = 0;
            }
            else if (mur == DESTRUCTIBLE_WALL)
            {
                bufpos[i] = 1;
            }
            else
            {
                bufpos[i] = 2;
            }
        }
    }
    for (int i = 9; i < 13; i++)
    {
        int nx = x + explode_pos[i].x;
        int ny = y + explode_pos[i].y;
        if (nx >= b->w || ny >= b->h || nx < 0 || ny < 0)
        {
            continue;
        }
        int mur = b->murs[ny * b->w + nx];
        if (bufpos[i - 8] == 2)
        {
            if (mur == UNDESTRUCTIBLE_WALL)
            {
                bufpos[i] = 0;
            }
            else if (mur == DESTRUCTIBLE_WALL)
            {
                bufpos[i] = 1;
            }
            else
            {
                bufpos[i] = 2;
            }
        }
    }
}

void maj_bombe(board_serv *b, int bombe_time, uint8_t *p_map, int *p_indx)
{
    time_t now = time(NULL);
    pos explode_pos[13] = {{0, 0}, {0, -1}, {1, 0}, {0, 1}, {-1, 0}, {1, -1}, {-1, -1}, {-1, 1}, {1, 1}, {0, -2}, {2, 0}, {0, 2}, {-2, 0}};
    while (b->lb->head != 0 && (now - b->lb->head->data->time) > bombe_time)
    {
        int bufpos[13];
        memset(bufpos, 0, sizeof(int) * 13);
        int x = b->lb->head->data->x;
        int y = b->lb->head->data->y;
        // on reécupere les positions des explosions
        get_available_explosion(b, x, y, bufpos);
        for (int i = 0; i < 13; i++)
        {
            if (bufpos[i] > 0)
            {
                // on rajoute l'explosion
                int nx = x + explode_pos[i].x;
                int ny = y + explode_pos[i].y;
                b->explosion[ny * b->w + nx] = 1;
                // ajoute a la liste d'explosions
                explosion *e = malloc(sizeof(explosion));
                e->time_delay = now;
                e->x = nx;
                e->y = ny;
                add_explosion(b->le, e);
                maj_p_map(p_map, nx, ny, 4, p_indx);
                // suppression du mur
                b->murs[ny * b->w + nx] = 0;
            }
        }
        remove_first_bomb(b->lb);
        b->bombes[y * b->w + x] = 0;
    }
}

// met a jours les explosions
void maj_explosion(board_serv *b, uint8_t *p_map, int *p_indx)
{
    time_t now = time(NULL);
    while (b->le->head != 0 && (now - b->le->head->data->time_delay) > 2)
    {
        int x = b->le->head->data->x;
        int y = b->le->head->data->y;
        b->murs[y * b->w + x] = 0;
        b->explosion[y * b->w + x] = 0;
        remove_first_explosion(b->le);
        maj_p_map(p_map, x, y, 0, p_indx);
    }
}
void apply_action_move(board_serv *b, int jid, int action, uint8_t *p_map, int *p_indx)
{
    if (action != 0 && action != 1 && action != 2 && action != 3 && action != 4 && action != 5)
    {
        return;
    }
    pos dep[4] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    int px = b->joueurs[jid].coord.x;
    int py = b->joueurs[jid].coord.y;
    int nx = b->joueurs[jid].coord.x + dep[action].x;
    int ny = b->joueurs[jid].coord.y + dep[action].y;

    if (nx >= b->w || ny >= b->h || nx < 0 || ny < 0)
    {
        return;
    }
    if (b->murs[ny * b->w + nx])
    {
        return;
    }
    if (b->bombes[ny * b->w + nx])
    {
        return;
    }
    for (int i = 0; i < 4; i++)
    {
        if (i != jid && b->joueurs[i].statut != 0)
        {
            if (b->joueurs[i].coord.x == nx && b->joueurs[i].coord.y == ny)
            {
                return;
            }
        }
    }
    // déplacement du joueur jid
    b->joueurs[jid].coord.x = nx;
    b->joueurs[jid].coord.y = ny;
    maj_p_map(p_map, px, py, 0, p_indx);
    maj_p_map(p_map, nx, ny, 5 + jid, p_indx);

    // affichage de la bombe si il y'en avait une
    if (b->bombes[py * b->w + px])
    {
        maj_p_map(p_map, px, py, 3, p_indx);
    }
}

void apply_action_bomb(board_serv *b, int bomb_time, int jid, int bomb, uint8_t *p_map, int *p_indx)
{
    if (bomb <= 0)
    {
        return;
    }
    if (time(NULL) - b->joueurs[jid].bomb_time > bomb_time)
    {
        int nx = b->joueurs[jid].coord.x;
        int ny = b->joueurs[jid].coord.y;
        maj_p_map(p_map, nx, ny, 3, p_indx);

        add_bombe_bs(b, nx, ny);
        b->joueurs[jid].bomb_time = time(NULL);
    }
}

void maj_joueurs(board_serv *b, int bombe_time, int *p_action, int *p_bombe, uint8_t *p_map, int *p_indx)
{
    for (int i = 0; i < 4; i++)
    {
        if (b->joueurs[i].statut == 1)
        {
            apply_action_move(b, i, p_action[i], p_map, p_indx);
            apply_action_bomb(b, bombe_time, i, p_bombe[i], p_map, p_indx);
        }
    }
}

void add_bombe_bs(board_serv *b, int x, int y)
{
    bomb *bob = malloc(sizeof(bomb));
    bob->time = time(NULL);
    bob->x = x;
    bob->y = y;
    add_bomb(b->lb, bob);
    b->bombes[y * b->w + x] = 1;
}

void maj_statut_player(paramGame *pg, uint8_t *p_map, int *p_indx)
{
    for (int i = 0; i < 4; i++)
    {
        if (pg->bs->joueurs[i].statut)
        {
            int nx = pg->bs->joueurs[i].coord.x;
            int ny = pg->bs->joueurs[i].coord.y;
            if (pg->bs->explosion[ny * pg->bs->w + nx])
            {
                shutdown(pg->networkparam->socket[i], SHUT_RD);
                pg->bs->joueurs[i].statut = 0;
                pg->bs->joueurs[i].coord.x = -99;
                pg->bs->joueurs[i].coord.y = -99;
                maj_p_map(p_map, nx, ny, 4, p_indx);
            }
        }
    }
}

int if_end_game(paramGame *pg)
{
    // FIN si tout les joueurs se sont déconnecter
    int all_off = 1;
    pthread_mutex_lock(&pg->networkparam->mutex_read_tcp);
    for (int i = 0; i < MAX_PLAYER; i++)
    {
        if (pg->networkparam->read_tcp_on[i] != -1)
        {
            all_off = 0;
        }
    }
    pthread_mutex_unlock(&pg->networkparam->mutex_read_tcp);
    if (all_off)
    {
        // on détermine le gagnant  , 0 si tout le monde est mort
        for (int i = 0; i < 4; i++)
        {
            if (pg->bs->joueurs[i].statut == 1)
            {
                if (pg->networkparam->modeequipes)
                {
                    return i % 2;
                }
                else
                {
                    return i;
                }
            }
        }
        return 4;
    }

    if (pg->networkparam->modeequipes)
    {
        int eq0 = 0;
        int eq1 = 0;
        for (int i = 0; i < 4; i++)
        {
            if (pg->bs->joueurs[i].statut == 1)
            {
                int eq = pg->bs->joueurs[i].id % 2;
                if (eq == 0)
                {
                    eq0 = 1;
                }
                else
                {
                    eq1 = 1;
                }
                if (eq0 && eq1)
                {
                    return -1;
                }
            }
        }
        if (eq0 == 1 && eq1 == 0)
        {
            return 0;
        }
        else if (eq0 == 0 && eq1 == 1)
        {
            return 1;
        }
        else
        {
            return 4;
        }
    }
    else
    {
        int survivor = 4;
        for (int i = 0; i < 4; i++)
        {
            if (pg->bs->joueurs[i].statut)
            {
                if (survivor != 4)
                {
                    return -1;
                }
                survivor = i;
            }
        }
        return survivor;
    }
}

void maj_p_map(uint8_t *p_map, int x, int y, int v, int *p_indx)
{
    p_map[*p_indx * 3] = y;
    p_map[*p_indx * 3 + 1] = x;
    p_map[*p_indx * 3 + 2] = v;
    *p_indx += 1;
}
