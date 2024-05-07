#ifndef SENDRECV_H
#define SENDRECV_H
#include <arpa/inet.h>

// lis sur la socket et renvoi la taille lu , <=0 si erreur (deco ou autre)
int recv_tcp(char *buf, int socket, int totalsize);
// ecris sur la socket et renvoi la taille ecris , <=0 si erreur (deco ou autre)
int send_tcp(char *buf, int socket, int totalsize);

// renvoi la socket IPV6 d'envoi sur le mdiff
int get_socketsnd_mdiffIPV6_s(char *addr, int port, struct sockaddr_in6 *gradrsend);

// renvoi la socket IPV6 de reception
int get_socketrcv_UDPIPV6_s(char *addr, int port);

// renvoi la socket IPV6 de reception
int get_socketrcv_UDPIPV6_c(char *addrbin, int port);

// renvoi la socket IPV6 d'envoi sur le mdiff
int get_socketsnd_UDPIPV6_c(char *addr, int port, struct sockaddr_in6 *gradrsend);

#endif