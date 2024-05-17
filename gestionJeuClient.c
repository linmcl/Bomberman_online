#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <errno.h>
#include <ncurses.h>
#include <fcntl.h>
#include <poll.h>

#include <unistd.h>
#include "gestionJeuClient.h"
#include "datagramme.h"
#include "sendrecv.h"
#include "joueur.h"

unsigned short num_message = 0;

paramtc *init_paramtc(int socket_serv, int id, int eq, int portUDP, int port_mdiff, char *addr_mdiff, int modeequipe, int max_x, int max_y)
{
    paramtc *p = malloc(sizeof(paramtc));
    p->socket_server = socket_serv;
    p->id = id;
    p->eq = eq;
    p->port_mdiff = port_mdiff;
    p->portUDP = portUDP;
    p->addr_mdiff = malloc(sizeof(uint8_t) * 16);
    memcpy(p->addr_mdiff, addr_mdiff, 16);
    p->modeequipes = modeequipe;
    p->max_x = max_x;
    p->max_y = max_y;
    p->quit = 0;
    pthread_mutex_init(&(p->mutex_quit), NULL);
    p->end_game = 0;
    pthread_mutex_init(&(p->mutex_end_game), 0);
    memset(p->end_text, 0, sizeof(p->end_text));
    pthread_mutex_init(&(p->mutex_ncurse), 0);

    return p;
}

void free_paramtc(paramtc *param)
{
    pthread_mutex_destroy(&param->mutex_quit);
    pthread_mutex_destroy(&param->mutex_end_game);
    pthread_mutex_destroy(&param->mutex_ncurse);
    free(param->addr_mdiff);
    free(param);
}

void *send_action(void *arg)
{
    paramtc *param = (paramtc *)arg;
    // initialisation de la socket d'envoi des donnée vers le server
    struct sockaddr_in6 gradrsend;
    int socksnd = get_socketsnd_UDPIPV6_c(param->addr_mdiff, param->portUDP, &gradrsend);

    // Initialisation de ncurses
    start_color();
    curs_set(0);
    cbreak();
    noecho();
    keypad(stdscr, TRUE);

    line *l = malloc(sizeof(line));
    l->cursor = 0;
    memset(l->data, 0, 100);
    // Affiche le chat text en bas du terminal
    int chat_start_y = param->max_y - 1; // Décalage vers le bas

    struct pollfd fds;
    fds.fd = STDIN_FILENO;
    fds.events = POLLOUT;

    while (1)
    {
        int ch;
        int val;
        uint16_t buf[2];

        // met en mode non bloquant
        int flags = fcntl(STDIN_FILENO, F_GETFL, 0);
        if (flags == -1)
            printf("erreur\n");
        if (fcntl(STDIN_FILENO, F_SETFL, flags | O_NONBLOCK) == -1)
            printf("erreur\n");
        poll(&fds, 1, 0);
        if (!(fds.revents & POLLOUT))
        {
            continue;
        }
        else
        {
            pthread_mutex_lock(&param->mutex_ncurse);
            ch = getch();
            // met en mode bloquant
            flags = fcntl(STDIN_FILENO, F_GETFL, 0);
            if (flags == -1)
                printf("erreur\n");
            flags &= ~O_NONBLOCK;
            if (fcntl(STDIN_FILENO, F_SETFL, flags) == -1)
                printf("erreur\n");
            pthread_mutex_unlock(&param->mutex_ncurse);
        }

        if (ch == KEY_UP)
        {
            val = 0;
        }
        else if (ch == KEY_DOWN)
        {
            val = 2;
        }
        else if (ch == KEY_LEFT)
        {
            val = 3;
        }
        else if (ch == KEY_RIGHT)
        {
            val = 1;
        }
        else if (ch == 9) // TAB
        {
            val = 4;
        }
        else if (ch == 27) // ESC
        {
            pthread_mutex_lock(&param->mutex_quit);
            param->quit = 1;
            pthread_mutex_unlock(&param->mutex_quit);
            break;
        }
        else if (ch == KEY_BACKSPACE)
        {
            if (l->cursor > 0)
            {
                l->data[l->cursor] = '\0';
                l->cursor--;
            }
        }
        else
        {
            if (ch == 10)
            {
                if (l->cursor > 0)
                {
                    pthread_mutex_lock(&param->mutex_end_game);
                    if (!param->end_game)
                    {
                        int r = send_tchat_tcp(l->data, param);
                        if (r <= 0)
                        {
                            perror("sent_tchat_tcp");
                            free(l);
                            exit(1);
                        }
                    }
                    pthread_mutex_unlock(&param->mutex_end_game);
                    memset(l->data, 0, TEXT_SIZE);
                    l->cursor = 0;
                }
            }
            else
            {
                // 6 -> ESPACE
                if (ch >= 6 && l->cursor < TEXT_SIZE)
                {
                    l->data[(l->cursor)++] = ch;
                }
            }
            val = 6;
        }
        pthread_mutex_lock(&param->mutex_ncurse);
        refresh_tchat(l, param->max_x, chat_start_y);
        pthread_mutex_unlock(&param->mutex_ncurse);
        if (val >= 6)
        {
            continue;
        }
        // encode de l'entête
        if (param->modeequipes)
        {
            encodedatP2(buf, 6, param->id, param->eq, num_message, val);
        }
        else
        {
            encodedatP2(buf, 5, param->id, param->eq, num_message , val);
        }
        num_message = (num_message + 1) % 8092;
        int s = sendto(socksnd, &buf, sizeof(buf), 0, (struct sockaddr *)&gradrsend, sizeof(gradrsend));
        if (s < 0)
        {
            perror("erreur send\n");
        }
        usleep(10000);
    }
    free(l);
    close(socksnd);
    return 0;
}

