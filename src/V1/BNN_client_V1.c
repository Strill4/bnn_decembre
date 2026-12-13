#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include "BNN_jeu_V1.h"

Joueur maPartie ;

// Envoie la chaîne complète avec son '\0'
int envoyer_message(int let_sock, char *let_msg) {
    int let_a_envoyer = strlen(let_msg) + 1;
    int let_envoyes = 0;
    int let_nb;

    while (let_envoyes < let_a_envoyer) {
        let_nb = send(let_sock, let_msg + let_envoyes, let_a_envoyer - let_envoyes, 0);
        if (let_nb <= 0) {
            return let_nb;
        }
        let_envoyes += let_nb;
    }
    return let_envoyes;
}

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

int main(int argc, char *argv[]) {
    // Variables du Socket
    int descripteurSocket;
    struct sockaddr_in sockaddrDistant;
    socklen_t longueurAdresse;

    // Variables d'Entrer/Sortie    
    char buffer[LG_MESSAGE];
    char messageServeur[LG_MESSAGE];
    char messageJeu[LG_MESSAGE];
    char caseTxt[4];
    int nb;
    Indice let_row, let_col;

    char ip_dest[16];
    int port_dest;

    // Récupération de l'IP et du port passés en arguments
    if (argc > 2) {
        strncpy(ip_dest, argv[1], 15);
        ip_dest[15] = '\0';
        sscanf(argv[2], "%d", &port_dest);
    } else {
        printf("USAGE : %s ip port\n", argv[0]);
        exit(-1);
    }

    // Crée un socket de communication
    descripteurSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (descripteurSocket < 0) {
        perror("Erreur en création de la socket...");
        exit(-1);
    }
    printf("Socket créée! (%d)\n", descripteurSocket);

    // Remplissage de sockaddrDistant
    longueurAdresse = sizeof(sockaddrDistant);
    memset(&sockaddrDistant, 0x00, longueurAdresse);
    sockaddrDistant.sin_family = AF_INET;
    sockaddrDistant.sin_port = htons(port_dest);
    if (inet_aton(ip_dest, &sockaddrDistant.sin_addr) == 0) {
        fprintf(stderr, "Adresse IP invalide : %s\n", ip_dest);
        close(descripteurSocket);
        exit(-1);
    }

    // Connexion au serveur
    if ((connect(descripteurSocket, (struct sockaddr *)&sockaddrDistant, longueurAdresse)) == -1) {
        perror("Erreur de connection avec le serveur distant...");
        close(descripteurSocket);
        exit(-2);
    }
    printf("Connexion au serveur %s:%d réussie!\n", ip_dest, port_dest);

    // Attente du message "start" du serveur
    nb = recevoir_message(descripteurSocket, messageServeur, LG_MESSAGE);
    if (nb <= 0) {
        fprintf(stderr, "La socket a été fermée par le serveur !\n");
        close(descripteurSocket);
        exit(-5);
    }
    if (strcmp(messageServeur, "start") != 0) {
        fprintf(stderr, "Message inattendu : %s\n", messageServeur);
        close(descripteurSocket);
        exit(-6);
    }

    // Initialisation et affichage de la grille vide
    printf("\nLa partie commence !\n\n");
    init_joueur(&maPartie);
    afficher_deux_grilles(&maPartie);

    // Boucle principale de jeu
    while (1) {
        // Saisie d'une case valide et libre par le joueur
        while (1) {
            printf("\nSur quelle case voulez-vous tirer ? (q pour quitter) : ");
            fflush(stdout);
            if (fgets(buffer, sizeof(buffer), stdin) == NULL || toupper(buffer[0]) == 'Q') {
                printf("Au revoir.\n");
                close(descripteurSocket);
                return 0;
            }
            if (!text_vers_case(buffer, &let_row, &let_col)) {
                printf("Saisie invalide (colonnes A-J, lignes 1-10).\n");
                continue;
            }
            if (maPartie.tirs[let_row][let_col] != EAU) {
                printf("Case déjà jouée.\n");
                continue;
            }
            break;
        }

        // La commande du joueur est traiter par le jeu
        traitement_commande(buffer, messageJeu, &maPartie ); // Il faudrait trouver une façon pour traité la réponse envoyer par la logique de jeu
        afficher_deux_grilles(&maPartie);

        // Envoi de la case au serveur
        case_vers_texte(let_row, let_col, caseTxt);
        nb = envoyer_message(descripteurSocket, caseTxt);
        if (nb <= 0) {
            fprintf(stderr, "La socket a été fermée par le serveur !\n");
            close(descripteurSocket);
            exit(-3);
        }
        printf("Case %s envoyée ! (%d octets)\n", caseTxt, nb);


        // Réception de la réponse du serveur
        nb = recevoir_message(descripteurSocket, messageServeur, LG_MESSAGE);
        if (nb <= 0) {
            fprintf(stderr, "La socket a été fermée par le serveur !\n");
            close(descripteurSocket);
            exit(-5);
        }

        // La commande de l'adversaire est traiter par le jeu
        traitement_commande(messageServeur, messageJeu , &maPartie );
        afficher_deux_grilles(&maPartie);

        /* Ancienne Logique de la V0
            // Si le serveur refuse la case (déjà jouée), on la marque et on rejoue
            if (strcmp(messageServeur, MSG_DEJA_JOUEE) == 0) {
                printf("Le serveur refuse la case %s (déjà jouée), rejouez.\n", caseTxt);
                grilleTirer[let_row][let_col] = TOUCHE;
                continue;
            }

            // Vérifie, affiche et coche la case jouée par le serveur
            if (!text_vers_case(messageServeur, &let_row, &let_col)) {
                printf("Message inattendu du serveur : \"%s\"\n", messageServeur);
                continue;
            }
            case_vers_texte(let_row, let_col, caseTxt);
            printf("\nLe serveur a joué la case %s\n", caseTxt);
            if (cocher_case(grilleTirer, let_row, let_col, TOUCHE)) {
                printf("Grille pleine : nouvelle grille.\n");
            }
            afficher_grille(grilleTirer);
        */
    }

    close(descripteurSocket);
    return 0;
}

