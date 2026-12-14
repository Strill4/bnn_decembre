#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <termios.h> /* pour tcflush : vider les frappes tapées en avance */
#include "BNN_jeu_V2.h"

/* Messages d'attribution du rôle envoyés par l'arbitre (V2) */
#define MSG_ID_1 "srv_sys_id_1"   // je suis joueur 1 : préfixe clt_, je commence
#define MSG_ID_2 "srv_sys_id_2"   // je suis joueur 2 : préfixe srv_, j'attends le tir de J1

Joueur maPartie;

const char *monPrefixe;   // "clt" pour J1, "srv" pour J2 : préfixe de MES commandes
const char *prefixeAdv;   // préfixe des commandes de l'adversaire ("srv" pour J1, "clt" pour J2)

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
    char cmdJoueur[LG_MESSAGE];
    char messageAdversaire[LG_MESSAGE];
    char messageJeu[LG_MESSAGE];
    int nb;
    int ret;      // code retour de traitement_commande
    int monTour;  // 1 quand c'est à moi de tirer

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

    // Connexion au serveur (l'arbitre)
    if ((connect(descripteurSocket, (struct sockaddr *)&sockaddrDistant, longueurAdresse)) == -1) {
        perror("Erreur de connection avec le serveur distant...");
        close(descripteurSocket);
        exit(-2);
    }
    printf("Connexion au serveur %s:%d réussie!\n", ip_dest, port_dest);

    /* --------- Attribution du rôle par l'arbitre : srv_sys_id_1 ou srv_sys_id_2 --------- */
    nb = recevoir_message(descripteurSocket, messageAdversaire, LG_MESSAGE);
    if (nb <= 0) {
        fprintf(stderr, "La socket a été fermée par le serveur !\n");
        close(descripteurSocket);
        exit(-5);
    }
    if (strcmp(messageAdversaire, MSG_ID_1) == 0) {
        monPrefixe = "clt";   // joueur 1 : je parle avec le préfixe clt_ (comme en V1)
        prefixeAdv = "srv";
        monTour = 1;          // le joueur 1 commence
        printf("Vous êtes le JOUEUR 1 (vous commencez).\n");
    } else if (strcmp(messageAdversaire, MSG_ID_2) == 0) {
        monPrefixe = "srv";   // joueur 2 : je parle avec le préfixe srv_
        prefixeAdv = "clt";
        monTour = 0;          // le joueur 2 attend le tir du joueur 1
        printf("Vous êtes le JOUEUR 2 (le joueur 1 commence).\n");
    } else {
        fprintf(stderr, "Message d'identification inattendu : %s\n", messageAdversaire);
        close(descripteurSocket);
        exit(-6);
    }

    // Initialisation et affichage de ma flotte
    printf("\nLa partie commence !\n\n");
    init_joueur(&maPartie);
    placer_bateaux_aleatoire(&maPartie);
    afficher_deux_grilles(&maPartie);

    // Boucle principale de jeu : monTour alterne à chaque cycle
    while (1) {

        if (monTour) {
            /*-------------------*/
            /* Mon tour : je tire */
            /*-------------------*/

            // Saisie d'une case valide par le joueur
            while (1) {
                printf("\nSur quelle case voulez-vous tirer ? (q pour quitter) : ");
                fflush(stdout);
                tcflush(STDIN_FILENO, TCIFLUSH); // ignore les touches tapées avant notre tour

                // Cas CTRL-D
                if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
                    printf("Au revoir.\n");
                    close(descripteurSocket);
                    return 0;
                }

                // On retire le '\n' avant tout autre test
                buffer[strcspn(buffer, "\n")] = '\0';

                // Cas Saisie Vide
                if (buffer[0] == '\0') {
                    printf("Saisie vide, veuillez entrer une case.\n");
                    continue;
                }

                // Cas demande de sortie par 'q'
                if (toupper((unsigned char)buffer[0]) == 'Q' && buffer[1] == '\0') {
                    printf("Au revoir.\n");
                    close(descripteurSocket);
                    return 0;
                }

                // Formatage de ma commande avec MON préfixe : p.ex. clt_jeu_continue_B5
                snprintf(cmdJoueur, sizeof(cmdJoueur), "%s_%s_%s_%s",
                         monPrefixe, CAT_JEU, MSG_CONTINUE, buffer);
                printf("Commande Envoyer au Jeu : %s\n", cmdJoueur);

                // Validation locale de la case (grille de tirs + format)
                if (traitement_commande(buffer, messageJeu, &maPartie) == CMD_OK) {
                    break;
                }
                printf("Case Invalide, veuillez choisir une autre case. ( Erreur : %s )\n", messageJeu);
            }

            // Envoi de mon tir à l'arbitre (qui le transmet à l'adversaire)
            nb = envoyer_message(descripteurSocket, cmdJoueur);
            if (nb <= 0) {
                fprintf(stderr, "La socket a été fermée par le serveur !\n");
                close(descripteurSocket);
                exit(-3);
            }
            printf("Commande envoyée : %s\n", cmdJoueur);
            printf("En attente de la réponse de l'adversaire...\n");

            // Réponse de l'adversaire : rate/touche/coule sur MON tir
            nb = recevoir_message(descripteurSocket, messageAdversaire, LG_MESSAGE);
            if (nb <= 0) {
                fprintf(stderr, "La socket a été fermée par l'adversaire !\n");
                close(descripteurSocket);
                exit(-5);
            }
            ret = traitement_commande(messageAdversaire, messageJeu, &maPartie);
            if (messageJeu[0] != '\0') {
                envoyer_message(descripteurSocket, messageJeu);
            }

        } else {
            /*--------------------------*/
            /* Tour de l'adversaire     */
            /*--------------------------*/

            printf("En attente du tir de l'adversaire...\n");
            nb = recevoir_message(descripteurSocket, messageAdversaire, LG_MESSAGE);
            if (nb <= 0) {
                fprintf(stderr, "La socket a été fermée par l'adversaire !\n");
                close(descripteurSocket);
                exit(-5);
            }

            // Son tir est appliqué sur MES bateaux, la confirmation est produite
            ret = traitement_commande(messageAdversaire, messageJeu, &maPartie);
            if (messageJeu[0] != '\0') {
                envoyer_message(descripteurSocket, messageJeu);
                printf("Réponse transmise à l'adversaire : %s\n", messageJeu);
            }
        }

        // État du jeu après ce demi-tour
        afficher_deux_grilles(&maPartie);

        // Fin de partie : victoire annoncée par l'un des deux joueurs
        if (ret == CMD_QUITTER) {
            printf("Fin de la partie, fermeture de la connexion.\n");
            close(descripteurSocket);
            return 0;
        }

        // C'est maintenant le tour de l'autre joueur
        monTour = !monTour;
    }

    close(descripteurSocket);
    return 0;
}
