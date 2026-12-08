#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h> /* pour htons et inet_aton */

typedef unsigned short int Plateau; 
typedef unsigned  short int Indice;

#define TAILLE  10
#define NB_BATEAUX 5

#define EAU -1
#define RATE -2
#define TOUCHE -3

#define LG_MESSAGE 256

#define EST_UN_BATEAU(var) ((var)<NB_BATEAUX)

Plateau grilleeTirer[TAILLE][TAILLE];

int main(int argc, char *argv[]){
	int socketDialogue;
	struct sockaddr_in sockaddrDistant;
	socklen_t longueurAdresse;

	char buffer[1000]; // buffer stockant le message
	int nb; /* nb d’octets écrits et lus */

	char ip_dest[16];
	int  port_dest;

	char messageRecu[LG_MESSAGE]; /* le message de la couche Application ! */

	// Pour pouvoir contacter le serveur, le client doit connaître son adresse IP et le port de comunication
	// Ces 2 informations sont passées sur la ligne de commande
	// Si le serveur et le client tournent sur la même machine alors l'IP locale fonctionne : 127.0.0.1
	// Le port d'écoute du serveur est 5000 dans cet exemple, donc en local utiliser la commande :
	// ./client_base_tcp 127.0.0.1 5000
	if (argc>1) { // si il y a au moins 2 arguments passés en ligne de commande, récupération ip et port
		strncpy(ip_dest,argv[1],16);
		sscanf(argv[2],"%d",&port_dest);
	}else{
		printf("USAGE : %s ip port\n",argv[0]);
		exit(-1);
	}

	// Crée un socket de communication
	socketDialogue = socket(AF_INET, SOCK_STREAM, 0);
	// Teste la valeur renvoyée par l’appel système socket()
	if(socketDialogue < 0){
		perror("Erreur en création de la socket..."); // Affiche le message d’erreur
		exit(-1); // On sort en indiquant un code erreur
	}
	printf("Socket créée! (%d)\n", socketDialogue);


	// Remplissage de sockaddrDistant (structure sockaddr_in identifiant la machine distante)
	// Obtient la longueur en octets de la structure sockaddr_in
	longueurAdresse = sizeof(sockaddrDistant);

	// Initialise à 0 la structure sockaddr_in
	// memset sert à faire une copie d'un octet n fois à partir d'une adresse mémoire donnée
	// ici l'octet 0 est recopié longueurAdresse fois à partir de l'adresse &sockaddrDistant
	memset(&sockaddrDistant, 0x00, longueurAdresse);

	// Renseigne la structure sockaddr_in avec les informations du serveur distant
	sockaddrDistant.sin_family = AF_INET;

	// On choisit le numéro de port d’écoute du serveur
	sockaddrDistant.sin_port = htons(port_dest);

	// On choisit l’adresse IPv4 du serveur
	inet_aton(ip_dest, &sockaddrDistant.sin_addr);

	// Débute la connexion vers le processus serveur distant
	int reponseConnexion = connect(socketDialogue, (struct sockaddr *)&sockaddrDistant,longueurAdresse)
	if(reponseConnexion == -1){
		perror("Erreur de connection avec le serveur distant...");
		close(socketDialogue);
		exit(-2); // On sort en indiquant un code erreur
	}
	printf("Connexion au serveur %s:%d réussie!\n",ip_dest,port_dest);

	while(reponseConnexion == 1){
		// On réception les données du client (cf. protocole)
		int lus = recv(socketDialogue, messageRecu, LG_MESSAGE*sizeof(char),0); // ici appel bloquant
		switch(lus){
			case -1 : /* une erreur ! */ 
				perror("read"); 
				close(socketDialogue); 
				exit(-5);
			case 0  : /* la socket est fermée */
				fprintf(stderr, "La socket a été fermée par le client !\n\n");
				close(socketDialogue);
				return 0;
			default:  /* réception de n octets */
				printf("Message reçu : %s (%d octets)\n\n", messageRecu, lus);
		}

		// On envoie la commande à interpréter au jeu
		
	}
	// On ferme la ressource avant de quitter
	close(socketDialogue);

	return 0;
}