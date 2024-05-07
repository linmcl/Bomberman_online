#include <stdlib.h>
#include <stdio.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <arpa/inet.h>
#include <string.h>
#include "convert.h"

// Fonction pour convertir une adresse IPv6 en un entier
void ipv6_to_bin(const char *ipv6_address, char *bin_ip)
{
    struct in6_addr addr;
    if (inet_pton(AF_INET6, ipv6_address, &addr) != 1)
    {
        fprintf(stderr, "Erreur lors de la conversion de l'adresse IPv6\n");
        exit(EXIT_FAILURE);
    }
    // Utilisation de l'adresse IPv6 sous forme d'entier non signé long long
    memcpy(bin_ip, &addr, sizeof(addr));
}