void *recv_tcp_server(void *args)
{
    paramtc *param = (paramtc *)args;
    line tchat_history[5];
    for (int i = 0; i < 5; i++)
    {
        memset(tchat_history[i].data, 0, TEXT_SIZE);
        tchat_history[i].cursor = 0;
    }
    int chat_start_y = param->max_y - 3;
    int idx = 0;
    while (1)
    {
        pthread_mutex_lock(&param->mutex_quit);
        pthread_mutex_lock(&param->mutex_end_game);
        int quit = param->quit;
        int end_game = param->end_game;
        if (quit == 1 || end_game == 1)
        {
            pthread_mutex_unlock(&param->mutex_quit);
            pthread_mutex_unlock(&param->mutex_end_game);
            break;
        }
        pthread_mutex_unlock(&param->mutex_quit);
        pthread_mutex_unlock(&param->mutex_end_game);

        // on met le mode non-bloquant
        int flags = fcntl(param->socket_server, F_GETFL, 0);
        if (flags == -1)
            printf("erreur\n");
        if (fcntl(param->socket_server, F_SETFL, flags | O_NONBLOCK) == -1)
            printf("erreur\n");
        // On récupere l'entete du message
        uint16_t entete[2];
        memset(entete, 0, 4);
        int recu = recv_tcp((char *)entete, param->socket_server, 2);
        if (recu <= 0)
        {
            if (errno == EAGAIN)
            {
                continue;
            }
            exit(1);
        }
        // on remet le mode bloquant
        flags = fcntl(param->socket_server, F_GETFL, 0);
        if (flags == -1)
            printf("erreur\n");
        flags &= ~O_NONBLOCK;
        if (fcntl(param->socket_server, F_SETFL, flags) == -1)
            printf("erreur\n");

        int codreq = ntohs(entete[0]) & mask_codreq;
        if ((codreq == 15 && !param->modeequipes) || (codreq == 16 && param->modeequipes))
        {

            if (codreq == 15)
                sprintf(param->end_text, "Le vainqueur est %d !", (int)(ntohs(entete[0]) & mask_id) >> 13);
            else
                sprintf(param->end_text, "Les vainqueurs sont %d !", (int)(ntohs(entete[0]) & mask_eq) >> 15);
            pthread_mutex_lock(&param->mutex_ncurse);
            mvprintw(0, 0, "%s", param->end_text);
            mvprintw(1, 0, "-%s-", "Press esc to quit.");
            refresh();
            pthread_mutex_unlock(&param->mutex_ncurse);
            pthread_mutex_lock(&param->mutex_end_game);
            param->end_game = 1;
            pthread_mutex_unlock(&param->mutex_end_game);
            break;
        }

        // ignore si mauvais codreq
        recu = recv_tcp((char *)entete + 2, param->socket_server, 2);
        if (recu <= 0)
        {
            perror("recv_tcp 1\n");
            break;
        }

        // décodage
        dataP3 *p = init_dataP3(entete);
        // reception du message
        char msg[p->len + 1];
        memset(msg, 0, sizeof(msg));
        recu = recv_tcp(msg, param->socket_server, p->len);
        if (recu <= 0)
        {
            free_dataP3(p);
            break;
        }

        char smsg[TEXT_SIZE];
        sprintf(smsg, "Joueur %d :%s", p->id, msg);

        memset(tchat_history[idx].data, 0, TEXT_SIZE);
        tchat_history[idx].cursor = 0;

        memcpy(tchat_history[idx].data, smsg, strlen(smsg) + 1);
        tchat_history[idx].cursor = strlen(smsg);
        pthread_mutex_lock(&param->mutex_ncurse);
        affiche_tchat_historique(tchat_history, param->max_x, chat_start_y, idx);
        pthread_mutex_unlock(&param->mutex_ncurse);
        idx = (idx + 1) % 5;
        free_dataP3(p);
    }

    return 0;
}

