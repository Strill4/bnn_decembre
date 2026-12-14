#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <ctype.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <time.h>
#include <signal.h>
#include "BNN_jeu_V2.h"

#define PORT 7500 //(ports >= 5000 réservés pour usage explicite)

// La copie mémoire des 2 joueurs : les grilles des 2 joueurs
Joueur joueurs[JOUEUR_2 + 1];

// La socket de dialogue de chaque joueur (-1 = place libre)
int sockets[JOUEUR_2 + 1];

// Dernier message envoyé à un joueur qui ne s'est pas encore manifesté depuis :
// retransmis automatiquement à sa reconnexion (partie en pause pendant la déconnexion)
char messageAttente[JOUEUR_2 + 1][LG_MESSAGE];

// Renvoie le numéro de l'adversaire d'un joueur
int adversaire_de(int let_num) {
    if (let_num == JOUEUR_1) {
        return JOUEUR_2;
    }
    return JOUEUR_1;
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

// Envoie un message à un joueur et trace l'échange sur la console du serveur
int envoyer_a_joueur(int let_num, char *let_msg) {
    int let_nb;

    printf("serveur -> joueur%d : %s\n", let_num, let_msg);
    let_nb = envoyer_message(sockets[let_num], let_msg);
    if (let_nb <= 0) {
        printf("envoi impossible vers joueur%d (connexion perdue)\n", let_num);
    }
    return let_nb;
}


// Accepte une connexion et l'installe sur la première place libre :
// le 1er client devient joueur1, le 2e joueur2 (les suivants sont refusés).
int accueillir_joueur(int socketEcoute) {
    struct sockaddr_in pointDeRencontreDistant;
    socklen_t longueurAdresse;
    int socketDialogue;
    int let_num;
    char annonce[LG_MESSAGE];

    while (1) {
        printf("Attente d'une connexion joueur (place libre : ");
        if (sockets[JOUEUR_1] == -1) {
            printf("joueur1");
        }
        if (sockets[JOUEUR_2] == -1) {
            printf("%sjoueur2", (sockets[JOUEUR_1] == -1) ? " et " : "");
        }
        printf(") ...\n");

        // accept() modifie longueurAdresse, remise à jour avant chaque appel
        longueurAdresse = sizeof(pointDeRencontreDistant);
        socketDialogue = accept(socketEcoute, (struct sockaddr *)&pointDeRencontreDistant, &longueurAdresse);
        if (socketDialogue < 0) {
            perror("accept");
            continue;
        }
        printf("Nouvelle connexion de %s:%d\n", inet_ntoa(pointDeRencontreDistant.sin_addr),
               ntohs(pointDeRencontreDistant.sin_port));

        // Attribution de la première place libre (joueur1 d'abord, puis joueur2)
        if (sockets[JOUEUR_1] == -1) {
            let_num = JOUEUR_1;
        } else if (sockets[JOUEUR_2] == -1) {
            let_num = JOUEUR_2;
        } else {
            // Les 2 joueurs sont déjà là : connexion refusée
            printf("Connexion refusée : les 2 joueurs sont déjà installés.\n");
            envoyer_message(socketDialogue, "srv_sys_quit");
            close(socketDialogue);
            continue;
        }

        sockets[let_num] = socketDialogue;
        printf("C'est %s : joueur%d\n", inet_ntoa(pointDeRencontreDistant.sin_addr), let_num);

        // Annonce du rôle : srv_sys_start_1 pour joueur1, srv_sys_start_2 pour joueur2
        snprintf(annonce, LG_MESSAGE, "srv_%s_%s_%s", CAT_SYS, CMD_START,
                 (let_num == JOUEUR_1) ? ARG_ROLE_J1 : ARG_ROLE_J2);
        if (envoyer_a_joueur(let_num, annonce) <= 0) {
            printf("joueur%d a coupé la connexion dès l'annonce du rôle.\n", let_num);
            close(socketDialogue);
            sockets[let_num] = -1;
            continue;
        }

        // émission du message resté sans écho avant la (re)connexion
        if (messageAttente[let_num][0] != '\0') {
            printf("joueur%d : re-émission du message resté en attente (%s)\n",
                   let_num, messageAttente[let_num]);
            envoyer_a_joueur(let_num, messageAttente[let_num]);
            messageAttente[let_num][0] = '\0';
        }

        return let_num;
    }
}

// pause à la déconnexion d'un joueur (socket fermée ou sys_quit reçu) :
// - les grilles des 2 joueurs RESTENT EN MÉMOIRE (partie en pause)
// - on attend une nouvelle connexion sur la place libérée (le joueur qui revient,
//   reannoncé sous son role, ou un nouveau joueur à cette place)
// - la boucle de jeu reprend ensuite avec le même état (même grilles, mêmes messages).
void gerer_deconnexion(int socketEcoute, int let_num) {
    int let_revenu;

    printf("\njoueur%d déconnecté.\n", let_num);
    printf("Les grilles des 2 joueurs restent en mémoire, la partie est en pause.\n");

    if (sockets[let_num] != -1) {
        close(sockets[let_num]);
        sockets[let_num] = -1;
    }

    // On attend le retour du joueur (ou un remplaçant) sur la place libérée
    let_revenu = accueillir_joueur(socketEcoute);
    printf("joueur%d de retour : la partie reprend où elle s'était arrêtée.\n", let_revenu);
}


// Reconnaît l'accusé d'initialisation d'un joueur : "<prefixe>_jeu_init"
// (la réponse que le jeu du client fabrique après avoir reçu srv_sys_start_N)
int est_init_de(int let_num, const char *let_msg) {
    char attendu[LG_MESSAGE];
    const char *let_prefixe;

    let_prefixe = prefixe_joueur(let_num);
    if (let_prefixe == NULL || let_msg == NULL) {
        return 0;
    }
    snprintf(attendu, LG_MESSAGE, "%s_%s_%s", let_prefixe, CAT_JEU, MSG_INIT);
    return strcmp(let_msg, attendu) == 0;
}

// Un tir a été validé : retient la case chez le tireur. Indispensable pour que la
// logique sache replacer un futur "coule" qui arriverait sans case.
void retenir_tir_tireur(int let_tireur, const char *let_msg) {
    char let_copie[LG_MESSAGE];
    char let_saisie[LG_MESSAGE];
    char let_reponse[LG_MESSAGE];
    char *let_morceaux[NB_MORCEAUX_MAX];
    int let_nb;
    Indice let_row, let_col;

    strncpy(let_copie, let_msg, LG_MESSAGE - 1);
    let_copie[LG_MESSAGE - 1] = '\0';
    let_nb = decouper_message(let_copie, let_morceaux, NB_MORCEAUX_MAX);
    if (let_nb >= 4 && strcmp(let_morceaux[2], MSG_CONTINUE) == 0
            && text_vers_case(let_morceaux[3], &let_row, &let_col)) {
        strcpy(let_saisie, let_morceaux[3]);
        traitement_commande(let_saisie, let_reponse, &joueurs[let_tireur]);
    }
}

// Dit si un message (ou la réponse calculée par la logique) annonce la fin de la partie :
// victoire 1wins / 2wins. CMD_QUITTER sans annonce = déconnexion volontaire (sys_quit).
int est_victoire(const char *let_msg, const char *let_reponse) {
    return strstr(let_msg, MSG_J1_GAGNE) != NULL || strstr(let_msg, MSG_J2_GAGNE) != NULL
        || (let_reponse[0] != '\0'
            && (strstr(let_reponse, MSG_J1_GAGNE) != NULL || strstr(let_reponse, MSG_J2_GAGNE) != NULL));
}

// Affiche la mémoire du serveur : la copie des grilles des 2 joueurs
void afficher_memoire(void) {
    printf("\nMémoire du serveur : grilles de joueur1 (vue des messages transités)\n");
    afficher_deux_grilles(&joueurs[JOUEUR_1]);
    printf("Mémoire du serveur : grilles de joueur2\n");
    afficher_deux_grilles(&joueurs[JOUEUR_2]);
}


int main(void) {
    // Variables du socket d'écoute
    int socketEcoute;
    struct sockaddr_in pointDeRencontreLocal;
    socklen_t longueurAdresse;
    int let_vrai = 1;

    // Variables d'Entrée/Sortie
    char message[LG_MESSAGE];        // message reçu du joueur
    char copie[LG_MESSAGE];          // copie pour traitement_commande (qui modifie le texte)
    char reponse[LG_MESSAGE];        // réponse calculée par la logique du jeu
    int nb;
    int ret;                         // code retour de traitement_commande
    int let_num;

    // Variables de jeu
    int joueurDestinataire;          // joueur au nom duquel la commande est traitée
    int fini;                        // 1 : la partie est terminée (victoire)

    // Variables du select (surveillance des 2 sockets joueurs)
    fd_set ensembleLecture;
    int maxSocket;

    // Les printf s'affichent ligne par ligne, même redirigés (utile pour les tests)
    setvbuf(stdout, NULL, _IOLBF, 0);

    // Évite que le serveur s'arrête si un client coupe la connexion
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
    printf("Socket placée en écoute passive sur le port %d ...\n", PORT);

    // Au démarrage, aucune place n'est occupée
    sockets[JOUEUR_1] = -1;
    sockets[JOUEUR_2] = -1;
    messageAttente[JOUEUR_1][0] = '\0';
    messageAttente[JOUEUR_2][0] = '\0';

    // Boucle de partie
    while (1) {

        // Nouvelle partie : remise à zéro de la mémoire
        init_joueur(&joueurs[JOUEUR_1]);
        init_joueur(&joueurs[JOUEUR_2]);
        messageAttente[JOUEUR_1][0] = '\0';
        messageAttente[JOUEUR_2][0] = '\0';
        printf("\n=== Nouvelle partie : les grilles des 2 joueurs sont remises à zéro ===\n");

        // Installation des 2 joueurs, l'un après l'autre
        while (sockets[JOUEUR_1] == -1 || sockets[JOUEUR_2] == -1) {
            accueillir_joueur(socketEcoute);
        }
        printf("\n>>> Les 2 joueurs sont installés. joueur1 commence la partie.\n");
        afficher_memoire();

        // Boucle de jeu : traitement des commandes des 2 joueurs, jusqu'à victoire
        fini = 0;
        while (!fini) {

            // Surveillance des 2 sockets : le premier joueur qui parle est servi
            FD_ZERO(&ensembleLecture);
            FD_SET(sockets[JOUEUR_1], &ensembleLecture);
            FD_SET(sockets[JOUEUR_2], &ensembleLecture);
            maxSocket = (sockets[JOUEUR_1] > sockets[JOUEUR_2]) ? sockets[JOUEUR_1] : sockets[JOUEUR_2];

            if (select(maxSocket + 1, &ensembleLecture, NULL, NULL, NULL) < 0) {
                perror("select");
                continue;
            }

            for (let_num = JOUEUR_1; let_num <= JOUEUR_2; let_num++) {
                if (!FD_ISSET(sockets[let_num], &ensembleLecture)) {
                    continue;
                }

                nb = recevoir_message(sockets[let_num], message, LG_MESSAGE);
                if (nb <= 0) {
                    // Déconnexion : grilles conservées, attente du retour du joueur
                    gerer_deconnexion(socketEcoute, let_num);
                    break;   // les sockets ont changé : nouvelle passe de select
                }
                printf("\njoueur%d -> serveur : %s\n", let_num, message);

                // Le joueur s'est manifesté : il a traité ce qu'on lui avait envoyé
                messageAttente[let_num][0] = '\0';

                // Accusé d'initialisation "<prefixe>_jeu_init" : pas de retransmission.
                // Le client vient d'(ré)initialiser sa grille : copie serveur remise à zéro.
                if (est_init_de(let_num, message)) {
                    printf("joueur%d a initialisé sa grille (%s).\n", let_num, message);
                    init_joueur(&joueurs[let_num]);
                    continue;
                }


                // Traitement de la commande par la logique du jeu
                joueurDestinataire = adversaire_de(let_num);
                strcpy(copie, message);
                ret = traitement_commande(copie, reponse, &joueurs[joueurDestinataire]);

                if (ret == CMD_OK) {
                    // Commande VALIDÉE : appliquée en mémoire et envoyée à l'autre joueur
                    retenir_tir_tireur(let_num, message);
                    printf("joueur%d : commande validée par le jeu, appliquée en mémoire.\n",
                           let_num);

                    strcpy(messageAttente[joueurDestinataire], message);
                    if (envoyer_a_joueur(joueurDestinataire, message) <= 0) {
                        // L'adversaire est parti : message conservé, retransmis à sa
                        // reconnexion (grilles conservées, partie en pause)
                        gerer_deconnexion(socketEcoute, joueurDestinataire);
                        break;   // les sockets ont changé : nouvelle passe de select
                    }
                    afficher_memoire();
                }
                else if (ret == CMD_INVALIDE) {
                    // Commande REFUSÉE par la logique du jeu : jamais retransmise.
                    printf("(!) commande de joueur%d refusée par le jeu (%s).\n",
                           let_num, reponse);
                    if (reponse[0] != '\0') {
                        envoyer_a_joueur(let_num, reponse);
                    }
                }
                else {
                    if (est_victoire(message, reponse)) {
                        // victoire, le message décisif part quand même chez l'adversaire
                        printf(">>> Fin de partie : victoire (%s).\n",
                               (reponse[0] != '\0') ? reponse : message);
                        envoyer_a_joueur(joueurDestinataire, message);
                        if (reponse[0] != '\0') {
                            envoyer_a_joueur(let_num, reponse);
                            envoyer_a_joueur(joueurDestinataire, reponse);
                        }
                        fini = 1;
                    } else {
                        gerer_deconnexion(socketEcoute, let_num);
                        break;
                    }
                }
            }
        }

        // Fin de partie : fermeture des 2 connexions, nouvelle partie
        for (let_num = JOUEUR_1; let_num <= JOUEUR_2; let_num++) {
            if (sockets[let_num] != -1) {
                close(sockets[let_num]);
                sockets[let_num] = -1;
            }
        }
        printf("\nPartie terminée, connexions fermées. Le serveur attend de nouveaux joueurs.\n");
    }

    close(socketEcoute);
    return 0;
}