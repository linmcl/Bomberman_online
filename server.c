#include <arpa/inet.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include "server.h"
#include "gestionJeuServer.h"
#include "convert.h"
#include "datagramme.h"
#include <assert.h>

int server_init(int port, int freq, int bomb_time, int grid_w, int grid_h)
{
    int serv_sock = get_sock_serv(port);
    if (serv_sock < 0)
    {
        return -1;
    }

    // initialsation des paramètres de partie
    int partie_solo_id = 0;
    int partie_team_id = 0;
    int socket_client = 0;
    int port_mdiff = 1024;
    int port_UDP = 1025;
    networkParam *param1 = init_networkParam(port_mdiff, port_UDP, 0, partie_solo_id, freq, bomb_time, grid_w, grid_h);
    port_mdiff += 2;
    port_UDP += 2;
    networkParam *param2 = init_networkParam(port_mdiff, port_UDP, 1, partie_team_id, freq, bomb_time, grid_w, grid_h);
    printf("ready to receive connection :\n");
    while (1)
    {
        // accept the connection with player
        socket_client = accept(serv_sock, NULL, NULL);
        if (socket_client == -1)
        {
            perror("accept the connection with player ");
        }

        /*recv du message TCP du clients et lire si il veut jouer en solo ou en equipe */
        uint16_t buf = 0;
        int read = sizeof(uint16_t);
        int recu = 0;
        while ((recu != read))
        {
            recu += recv(socket_client, &buf + recu, read - recu, 0);
        }
        buf = ntohs(buf);

        /*On récupere le CODREQ */
        int mode = buf & mask_codreq;
        printf("mode : %d\n", mode);
        uint16_t msg[11];
        uint8_t bin_ipv6[16];
        int snd, sent;
        switch (mode)
        {
        case 1:
            printf("Mode solo :+joueur n°%d n°%d de socket : %d\n", param1->nbjoueurs, partie_solo_id, socket_client);

            /* envoye les port / addr necessaire au client */
            memset(msg, 0, sizeof(msg));
            ipv6_to_bin(ADDR_MDIFF, (char *)bin_ipv6);
            encodedatP4(msg, 9, param1->nbjoueurs, param1->nbjoueurs % 2,
                        param1->portUDP, param1->port_mdiff, (uint8_t *)bin_ipv6);
            snd = sizeof(uint16_t) * 11;
            sent = 0;
            while ((sent != snd))
            {
                sent += send(socket_client, msg + sent, snd - sent, 0);
            }

            param1->socket[param1->nbjoueurs] = socket_client;
            param1->nbjoueurs += 1;
            if (param1->nbjoueurs == MAX_PLAYER)
            {
                partie_solo_id++;
                pthread_t threadgame;
                if (pthread_create(&threadgame, NULL, init_game, param1))
                {
                    perror("pthread_create init_game solo");
                }
                affichage_networkParam(param1);
                /*Réinitialisation des parametres*/
                port_mdiff += 2;
                port_UDP += 2;
                param1 = init_networkParam(port_mdiff, port_UDP, 0, partie_solo_id, freq, bomb_time, grid_w, grid_h);
            }
            break;
        default:
            printf("Mode team :+joueur n°%d n°%d de socket : %d\n", param2->nbjoueurs, partie_team_id, socket_client);

            /* envoye les port / addr necessaire au client */
            memset(msg, 0, sizeof(msg));
            ipv6_to_bin(ADDR_MDIFF, (char *)bin_ipv6);
            encodedatP4(msg, 10, param2->nbjoueurs, param2->nbjoueurs % 2,
                        param2->portUDP, param2->port_mdiff, (uint8_t *)bin_ipv6);
            snd = sizeof(uint16_t) * 11;
            sent = 0;
            while ((sent != snd))
            {
                sent += send(socket_client, msg + sent, snd - sent, 0);
            }

            param2->socket[param2->nbjoueurs] = socket_client;
            param2->nbjoueurs += 1;
            if (param2->nbjoueurs == MAX_PLAYER)
            {
                partie_team_id++;
                pthread_t threadgame;
                if (pthread_create(&threadgame, NULL, init_game, param2))
                {
                    perror("pthread_create init_game equipe");
                }
                affichage_networkParam(param2);
                /*Réinitialisation des parametres*/
                port_mdiff += 2;
                port_UDP += 2;
                param2 = init_networkParam(port_mdiff, port_UDP, 1, partie_team_id, freq, bomb_time, grid_w, grid_h);
            }
            break;
        }
    }
    close(serv_sock);
    return 0;
}

int get_sock_serv(int port)
{
    int serv_sock = socket(AF_INET6, SOCK_STREAM, 0);
    if (serv_sock < 0)
    {
        fprintf(stderr, "Échec de la création du socket");
        exit(-1);
    }

    int v6only = 0;
    if (setsockopt(serv_sock, IPPROTO_IPV6, IPV6_V6ONLY, (void *)&v6only,
                   sizeof(v6only)) < 0)
    {
        fprintf(stderr, "Échec de setsockopt");
        exit(-1);
    }

    struct sockaddr_in6 serv_addr;
    memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin6_family = AF_INET6;
    serv_addr.sin6_port = htons(port);
    serv_addr.sin6_addr = in6addr_any;
    int optval = 1;
    setsockopt(serv_sock, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval));

    int r = bind(serv_sock, (struct sockaddr *)&serv_addr, sizeof(serv_addr));
    if (r != 0)
    {
        fprintf(stderr, "Échec de bind");
        return -1;
    }

    r = listen(serv_sock, 0);
    if (r != 0)
    {
        fprintf(stderr, "Échec de listen");
        return -1;
    }
    return serv_sock;
}

int main(int argn, char **args)
{
    if (argn >= 5)
    {
        int port = atoi(args[1]);
        assert(port >= 1024 && port <= 49151);
        int freq = atoi(args[2]); // en millisec
        assert(freq >= 0 && freq <= SECOND_IN_MIL);
        int bomb_time = atoi(args[3]); // en sec
        assert(bomb_time >= 0 && bomb_time <= 10);
        int grid_w = atoi(args[4]);
        int grid_h = atoi(args[5]);
        server_init(port, freq, bomb_time,grid_w,grid_h);
    }
    else
    {
        printf("format : ./server <port> <freq> <bomb_time> <grid_w> <grid_h> \n");
    }
}