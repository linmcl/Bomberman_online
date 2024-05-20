#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netdb.h>
#include <pthread.h>
#include <ncurses.h>

#include "gestionJeuClient.h"
#include "datagramme.h"
#include "sendrecv.h"

int main(int argc, char const *argv[])
{
    /* récupere les paramètres en argument d'exécution du client*/
    if (argc < 3)
    {
        printf("format : ./client <addr> <port> <mode> \n");
        exit(1);
    }
    const char *HOSTNAME = argv[1];
    const char *PORT = argv[2];
    const int mode = atoi(argv[3]);

    //  connection au serveur
    int socket_fd;
    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_V4MAPPED | AI_ALL;
    struct addrinfo *r;
    if ((getaddrinfo(HOSTNAME, PORT, &hints, &r)) != 0)
    {
        perror("Erreur getaddrinfo");
        exit(EXIT_FAILURE);
    }
    struct addrinfo *p;
    p = r;
    while (p != NULL)
    {
        if ((socket_fd = socket(p->ai_family, p->ai_socktype, p->ai_protocol)) > 0)
        {
            if (connect(socket_fd, p->ai_addr, p->ai_addrlen) == 0)
                break;
            close(socket_fd);
        }
        p = p->ai_next;
    }
    if (p == NULL)
    {
        perror("erreur de connexion");
        exit(EXIT_FAILURE);
    }
    freeaddrinfo(r);
    printf("Connection établis avec le serveur \n");
    /* envoyer le message de connection au serveur*/
    uint16_t init_buf;
    encodedatP1(&init_buf, mode, 0, 0);
    int send = send_tcp((char *)&init_buf, socket_fd, sizeof(uint16_t));
    if (send <= 0)
    {
        perror("send 1");
        return 1;
    }
    uint16_t buf[11];
    /*receptionne le message du serveur pour initialiser la communication */
    int recu = recv_tcp((char *)buf, socket_fd, sizeof(uint16_t) * 11);
    if (recu <= 0)
    {
        perror("recu 1");
        return 1;
    }

    // décodage
    dataP4 *p4 = init_dataP4(buf);
    printf("datajeu: %d %d %d %d %d\n", buf[0] & mask_codreq, p4->id, p4->eq, p4->portUDP,
           p4->port_mdiff);

    initscr();
    int max_x, max_y;
    getmaxyx(stdscr, max_y, max_x);
    paramtc *param = init_paramtc(socket_fd, p4->id, p4->eq, p4->portUDP, p4->port_mdiff, p4->addr_mdiff, mode - 1, max_x, max_y);
    free_dataP4(p4);

    // envoie au serveur que le joueur est pret ;
    uint16_t pret_buf;
    encodedatP1(&init_buf, 3 + param->modeequipes, param->id, param->eq);
    send = send_tcp((char *)&pret_buf, socket_fd, sizeof(uint16_t));
    if (send <= 0)
    {
        perror("send 3");
        return 1;
    }

    pthread_t recv_tcp_thread,
        send_action_thread, recv_mdiff_thread;
    // Lancer un thread pour envoyer des messages tcp au serveur
    if (pthread_create(&send_action_thread, NULL, send_action, param) != 0)
        perror("Erreur lors de la création du thread d'envoi");

    // Lancer un thread pour recevoir des messages du serveur
    if (pthread_create(&recv_tcp_thread, NULL, recv_tcp_server, param) != 0)
        perror("Erreur lors de la création du thread de réception");

    // Lancer un thread pour envoyer la map aux joueurs
    if (pthread_create(&recv_mdiff_thread, NULL, recv_mdiff_serv, param) != 0)
        perror("Erreur lors de la création du thread de réception");

    pthread_join(send_action_thread, NULL);
    pthread_join(recv_tcp_thread, NULL);
    pthread_mutex_lock(&param->mutex_ncurse);
    erase();
    endwin();
    pthread_mutex_unlock(&param->mutex_ncurse);
    printf("%s\n", param->end_text);
    free_paramtc(param);
    return 0;
}
