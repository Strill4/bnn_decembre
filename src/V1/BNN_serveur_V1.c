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
    int let_vrai = 1;

    // Variables d'Entrer/Sortie
    char buffer[LG_MESSAGE];
    char messageServeur[LG_MESSAGE];
    char messageJeu[LG_MESSAGE];
    char cmdJoueur[LG_MESSAGE];
    int nb;
    int ret;    // code retour de traitement_commande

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

        while (1) {
            // Comme c'est le client qui joue en premier, le serveur attend sa première commande.
            nb = recevoir_message(socketDialogue, messageServeur, LG_MESSAGE);
            if (nb <= 0) {
                fprintf(stderr, "Le client s'est déconnecté, retour en attente...\n\n");
                close(socketDialogue);
                break;   // retour à la boucle d'acceptation
            }

            // La commande de l'adversaire est traitée par le jeu
            ret = traitement_commande(messageServeur, messageJeu, &serveur);

            // reponseJeu : soit un message d'information à afficher,
            // soit une commande du jeu à renvoyer au client (err_* / victoire)
            if (messageJeu[0] != '\0') {
                if (strncmp(messageJeu, "srv_", 4) == 0 || strncmp(messageJeu, "clt_", 4) == 0) {
                    envoyer_message(socketDialogue, messageJeu);
                    printf("Commande envoyée : %s\n", messageJeu);
                } else {
                    printf("%s\n", messageJeu);
                }
            }
            afficher_deux_grilles(&serveur);

            // Fin de partie (annonce de victoire envoyée) ou déconnexion du client
            if (ret == CMD_QUITTER) {
                close(socketDialogue);
                break;
            }

            // Saisie d'une case valide et libre par le joueur
            while (1) {
                printf("\nSur quelle case voulez-vous tirer ? (q pour quitter) : ");
                fflush(stdout);

                // Cas CTRL-D
                if( fgets(buffer, sizeof(buffer), stdin) == NULL ) {
                    printf("Au revoir.\n");
                    close(socketDialogue);
                    return 0;
                }

                // On retire le '\n' avant tout autre test
                buffer[strcspn(buffer, "\n")] = '\0';

                // Cas Saisie Vide (Appuyer sur Entrée par ex)
                if (buffer[0] == '\0') {
                    printf("Saisie vide, veuillez entrer une case (ex: B5).\n");
                    continue;
                }

                // Cas demande de sortie par 'q'
                if (toupper((unsigned char)buffer[0]) == 'Q' && buffer[1] == '\0') {
                    printf("Au revoir.\n");
                    close(socketDialogue);
                    return 0;
                }

                // Formatage de la Commande, ici : srv_jeu_continue_XX
                snprintf(cmdJoueur, sizeof(cmdJoueur), "srv_%s_%s_%s", CAT_JEU, MSG_CONTINUE, buffer);

                // Traitement de la commande par le jeu (valide le tir et coche la case)
                if( traitement_commande(buffer, messageJeu, &serveur ) == CMD_OK ) {
                    break; 
                }
                else {
                    printf("Case Invalide, veuillez choisir une autre case. ( Erreur : %s )\n", messageJeu);
                }
            }

            // Une fois la commande traité, on affiche la grille modifier
            afficher_deux_grilles(&serveur);

            // Envoi du tir du serveur au client
            nb = envoyer_message(socketDialogue, cmdJoueur);
            if (nb <= 0) {
                fprintf(stderr, "Le client s'est déconnecté, retour en attente...\n\n");
                close(socketDialogue);
                break;
            }
            printf("Commande envoyée : %s\n", cmdJoueur);
        }
    }

    /* Ancienne Logique de la V0 voir un peut plus loins jsp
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