int send_tchat_tcp(char *msg, paramtc *param)
{
    uint16_t buf[3];
    memset(buf, 0, sizeof(buf));
    if (param->modeequipes)
    {
        encodedatP3(buf, 8, param->id, param->eq, strlen(msg));
    }
    else
    {
        encodedatP3(buf, 7, param->id, param->eq, strlen(msg));
    }
    // envoie de l'entete
    int sent = send_tcp((char *)buf, param->socket_server, 4);
    if (sent <= 0)
    {
        return sent;
    }
    // envoie du messages
    sent = send_tcp(msg, param->socket_server, strlen(msg));
    if (sent <= 0)
    {
        return sent;
    }
    return 1;
}

void *recv_mdiff_serv(void *args)
{
    paramtc *param = (paramtc *)args;
    int sockrcv = get_socketrcv_UDPIPV6_c(param->addr_mdiff, param->port_mdiff);
    if (sockrcv <= 0)
    {
        perror("sockrcv client");
    }
    int flag = 0;
    board *b = malloc(sizeof(board));
    while (1)
    {
        pthread_mutex_lock(&param->mutex_quit);
        if (param->quit)
        {
            pthread_mutex_unlock(&param->mutex_quit);
            break;
        }
        pthread_mutex_unlock(&param->mutex_quit);
        int recu = 0;
        uint16_t buf[65536]; // taille maximale du datagramme (à ajuster selon la taille de la carte)
        memset(buf, 0, 1000 * sizeof(uint16_t));
        if ((recu = recvfrom(sockrcv, buf, 1000, 0, 0, 0)) < 0)
        {
            perror("echec de recvfrom.");
            exit(1);
        }

        int codreq = ntohs(buf[0]) & mask_codreq;
        if (codreq == 11)
        {
            dataP5 *p = init_dataP5(buf);
            if (!flag)
            {
                b->h = p->hauteur;
                b->w = p->largeur;
                b->grid = malloc(sizeof(int) * b->h * b->w);
                flag = 1;
            }
            memset(b->grid, 0, sizeof(int) * b->h * b->w);
            uint8ArrayToIntArray(p->tab, b->h * b->w, b->grid);
            free_dataP5(p);
        }
        else if (codreq == 12)
        {
            dataP6 *p = init_dataP6(buf);
            if (flag)
            {
                for (int i = 0; i < p->nb; i++)
                {
                    int ny = p->tab[3 * i];
                    int nx = p->tab[3 * i + 1];
                    int v = p->tab[3 * i + 2];
                    b->grid[ny * b->w + nx] = v;
                }
            }
            free_dataP6(p);
        }
        pthread_mutex_lock(&param->mutex_ncurse);
        refresh_game(b, NULL);
        pthread_mutex_unlock(&param->mutex_ncurse);
    }
    free(b->grid);
    free(b);
    close(sockrcv);
    return 0;
}

int modulo(int a, int b)
{
    return (a % b + b) % b;
}

int get_grid(board *b, int x, int y)
{
    return b->grid[y * b->w + x];
}

