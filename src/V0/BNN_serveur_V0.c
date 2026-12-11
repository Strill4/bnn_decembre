#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <string.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <time.h>
#include <signal.h>
#include "BNN_jeu_V0.h"

#define PORT 7500 //(ports >= 5000 réservés pour usage explicite)

Plateau grilleTirer[TAILLE][TAILLE];

// Lit un message jusqu'au '\0' (renvoie le nb d'octets lus, 0 ou -1)
int recevoir_message(int let_sock, char *let_msg, int let_taille) {
    int let_i = 0;
    int let_lus;
    char let_c;

    while (1) {
        let_lus = recv(let_sock, &let_c, 1, 0);
        if (let_lus <= 0) {
            return let_lus;
        }
        if (let_c == '\0') {
            break;
        }
        if (let_i < let_taille - 1) {
            let_msg[let_i] = let_c;
            let_i++;
        }
    }
    let_msg[let_i] = '\0';
    return let_i + 1;
}

int main(void) {
    int socketEcoute;

    struct sockaddr_in pointDeRencontreLocal;
    socklen_t longueurAdresse;

    int socketDialogue;
    struct sockaddr_in pointDeRencontreDistant;
    char messageRecu[LG_MESSAGE];
    Indice let_row, let_col;
    char caseTxt[4];
    int ecrits, lus;
    int let_vrai = 1;

    // Évite que le serveur s'arrête si le client coupe la connexion
    signal(SIGPIPE, SIG_IGN);

    // Initialise le générateur aléatoire
    srand(time(NULL));

    // Crée un socket de communication
    socketEcoute = socket(AF_INET, SOCK_STREAM, 0);
    if (socketEcoute < 0) {
        perror("socket");
        exit(-1);
    }
    printf("Socket créée avec succès ! (%d)\n", socketEcoute);

    // Permet de réutiliser le port immédiatement après arrêt
    setsockopt(socketEcoute, SOL_SOCKET, SO_REUSEADDR, &let_vrai, sizeof(let_vrai));

    // Remplissage de sockaddr_in identifiant le point d'écoute local
    longueurAdresse = sizeof(pointDeRencontreLocal);
    memset(&pointDeRencontreLocal, 0x00, longueurAdresse);
    pointDeRencontreLocal.sin_family = PF_INET;
    pointDeRencontreLocal.sin_addr.s_addr = htonl(INADDR_ANY);
    pointDeRencontreLocal.sin_port = htons(PORT);

    // On demande l'attachement local de la socket
    if ((bind(socketEcoute, (struct sockaddr *)&pointDeRencontreLocal, longueurAdresse)) < 0) {
        perror("bind");
        exit(-2);
    }
    printf("Socket attachée avec succès !\n");

    // On fixe la taille de la file d'attente à 5
    if (listen(socketEcoute, 5) < 0) {
        perror("listen");
        exit(-3);
    }
    printf("Socket placée en écoute passive ...\n");

    // Boucle d'attente de connexion
    while (1) {
        printf("Attente d'une demande de connexion (quitter avec Ctrl-C)\n\n");

        longueurAdresse = sizeof(pointDeRencontreDistant);
        socketDialogue = accept(socketEcoute, (struct sockaddr *)&pointDeRencontreDistant, &longueurAdresse);
        if (socketDialogue < 0) {
            perror("accept");
            continue;
        }
        init_grille(grilleTirer);

        // Envoi du message "start" au client
        char buffer[] = "start";
        ecrits = send(socketDialogue, buffer, strlen(buffer) + 1, 0);
        if (ecrits < 0) {
            perror("send start");
            close(socketDialogue);
            continue;
        }
        printf("Message \"%s\" envoyé (%d octets)\n\n", buffer, ecrits);

        // Boucle de jeu avec le client
        while (1) {
            lus = recevoir_message(socketDialogue, messageRecu, LG_MESSAGE);
            if (lus <= 0) {
                fprintf(stderr, "Le client s'est déconnecté (%d), retour en attente...\n\n", lus);
                close(socketDialogue);
                break;
            }

            // Vérifie si la case reçue est valide
            if (!text_vers_case(messageRecu, &let_row, &let_col)) {
                printf("Message du client non reconnu : \"%s\"\n", messageRecu);
                continue;
            }

            // Refuse si la case est déjà jouée
            if (grilleTirer[let_row][let_col] != EAU) {
                printf("Case %s déjà jouée : refusée, le client doit rejouer.\n", messageRecu);
                ecrits = send(socketDialogue, MSG_DEJA_JOUEE, strlen(MSG_DEJA_JOUEE) + 1, 0);
                if (ecrits < 0) {
                    perror("send refus");
                    close(socketDialogue);
                    break;
                }
                continue;
            }

            // Coche la case du client
            case_vers_texte(let_row, let_col, caseTxt);
            printf("Le client a joué la case %s\n", caseTxt);
            if (cocher_case(grilleTirer, let_row, let_col, TIR_CLIENT)) {
                printf("Grille pleine : nouvelle grille.\n");
            }

            // Choisit une case au hasard pour le serveur et l'envoie
            choisir_case_aleatoire(grilleTirer, &let_row, &let_col);
            case_vers_texte(let_row, let_col, caseTxt);
            ecrits = send(socketDialogue, caseTxt, strlen(caseTxt) + 1, 0);
            if (ecrits < 0) {
                perror("send case serveur");
                close(socketDialogue);
                break;
            }
            printf("Le serveur a joué la case %s\n", caseTxt);
            if (cocher_case(grilleTirer, let_row, let_col, TIR_SERVEUR)) {
                printf("Grille pleine : nouvelle grille.\n");
            }
            afficher_grille(grilleTirer);
            printf("\n");
            fflush(stdout);
        }
    }

    close(socketEcoute);
    return 0;
}

// src/V0/BNN_serveur_V0.c src/V0/CMakeLists.txt src/V0/BNN_jeu_V0.h src/V0/BNN_jeu_V0.c src/V0/BNN_client_V0.c