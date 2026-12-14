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

/* Messages d'identification et d'initialisation envoyés par l'arbitre */
#define MSG_ID_1 "srv_sys_id_1"      // je suis joueur 1 : je commence
#define MSG_ID_2 "srv_sys_id_2"      // je suis joueur 2 : j'attends le tir de J1
#define PREFIX_INIT "srv_sys_init"   // suivi de _j1 ou _j2 : le client doit envoyer sa grille

Joueur maPartie;
int jeSuisJ1;                        // 1 si joueur 1, 0 si joueur 2
char monId[3];                       // "J1" ou "J2" : préfixe de MES commandes

// Construit le message d'initialisation : "J1_jeu_init_" suivi des 100 valeurs de ma grille
void construire_message_init(char *let_dest, size_t let_taille) {
    int let_r, let_c, let_len;

    let_len = snprintf(let_dest, let_taille, "%s_jeu_init_", monId);
    for (let_r = 0; let_r < TAILLE; let_r++) {
        for (let_c = 0; let_c < TAILLE; let_c++) {
            let_len += snprintf(let_dest + let_len, let_taille - let_len,
                                "%d ", maPartie.bateaux[let_r][let_c]);
        }
    }
}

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
    char messageRecu[LG_MESSAGE];
    int nb;
    int monTour;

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

    /* ---------------- 1) Identification : srv_sys_id_1 ou srv_sys_id_2 ---------------- */
    nb = recevoir_message(descripteurSocket, messageRecu, LG_MESSAGE);
    if (nb <= 0) {
        fprintf(stderr, "La socket a été fermée par le serveur !\n");
        close(descripteurSocket);
        exit(-5);
    }
    if (strcmp(messageRecu, MSG_ID_1) == 0) {
        jeSuisJ1 = 1;
        strcpy(monId, "j1");
        monTour = 1;
        printf("Vous êtes le JOUEUR 1 (vous commencez).\n");
    } else if (strcmp(messageRecu, MSG_ID_2) == 0) {
        jeSuisJ1 = 0;
        strcpy(monId, "j2");
        monTour = 0;
        printf("Vous êtes le JOUEUR 2 (le joueur 1 commence).\n");
    } else {
        fprintf(stderr, "Message d'identification inattendu : %s\n", messageRecu);
        close(descripteurSocket);
        exit(-6);
    }

    // Je place mes bateaux localement (pour l'affichage et pour l'envoi)
    init_joueur(&maPartie);
    placer_bateaux_aleatoire(&maPartie);

    /* ---------------- 2) Initialisation : srv_sys_init_jX -> j'envoie ma grille en brut ---------------- */
    nb = recevoir_message(descripteurSocket, messageRecu, LG_MESSAGE);
    if (nb <= 0) {
        fprintf(stderr, "La socket a été fermée par le serveur !\n");
        close(descripteurSocket);
        exit(-5);
    }
    if (strncmp(messageRecu, PREFIX_INIT, strlen(PREFIX_INIT)) != 0) {
        fprintf(stderr, "Message d'initialisation inattendu : %s\n", messageRecu);
        close(descripteurSocket);
        exit(-6);
    }
    construire_message_init(cmdJoueur, sizeof(cmdJoueur)); // "J1_jeu_init_5 5 5 ... "
    nb = envoyer_message(descripteurSocket, cmdJoueur);
    if (nb <= 0) {
        fprintf(stderr, "Échec de l'envoi de la grille !\n");
        close(descripteurSocket);
        exit(-3);
    }
    printf("Grille envoyée à l'arbitre (%d octets).\n", nb);

    /* ---------------- 3) Attente du lancement : srv_jeu_start ---------------- */
    nb = recevoir_message(descripteurSocket, messageRecu, LG_MESSAGE);
    if (nb <= 0) {
        fprintf(stderr, "La socket a été fermée par le serveur !\n");
        close(descripteurSocket);
        exit(-5);
    }
    if (strcmp(messageRecu, "srv_jeu_start") != 0) {
        fprintf(stderr, "Message de lancement inattendu : %s\n", messageRecu);
        close(descripteurSocket);
        exit(-6);
    }
    printf("La partie commence !\n\n");
    afficher_deux_grilles(&maPartie);

    /* ---------------- 4) Boucle de jeu : l'arbitre juge tout ---------------- */
    while (1) {

        if (monTour) {
            /* --------- Mon tir : J1_jeu_continue_B5 --------- */

            // Saisie d'une case valide
            while (1) {
                printf("\nSur quelle case voulez-vous tirer ? (q pour quitter) : ");
                fflush(stdout);
                tcflush(STDIN_FILENO, TCIFLUSH); // ignore les touches tapées avant notre tour

                if (fgets(buffer, sizeof(buffer), stdin) == NULL) {
                    printf("Au revoir.\n");
                    close(descripteurSocket);
                    return 0;
                }
                buffer[strcspn(buffer, "\n")] = '\0';

                if (buffer[0] == '\0') {
                    printf("Saisie vide, veuillez entrer une case.\n");
                    continue;
                }
                if (toupper((unsigned char)buffer[0]) == 'Q' && buffer[1] == '\0') {
                    printf("Au revoir.\n");
                    close(descripteurSocket);
                    return 0;
                }

                // Formatage : J1_jeu_continue_B5 (ou J2_...)
                snprintf(cmdJoueur, sizeof(cmdJoueur), "%s_jeu_continue_%s", monId, buffer);

                // Validation locale : format + case pas déjà tirée dans MA grille de tirs
                if (traitement_commande(buffer, messageRecu, &maPartie) == CMD_OK) {
                    break;
                }
                printf("Case Invalide, veuillez choisir une autre case. ( Erreur : %s )\n", messageRecu);
            }

            nb = envoyer_message(descripteurSocket, cmdJoueur);
            if (nb <= 0) {
                fprintf(stderr, "La socket a été fermée par le serveur !\n");
                close(descripteurSocket);
                exit(-3);
            }
            printf("Commande envoyée : %s\n", cmdJoueur);
            printf("En attente du résultat...\n");

            // L'arbitre juge et répond : srv_jeu_rate_<case> / srv_jeu_touche_<case> / srv_jeu_coule
            nb = recevoir_message(descripteurSocket, messageRecu, LG_MESSAGE);
            if (nb <= 0) {
                fprintf(stderr, "La socket a été fermée par le serveur !\n");
                close(descripteurSocket);
                exit(-5);
            }
            if (strncmp(messageRecu, "srv_jeu_", 8) == 0) {
                int let_res = texte_vers_resultat(messageRecu + 8);
                // la case de mon dernier tir est dans le message (ex: srv_jeu_touche_B5)
                Indice let_row, let_col;
                char *let_case = messageRecu + 8 + strlen(resultat_vers_texte(let_res)) + 1;
                if (text_vers_case(let_case, &let_row, &let_col)) {
                    noter_tir(&maPartie, let_row, let_col, let_res);
                }
                printf("Résultat de mon tir : %s\n", resultat_vers_texte(let_res));
            }

        } else {
            /* --------- Tir de l'adversaire relayé par l'arbitre : srv_jeu_continue_<case> --------- */

            printf("En attente du tir de l'adversaire...\n");
            nb = recevoir_message(descripteurSocket, messageRecu, LG_MESSAGE);
            if (nb <= 0) {
                fprintf(stderr, "La socket a été fermée par le serveur !\n");
                close(descripteurSocket);
                exit(-5);
            }

            if (strncmp(messageRecu, "srv_jeu_continue_", 17) == 0) {
                char *let_case = messageRecu + 17;
                Indice let_row, let_col;
                if (text_vers_case(let_case, &let_row, &let_col)) {
                    // Mise à jour LOCALE pour l'affichage (l'arbitre, lui, juge vraiment)
                    recevoir_tir(&maPartie, let_row, let_col, NULL);
                    printf("L'adversaire a tiré en %s\n", let_case);
                }
            } else if (strcmp(messageRecu, "srv_jeu_1wins") == 0) {
                printf(">>> %s\n", jeSuisJ1 ? "VICTOIRE ! Le joueur 2 est à court de bateaux." :
                                              "DEFAITE... Le joueur 1 a coulé tous vos bateaux.");
                close(descripteurSocket);
                return 0;
            } else if (strcmp(messageRecu, "srv_jeu_2wins") == 0) {
                printf(">>> %s\n", !jeSuisJ1 ? "VICTOIRE ! Le joueur 1 est à court de bateaux." :
                                              "DEFAITE... Le joueur 2 a coulé tous vos bateaux.");
                close(descripteurSocket);
                return 0;
            } else {
                printf("Message inattendu : %s\n", messageRecu);
            }
        }

        // État du jeu après ce demi-tour
        afficher_deux_grilles(&maPartie);

        // Le tour passe à l'autre joueur
        monTour = !monTour;
    }

    close(descripteurSocket);
    return 0;
}
