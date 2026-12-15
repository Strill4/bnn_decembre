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
#include <termios.h> /* pour tcflush : vider les frappes tapées en avance */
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
    int let_a_envoyer = strlen(let_msg) + 1; // La taille de notre message a envoyer
    int let_envoyes = 0; // le nombre de lettre qu'on a envoyer a client
    int let_nb; // réponse de la commande send

    while (let_envoyes < let_a_envoyer) {

        // let_sock = le socket du client, ici toujours socketDialogue
        // let_msg+let_envoyes = la position dans notre buffer let_msg qu'on envoyer
        // let_a_envoyer-let_envoyes = le nombre de caractère qui reste à envoyer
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
    int quitter = 0; // demandé par l'opérateur du serveur ('q' ou fin de stdin)

    // Évite que le serveur s'arrête si le client coupe la connexion
    signal(SIGPIPE, SIG_IGN);

    // Initialise le générateur aléatoire
    srand(time(NULL));

    // Crée un socket de communication
    // AF_INET = Connexion Internet IPv4
    // SOCK_STREAM = Connexion TCP
    // 0 = Protocole par défaut pour le socket
    socketEcoute = socket(AF_INET, SOCK_STREAM, 0);
    if (socketEcoute < 0) {
        perror("socket");
        exit(-1);
    }
    printf("Socket créée avec succès ! (%d)\n", socketEcoute);

    // Permet de réutiliser le port immédiatement après arrêt
    // socketEcoute = le socket qu'on a créer précédement
    // SOL_SOCKET = Option général liée au socket
    // SO_REUSEADDR = Option qui indique qu'on veut réutiliser le même port
    setsockopt(socketEcoute, SOL_SOCKET, SO_REUSEADDR, &let_vrai, sizeof(let_vrai));

    // Remplissage de sockaddr_in identifiant le point d'écoute local
    longueurAdresse = sizeof(pointDeRencontreLocal);

    // On initialise les valeurs du point de Rencotre local avec des 0
    // Ce point de rencontre étant l'addresse que l'on va utiliser
    memset(&pointDeRencontreLocal, 0x00, longueurAdresse);
    pointDeRencontreLocal.sin_family = PF_INET;                // On précise que le l'addresse est en IPv4
    pointDeRencontreLocal.sin_addr.s_addr = htonl(INADDR_ANY); // Le serveur accepte toute les connexions peut import d'ou elle arrive.
    pointDeRencontreLocal.sin_port = htons(PORT);              // Le Port que le serveur va utiliser.

    // On demande l'attachement local de la socket
    if ((bind(socketEcoute, (struct sockaddr *)&pointDeRencontreLocal, longueurAdresse)) < 0) {
        perror("bind");
        exit(-2);
    }
    printf("Socket attachée avec succès !\n");

    // On fixe la taille de la file d'attente à 5
    // càd que jusqu'à 5 client peuvent attendre une connexion du serveur.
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

        // On initialise socketDialogue, c'est grâce à cette variable qu'on identifie notre interlocuteur.
        // socketEcoute = Le socket de notre Serveur
        // pointDeRencontreDistant = On précise sur quel addresse on accept la connexion
        // longueurAdresse = la longueur de l'adresse IPv4 entré en paramètre précédent
        socketDialogue = accept(socketEcoute, (struct sockaddr *)&pointDeRencontreDistant, &longueurAdresse);
        if (socketDialogue < 0) {
            perror("accept");
            continue;
        }

        // Nouvelle partie : grilles propres et bateaux placés au hasard
        init_joueur(&serveur); // On initialise le jeu du serveur
        placer_bateaux_aleatoire(&serveur);
        printf(" Situation du serveur en début de partie \n");
        afficher_deux_grilles(&serveur);

        // Le client peut commencer car on envoie la commande start.
        if (envoyer_message(socketDialogue, "start") <= 0) {
            perror("send start");
            close(socketDialogue);
            continue;
        }
        printf("Partie lancée, en attente du premier tir du client...\n\n");

        // Boucle principale de jeu
        while (1) {
            /*--------------------------*/
            /* Commande de l'Adversaire */
            /*--------------------------*/

            // Réception de la commande de l'adversaire
            nb = recevoir_message(socketDialogue, messageServeur, LG_MESSAGE);
            if (nb <= 0) {
                fprintf(stderr, "Le client s'est déconnecté, retour en attente...\n");
                close(socketDialogue);
                break; // sortie de la boucle de JEU : retour au accept() pour un nouveau client
            }

            // La commande de l'adversaire est traitée par le jeu
            ret = traitement_commande(messageServeur, messageJeu, &serveur);

            // On envoie notre Réponse à sa commande à l'adversaire
            if(messageJeu[0] != '\0'){
                envoyer_message(socketDialogue, messageJeu); 
        
                printf("Réponse transmis à l'adversaire : %s\n", messageJeu);
            }
            // Une fois la Commande de l'adversaire traité, on affiche l'état du jeu
            afficher_deux_grilles(&serveur);

            // Fin de partie (annonce de victoire) ou déconnexion de l'adversaire
            if (ret == CMD_QUITTER) {
                printf("Fin de la partie, fermeture de la connexion.\n");
                close(socketDialogue);
                break;
            }

            // Le serveur ne riposte que si le tir du client était VALIDE
        
            if (ret == CMD_OK && messageJeu[0] != '\0') {

            /*--------------------*/
            /* Commande du Joueur */
            /*--------------------*/

            while (1) {
                printf("\nSur quelle case voulez-vous tirer ? (q pour quitter) : ");
                fflush(stdout);
                tcflush(STDIN_FILENO, TCIFLUSH); // ignore les touches tapées avant notre tour

                // Cas CTRL-D
                if( fgets(buffer, sizeof(buffer), stdin) == NULL ) {
                    printf("Fin de saisie, abandon de la partie avec ce client.\n");
                    quitter = 1;
                    break;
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
                    printf("Abandon de la partie avec ce client.\n");
                    quitter = 1;
                    break;
                }

                // Formatage de la Commande, ici : clt_jeu_continue_XX
                snprintf(cmdJoueur, sizeof(cmdJoueur), "srv_%s_%s_%s", CAT_JEU, MSG_CONTINUE, buffer);

                // Traitement de la commande par le jeu
                if( traitement_commande(buffer, messageJeu, &serveur ) == CMD_OK ) {
                    break; // Si la commande est valide, on sort de la boucle.
                }
                else {
                    printf("Case Invalide, veuillez choisir une autre case. ( Erreur : %s )\n", messageJeu);
                }
            }

            // Si l'opérateur a tapé 'q' (ou fin de stdin) : on abandonne CE client,
            // le serveur reste en vie et retourne attendre le suivant
            if (quitter) {
                close(socketDialogue);
                break;
            }

            // Envoi de la commande à l'adversaire
            nb = envoyer_message(socketDialogue, cmdJoueur);
            if (nb <= 0) {
                fprintf(stderr, "La socket a été fermée par le serveur !\n");
                close(socketDialogue);
                exit(-3);
            }
            printf("Commande envoyée : %s\n", cmdJoueur);


            /*-------------------------*/
            /* Réponse de l'Adversaire */
            /*-------------------------*/
           
            // Réception de la réponse de l'adversaire
            nb = recevoir_message(socketDialogue, messageServeur, LG_MESSAGE);
            if (nb <= 0) {
                fprintf(stderr, "Le client s'est déconnecté, retour en attente...\n");
                close(socketDialogue);
                break; // sortie de la boucle de JEU : retour au accept()
            }

            // La réponse de l'adversaire est traitée par le jeu
            ret = traitement_commande(messageServeur, messageJeu, &serveur);
            if(messageJeu[0] != '\0'){
                envoyer_message(socketDialogue, messageJeu);
            }

            // Une fois la Réponse de l'adversaire traité, on affiche l'état du jeu
            afficher_deux_grilles(&serveur);

            printf("En attente de la réponse de l'adversaire...\n");


            // Fin de partie (annonce de victoire) ou déconnexion de l'adversaire
            if (ret == CMD_QUITTER) {
                printf("Fin de la partie, fermeture de la connexion.\n");
                close(socketDialogue);
                break;
            }
            }
        }
    }

    close(socketEcoute);
    return 0;
}