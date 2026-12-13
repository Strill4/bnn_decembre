#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <ctype.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <string.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <time.h>
#include <signal.h>
#include "BNN_jeu_V1.h"

#define PORT 7500 //(ports >= 5000 réservés pour usage explicite)

// Le serveur incarne le joueur 2 : ses bateaux, ses tirs, sa flotte
Joueur serveur;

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

int main(void) {
    int socketEcoute;
    struct sockaddr_in pointDeRencontreLocal;
    socklen_t longueurAdresse;
    int socketDialogue;
    struct sockaddr_in pointDeRencontreDistant;
    char messageRecu[LG_MESSAGE];
    char messageEnvoi[LG_MESSAGE];
    Indice let_row, let_col;
    char caseTxt[4];
    int lus;
    int let_resultat;
    int let_vrai = 1;

    // Variables d'Entrer/Sortie    
    char buffer[LG_MESSAGE];
    char messageServeur[LG_MESSAGE];
    char messageJeu[LG_MESSAGE];
    int nb;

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

    // Boucle principale de jeu
    while (1) {
        // Saisie d'une case valide et libre par le joueur
        while (1) {
            printf("\nSur quelle case voulez-vous tirer ? (q pour quitter) : ");
            fflush(stdout);
            if (fgets(buffer, sizeof(buffer), stdin) == NULL || toupper(buffer[0]) == 'Q') {
                printf("Au revoir.\n");
                close(socketEcoute);
                return 0;
            }
            if (!text_vers_case(buffer, &let_row, &let_col)) {
                printf("Saisie invalide (colonnes A-J, lignes 1-10).\n");
                continue;
            }
            if (serveur.tirs[let_row][let_col] != EAU) {
                printf("Case déjà jouée.\n");
                continue;
            }
            break;
        }

        // La commande du joueur est traiter par le jeu
        traitement_commande(buffer, messageJeu, &serveur ); // Il faudrait trouver une façon pour traité la réponse envoyer par la logique de jeu
        afficher_deux_grilles(&serveur);

        // Envoi de la case au serveur
        case_vers_texte(let_row, let_col, caseTxt);
        nb = envoyer_message(socketEcoute, caseTxt);
        if (nb <= 0) {
            fprintf(stderr, "La socket a été fermée par le serveur !\n");
            close(socketEcoute);
            exit(-3);
        }
        printf("Case %s envoyée ! (%d octets)\n", caseTxt, nb);


        // Réception de la réponse du serveur
        nb = recevoir_message(socketEcoute, messageServeur, LG_MESSAGE);
        if (nb <= 0) {
            fprintf(stderr, "La socket a été fermée par le serveur !\n");
            close(socketEcoute);
            exit(-5);
        }

        // La commande de l'adversaire est traiter par le jeu
        traitement_commande(messageServeur, messageJeu , &serveur );
        afficher_deux_grilles(&serveur);
    
    }
    
    /* Ancienne Logique de la V0 voir un peut plus loins jsp
    // Boucle d'attente de connexion : un serveur ne quitte jamais
    while (1) {
        printf("Attente d'une demande de connexion (quitter avec Ctrl-C)\n\n");

        // accept() modifie longueurAdresse : remise à jour avant chaque appel
        longueurAdresse = sizeof(pointDeRencontreDistant);
        socketDialogue = accept(socketEcoute, (struct sockaddr *)&pointDeRencontreDistant, &longueurAdresse);
        if (socketDialogue < 0) {
            perror("accept");
            continue;
        }

        // Nouvelle partie : grilles propres et bateaux placés au hasard
        init_joueur(&serveur);
        placer_bateaux_aleatoire(&serveur);
        printf(" Situation du serveur en début de partie \n");
        afficher_deux_grilles(&serveur);

        // Le client peut commencer
        if (envoyer_message(socketDialogue, "start") <= 0) {
            perror("send start");
            close(socketDialogue);
            continue;
        }
        printf("Partie lancée, en attente du premier tir du client...\n\n");

        // Boucle de jeu : le client tire, le serveur répond avec "continue_<résultat>_<case>"
        while (1) {
            lus = recevoir_message(socketDialogue, messageRecu, LG_MESSAGE);
            if (lus <= 0) {
                fprintf(stderr, "Le client s'est déconnecté (%d), retour en attente...\n\n", lus);
                close(socketDialogue);
                break;
            }

            // Le client annonce que nos tirs ont coulé tous ses bateaux : victoire du serveur
            if (strcmp(messageRecu, MSG_J2_GAGNE) == 0) {
                printf("Le client abandonne : tous ses bateaux sont coulés. VICTOIRE du serveur !\n");
                close(socketDialogue);
                break;
            }

            //  1) Le tir du client sur NOS bateaux  
            if (!text_vers_case(messageRecu, &let_row, &let_col)) {
                printf("Message du client non reconnu : \"%s\"\n", messageRecu);
                // toujours répondre, sinon le client resterait bloqué sur son recv
                envoyer_message(socketDialogue, "srv_err_invalide");
                continue;
            }
            let_resultat = recevoir_tir(&serveur, let_row, let_col, NULL);
            printf("Le client a tiré en %s : %s\n", messageRecu, resultat_vers_texte(let_resultat));

            // Tous nos bateaux sont coulés : victoire du client, on l'annonce et on arrête
            if (tous_coules(&serveur)) {
                printf("Tous nos bateaux sont coulés : VICTOIRE du client !\n");
                afficher_deux_grilles(&serveur);
                envoyer_message(socketDialogue, MSG_J1_GAGNE);
                close(socketDialogue);
                break;
            }

            //  2) Le serveur riposte : "continue_<résultat>_<case>"
            choisir_case_aleatoire(serveur.tirs, &let_row, &let_col);
            case_vers_texte(let_row, let_col, caseTxt);
            snprintf(messageEnvoi, sizeof(messageEnvoi), "%s_%s_%s",
                     MSG_CONTINUE, resultat_vers_texte(let_resultat), caseTxt);
            printf("Le serveur répond \"%s\" et tire en %s\n", resultat_vers_texte(let_resultat), caseTxt);

            if (envoyer_message(socketDialogue, messageEnvoi) <= 0) {
                perror("send tour serveur");
                close(socketDialogue);
                break;
            }

            // Notre tir n'est résolu que quand le client l'applique et nous le confirmera
            // au prochain tour via son prochain message (cf. protocole) : on affiche l'état.
            afficher_deux_grilles(&serveur);
            printf("\n");
            fflush(stdout);
        }
    }
    */

    close(socketEcoute);
    return 0;
}