void set_grid(board *b, int x, int y, int v)
{
    b->grid[y * b->w + x] = v;
}
void uint8ArrayToIntArray(const uint8_t *uint8Array, size_t uint8ArraySize, int *intArray)
{
    size_t i;
    for (i = 0; i < uint8ArraySize; ++i)
    {
        intArray[i] = uint8Array[i];
    }
}
void refresh_tchat(line *l, int max_x, int chat_start_y)
{
    init_pair(1, COLOR_YELLOW, COLOR_BLACK);
    attron(COLOR_PAIR(1));
    attron(A_BOLD);
    int x;
    for (x = 0; x < max_x; x++)
    {
        if (x >= TEXT_SIZE || x >= l->cursor)
        {
            mvaddch(chat_start_y, x, ' ');
        }
        else
        {
            mvaddch(chat_start_y, x, l->data[x]);
        }
    }
    attroff(A_BOLD);
    attroff(COLOR_PAIR(1));
}

void affiche_tchat_historique(line tchat_history[], int max_x, int chat_start_y, int idx)
{
    init_pair(1, COLOR_YELLOW, COLOR_BLACK);
    attron(COLOR_PAIR(1));
    attron(A_BOLD);

    int idx2 = idx;
    int diff = 0;

    for (int y = 0; y < 5; y++)
    {
        if (tchat_history[idx2].cursor != 0)
        {
            for (int x = 0; x < max_x; x++)
            {
                if (x >= TEXT_SIZE || x >= tchat_history[idx2].cursor)
                {
                    mvaddch(chat_start_y - diff, x, ' ');
                }
                else
                {
                    mvaddch(chat_start_y - diff, x, tchat_history[idx2].data[x]);
                }
            }
            diff++;
        }
        idx2 = modulo(idx2 - 1, 5);
    }
    attroff(A_BOLD);
    attroff(COLOR_PAIR(1));
}

void refresh_game(board *b, line *l)
{
    //  Calcul des coordonnées de départ du terrain
    int max_y, max_x;
    getmaxyx(stdscr, max_y, max_x);
    int start_y = (max_y - b->h) / 2 - 5; // Décale le terrain vers le haut de 5 lignes pour l'affichage de l'historique
    int start_x = (max_x - b->w) / 2;     // Décale le terrain vers la gauche

    // Affiche les limites horizontales du terrain
    mvhline(start_y - 1, start_x - 1, ACS_HLINE, b->w + 2);
    mvhline(start_y + b->h, start_x - 1, ACS_HLINE, b->w + 2);

    // Affiche les limites verticales du terrain
    mvvline(start_y, start_x - 1, ACS_VLINE, b->h);
    mvvline(start_y, start_x + b->w, ACS_VLINE, b->h);

    // Affiche les coins du terrain
    mvaddch(start_y - 1, start_x - 1, ACS_ULCORNER);       // Coin supérieur gauche
    mvaddch(start_y - 1, start_x + b->w, ACS_URCORNER);    // Coin supérieur droit
    mvaddch(start_y + b->h, start_x - 1, ACS_LLCORNER);    // Coin inférieur gauche
    mvaddch(start_y + b->h, start_x + b->w, ACS_LRCORNER); // Coin inférieur droit

    // Affiche le contenu du terrain
    int x, y;
    for (y = 0; y < b->h; y++)
    {
        for (x = 0; x < b->w; x++)
        {
            char c;
            switch (get_grid(b, x, y))
            {
            case EXPLODE:
                c = 'E';
                break;
            case UNDESTRUCTIBLE_WALL:
                c = '#';
                break;
            case DESTRUCTIBLE_WALL:
                c = 'D';
                break;
            case PLAYER0:
                c = '0';
                break;
            case PLAYER1:
                c = '1';
                break;
            case PLAYER2:
                c = '2';
                break;
            case PLAYER3:
                c = '3';
                break;
            case EMPTY:
                c = ' ';
                break;
            case BOMBE:
                c = 'B';
                break;
            default:
                c = '?';
                break;
            }
            if (c == '?')
            {
                printf("??????????????????????????");
            }
            mvaddch(start_y + y, start_x + x, c); // Utilise les coordonnées ajustées pour afficher le terrain au centre
        }
    }

    // Applique les changements au terminal
    refresh();
}
