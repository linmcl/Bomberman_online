#ifndef SERVER_H
#define SERVER_H

// initialise le serveur qui recoit les joueurs (main lobby)
int server_init(int n, int freq, int bomb_time,int grid_w,int grid_h);

// renvoie la socket serveur tcp ipv6/ipv4 reuse 
int get_sock_serv(int port);

#endif