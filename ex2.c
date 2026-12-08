#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <nom_de_domaine>\n", argv[0]);
        return EXIT_FAILURE;
    }

    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));

    // 1. Filtrage pour ne travailler qu'avec TCP
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    struct addrinfo *res;
    int status = getaddrinfo(argv[1], NULL, &hints, &res);
    if (status != 0) {
        fprintf(stderr, "Erreur getaddrinfo : %s\n", gai_strerror(status));
        return EXIT_FAILURE;
    }

    // 2. Parcours et affichage des adresses IP via getnameinfo
    struct addrinfo *p;
    char host[NI_MAXHOST]; // Buffer suffisant pour IPv4 et IPv6

    for (p = res; p != NULL; p = p->ai_next) {
        int err = getnameinfo(p->ai_addr, p->ai_addrlen,
                              host, sizeof(host),
                              NULL, 0,
                              NI_NUMERICHOST | NI_NUMERICSERV);
        if (err != 0) {
            fprintf(stderr, "Erreur getnameinfo : %s\n", gai_strerror(err));
            continue;
        }

        printf("Adresse IP (%s) : %s\n",
               (p->ai_family == AF_INET) ? "IPv4" : "IPv6",
               host);
    }

    freeaddrinfo(res);
    return EXIT_SUCCESS;
}
