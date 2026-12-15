#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <termios.h> /* pour tcflush : vider les frappes tapées en avance */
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
    char messageServeur[LG_MESSAGE];
    char messageJeu[LG_MESSAGE];
    int nb;
    int ret;    // code retour de traitement_commande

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
    // AF_INET = Connexion Internet IPv4
    // SOCK_STREAM = Connexion TCP
    // 0 = Protocole par défaut pour le socket
    descripteurSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (descripteurSocket < 0) {
        perror("Erreur en création de la socket...");
        exit(-1);
    }
    printf("Socket créée! (%d)\n", descripteurSocket);

    // Remplissage de sockaddrDistant
    longueurAdresse = sizeof(sockaddrDistant);
    memset(&sockaddrDistant, 0x00, longueurAdresse);
    sockaddrDistant.sin_family = AF_INET;                // On précise que le l'addresse est en IPv4
    sockaddrDistant.sin_port = htons(port_dest);         // Le Port sur lequel le client va essayer de se connecter.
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
    placer_bateaux_aleatoire(&maPartie);
    afficher_deux_grilles(&maPartie);

    // Boucle principale de jeu
    while (1) {

        /*--------------------*/
        /* Commande du Joueur */
        /*--------------------*/

        // Saisie des arguments de la commande de tire par le joueur
        while (1) {
            printf("\nSur quelle case voulez-vous tirer ? (q pour quitter) : ");
            fflush(stdout);
            tcflush(STDIN_FILENO, TCIFLUSH); // ignore les touches tapées avant notre tour

            // Cas CTRL-D
            if( fgets(buffer, sizeof(buffer), stdin) == NULL ) {
                printf("Au revoir.\n");
                close(descripteurSocket);
                return 0;
            }

            // On retire le '\n' avant tout autre test
            buffer[strcspn(buffer, "\n")] = '\0';
            
            // Cas Saisie Vide (Appuyer sur Entrée par ex)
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

            // Formatage de la Commande, ici : clt_jeu_continue_XX
            snprintf(cmdJoueur, sizeof(cmdJoueur), "clt_%s_%s_%s", CAT_JEU, MSG_CONTINUE, buffer);
            printf( "Commande Envoyer au Jeu : %s\n", cmdJoueur );

            // Traitement de la commande par le jeu
            if( traitement_commande(buffer, messageJeu, &maPartie ) == CMD_OK ) {
                break; // Si la commande est valide, on sort de la boucle.
            }
            else {
                printf("Case Invalide, veuillez choisir une autre case. ( Erreur : %s )\n", messageJeu);
            }
        }

        // Envoi de la commande à l'adversaire
        nb = envoyer_message(descripteurSocket, cmdJoueur);
        if (nb <= 0) {
            fprintf(stderr, "La socket a été fermée par le serveur !\n");
            close(descripteurSocket);
            exit(-3);
        }
        printf("Commande envoyée : %s\n", cmdJoueur);


        /*-------------------------*/
        /* Réponse de l'Adversaire */
        /*-------------------------*/

        printf("En attente de la réponse de l'adversaire...\n");

        //attend 
        nb = recevoir_message(descripteurSocket, messageServeur, LG_MESSAGE);
        if (nb <= 0) {
            fprintf(stderr, "La socket a été fermée par l'adversaire !\n");
            close(descripteurSocket);
            exit(-5);
        }

        ret = traitement_commande(messageServeur, messageJeu, &maPartie);
        if(messageJeu[0] != '\0'){
            envoyer_message(descripteurSocket, messageJeu);
        }

        // L'adversaire annonce 1wins : mon tir a coulé son dernier bateau, j'ai gagné
        if (ret == CMD_QUITTER) {
            afficher_deux_grilles(&maPartie);
            printf("Victoire ! Fin de la partie, fermeture de la connexion.\n");
            close(descripteurSocket);
            return 0;
        }

        // Réception de la réponse de l'adversaire
        nb = recevoir_message(descripteurSocket, messageServeur, LG_MESSAGE);
        if (nb <= 0) {
            fprintf(stderr, "La socket a été fermée par le serveur !\n");
            close(descripteurSocket);
            exit(-5);
        }

        // La réponse de l'adversaire est traitée par le jeu
        ret = traitement_commande(messageServeur, messageJeu, &maPartie);

        // On renvoie la réponse produite (confirmation de son tir, erreur...), si elle existe
        if (messageJeu[0] != '\0') {
            envoyer_message(descripteurSocket, messageJeu);
            printf("Réponse transmise à l'adversaire : %s\n", messageJeu);
        }

        // Une fois la Réponse de l'adversaire traité, on affiche l'état du jeu
        afficher_deux_grilles(&maPartie);

        // Fin de partie (annonce de victoire) ou déconnexion de l'adversaire
        if (ret == CMD_QUITTER) {
            printf("Fin de la partie, fermeture de la connexion.\n");
            close(descripteurSocket);
            return 0;
        }

        /*--------------------------*/
        /* Commande de l'Adversaire */
        /*--------------------------*/


        // Fin de partie (annonce de victoire) ou déconnexion de l'adversaire
        if (ret == CMD_QUITTER) {
            printf("Fin de la partie, fermeture de la connexion.\n");
            close(descripteurSocket);
            return 0;
        }
    }

    close(descripteurSocket);
    return 0;
}
