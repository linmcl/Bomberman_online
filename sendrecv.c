#include <arpa/inet.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>
#include <net/if.h>
#include "sendrecv.h"

int recv_tcp(char *buf, int socket, int totalsize)
{
    int recu = 0;
    int read = 0;
    int tot = totalsize;
    while (recu != tot)
    {
        read = recv(socket, buf + recu, tot - recu, 0);
        if (read <= 0)
        {
            return read;
        }
        recu += read;
    }
    return recu;
}

int send_tcp(char *buf, int socket, int totalsize)
{
    int tot = totalsize;
    int env = 0;
    int sent = 0;
    while ((sent != tot))
    {
        env = send(socket, buf + sent, tot - sent, 0);
        if (env <= 0)
        {
            return env;
        }
        sent += env;
    }
    return sent;
}

int get_socketrcv_UDPIPV6_s(char *addr, int port)
{
    int sockrcv = socket(AF_INET6, SOCK_DGRAM, 0);
    struct sockaddr_in6 gradrcv;
    memset(&gradrcv, 0, sizeof(gradrcv));
    gradrcv.sin6_family = AF_INET6;
    gradrcv.sin6_addr = in6addr_any;
    gradrcv.sin6_port = htons(port);

    // lier la socket et l'adresse IP/PORT distant
    if (bind(sockrcv, (struct sockaddr *)&gradrcv, sizeof(gradrcv)))
    {
        perror("erreur bind");
        close(sockrcv);
    }

    struct ipv6_mreq group;
    inet_pton(AF_INET6, addr, &group.ipv6mr_multiaddr.s6_addr);
    group.ipv6mr_interface = if_nametoindex("eth0");
    if (setsockopt(sockrcv, IPPROTO_IPV6, IPV6_JOIN_GROUP, &group, sizeof(group)) < 0)
    {
        perror("erreur abonnement groupe");
        close(sockrcv);
    }
    return sockrcv;
}

int get_socketsnd_mdiffIPV6_s(char *addr, int port, struct sockaddr_in6 *gradrsend)
{
    int socksnd = socket(AF_INET6, SOCK_DGRAM, 0);
    memset(gradrsend, 0, sizeof(struct sockaddr_in6));
    gradrsend->sin6_family = AF_INET6;
    inet_pton(AF_INET6, addr, &gradrsend->sin6_addr);
    gradrsend->sin6_port = htons(port);
    int ifindex = if_nametoindex("eth0");
    gradrsend->sin6_scope_id = ifindex; // ou 0 pour l’interface multicast par défaut
    return socksnd;
}

int get_socketrcv_UDPIPV6_c(char *addrbin, int port)
{
    int sockrcv = socket(AF_INET6, SOCK_DGRAM, 0);
    struct sockaddr_in6 gradrcv;
    memset(&gradrcv, 0, sizeof(gradrcv));
    gradrcv.sin6_family = AF_INET6;
    gradrcv.sin6_addr = in6addr_any;
    gradrcv.sin6_port = htons(port);
    int optval = 1;
    setsockopt(sockrcv, SOL_SOCKET, SO_REUSEADDR, &optval, sizeof(optval));

    // lier la socket et l'adresse IP/PORT distant
    if (bind(sockrcv, (struct sockaddr *)&gradrcv, sizeof(gradrcv)))
    {
        perror("erreur bind");
        close(sockrcv);
    }

    struct ipv6_mreq group;
    //  inet_pton(AF_INET6, addr, &group.ipv6mr_multiaddr.s6_addr);
    memmove(&group.ipv6mr_multiaddr.s6_addr, addrbin, 16);
    group.ipv6mr_interface = if_nametoindex("eth0");
    if (setsockopt(sockrcv, IPPROTO_IPV6, IPV6_JOIN_GROUP, &group, sizeof(group)) < 0)
    {
        perror("erreur abonnement groupe");
        close(sockrcv);
    }
    return sockrcv;
}

int get_socketsnd_UDPIPV6_c(char *addrbin, int port, struct sockaddr_in6 *gradrsend)
{
    int socksnd = socket(AF_INET6, SOCK_DGRAM, 0);
    memset(gradrsend, 0, sizeof(struct sockaddr_in6));
    gradrsend->sin6_family = AF_INET6;
    memmove(&gradrsend->sin6_addr, addrbin, 16);
    gradrsend->sin6_port = htons(port);
    int ifindex = if_nametoindex("eth0");
    gradrsend->sin6_scope_id = ifindex; // ou 0 pour l’interface multicast par défaut
    return socksnd;
}