#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>

#define BUFFER_SIZE 4096

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <nom_de_domaine>\n", argv[0]);
        return EXIT_FAILURE;
    }

    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));

    // 1. Filtrer uniquement IPv4 et TCP (une seule adresse IPv4 retournée)
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    // 2. Renseigner le service "http" (ou "80") pour inclure le port dans sockaddr
    struct addrinfo *res;
    int status = getaddrinfo(argv[1], "80", &hints, &res);
    if (status != 0) {
        fprintf(stderr, "Erreur getaddrinfo : %s\n", gai_strerror(status));
        return EXIT_FAILURE;
    }

    // 3a. Création du socket compatible avec la struct sockaddr obtenue
    int sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (sockfd == -1) {
        perror("Erreur socket");
        freeaddrinfo(res);
        return EXIT_FAILURE;
    }

    // 3b. Ouverture de la connexion vers le serveur
    if (connect(sockfd, res->ai_addr, res->ai_addrlen) == -1) {
        perror("Erreur connect");
        close(sockfd);
        freeaddrinfo(res);
        return EXIT_FAILURE;
    }

    // 3c. Envoi d'une requête HTTP GET au serveur avec write
    char request[512];
    int req_len = snprintf(request, sizeof(request),
                           "GET / HTTP/1.0\r\nHost: %s\r\n\r\n", argv[1]);

    if (write(sockfd, request, req_len) == -1) {
        perror("Erreur write");
        close(sockfd);
        freeaddrinfo(res);
        return EXIT_FAILURE;
    }

    // 3d & 3e. Lecture de la réponse avec read et affichage du résultat
    char buffer[BUFFER_SIZE];
    ssize_t bytes_read;
    while ((bytes_read = read(sockfd, buffer, sizeof(buffer) - 1)) > 0) {
        buffer[bytes_read] = '\0';
        printf("%s", buffer);
    }
    if (bytes_read == -1) {
        perror("Erreur read");
    }

    // 4. Ménage : coupure de la connexion, fermeture du socket et libération mémoire
    shutdown(sockfd, SHUT_RDWR);
    close(sockfd);
    freeaddrinfo(res);

    return EXIT_SUCCESS;
}
