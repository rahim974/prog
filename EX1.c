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

    // 1. Déclaration et initialisation à zéro de la structure hints
    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));

    // 2. Déclaration du pointeur vers la liste chaînée des résultats
    struct addrinfo *res;

    // 3. Appel à getaddrinfo avec node = argv[1] et service = NULL
    int status = getaddrinfo(argv[1], NULL, &hints, &res);

    // 4. Vérification des erreurs éventuelles
    if (status != 0) {
        fprintf(stderr, "Erreur getaddrinfo : %s\n", gai_strerror(status));
        return EXIT_FAILURE;
    }

    // 5. Parcours de la liste chaînée res et affichage des champs demandés
    struct addrinfo *p;
    int i = 1;
    for (p = res; p != NULL; p = p->ai_next) {
        printf("Résultat %d -> ai_family: %d, ai_socktype: %d, ai_protocol: %d\n",
               i++, p->ai_family, p->ai_socktype, p->ai_protocol);
    }

    // Libération de la mémoire allouée par getaddrinfo
    freeaddrinfo(res);

    return EXIT_SUCCESS;
}
