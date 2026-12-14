#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "BNN_jeu_V2.h"

// Flotte de départ (tableau de l'énoncé), recopiée dans chaque joueur
static const Bateau FLOTTE_DEBUT[NB_BATEAUX] = {
	{"Porte-avions", 5, 0},
	{"Croiseur", 4, 0},
	{"Contre-torpilleur", 3, 0},
	{"Sous-marin", 3, 0},
	{"Torpilleur", 2, 0}
};

// Traitement de commande
/*
 * Paramètres
 * commande   : la commande à traiter, au format du README :
 *              [srv|clt]_[sys|jeu]_[nom]_[arguments]
 *              ou la saisie locale du joueur (la case seule, ex "B5")
 * reponseJeu : rempli par la fonction :                                          NE RENVOIE PAS DES STRINGS POUR DE L'AFFICHAGE, UNIQUEMENT DES COMMANDES
 *              Es le message post-traitement va renvoyer les commandes.
 *              ces commandes vont ensuite être utiliser comme réponse entre les joueurs.
 *              Exemple, si toute la flotte d'un joueur est coulé, renvoie un message de victoire (srv_jeu_1wins)
 *
 * 
 * joueur     : pointeur vers les informations du joueur à modifier, dans le cas du serveur, c'est l'emmeteur, dans le cas du client, c'est lui-même.
 *
 * Prend une commande et appelle les autres fonctions de la logique du jeu
 * selon la commande. Adaptation de trad_commande (V0, écrite par Charlie)
 * au format V1 :
 * la commande est modifiée en place par decouper_message
 * (les '_' y sont remplacés par des '\0').
 *
 * Retourne
 * CMD_OK       ( 0) : commande valide et traitée
 * CMD_INVALIDE (-1) : commande refusée
 * CMD_QUITTER  ( 1) : fin de partie ou déconnexion : l'appelant doit fermer
 *                     la connexion (après avoir envoyé reponseJeu si celui-ci
 *                     est une commande du jeu, ex "srv_jeu_1wins")
 */
int traitement_commande( char commande[LG_MESSAGE], char reponseJeu[LG_MESSAGE], Joueur *joueur ) {
	char *let_morceaux[NB_MORCEAUX_MAX];
	const char *let_origine;   // préfixe de l'émetteur de la commande ("srv"/"clt"/"j1"/"j2")
	const char *let_moi = "srv";  // mon préfixe : l'inverse de celui de l'émetteur (valeur par défaut tant qu'on ne le connaît pas)
	int let_nb;
	Indice let_row, let_col;

	// On initialise la réponse pour être vide.
	reponseJeu[0] = '\0';

	// Message vide : cf. README srv_sys_err_message-vide
	if (commande == NULL || commande[0] == '\0') {
		snprintf(reponseJeu, LG_MESSAGE, "%s_%s_%s_%s", let_moi, CAT_SYS, CMD_ERREUR, ERR_CMD_VIDE);
		return CMD_INVALIDE;
	}
	if (joueur == NULL) {
		snprintf(reponseJeu, LG_MESSAGE, "%s_%s_%s_%s", let_moi, CAT_SYS, CMD_ERREUR, ERR_JR_NULL);
		return CMD_INVALIDE;
	}

	// Découpe "srv_jeu_continue_B5" en "srv", "jeu", "continue", "B5"
	let_nb = decouper_message(commande, let_morceaux, NB_MORCEAUX_MAX);

	// Saisie locale : la case seule ("B5"). Le client et le serveur appellent la
	// fonction comme ça pour valider leur tir AVANT de l'envoyer à l'adversaire.
	if (let_nb == 1) {
		if (!text_vers_case(let_morceaux[0], &let_row, &let_col)) {
			snprintf(reponseJeu, LG_MESSAGE, "%s_%s_%s_%s", let_moi, CAT_JEU, CMD_ERREUR, ERR_TIRE);
			return CMD_INVALIDE;
		}
		if (joueur->tirs[let_row][let_col] != EAU) {
			snprintf(reponseJeu, LG_MESSAGE, "%s_%s_%s_%s", let_moi, CAT_JEU, CMD_ERREUR, MSG_DEJA_JOUEE);
			return CMD_INVALIDE;
		}
		// Tir validé : on retient la case pour noter le résultat qui reviendra
		joueur->dernier_tir_row = let_row;
		joueur->dernier_tir_col = let_col;
		return CMD_OK;
	}

	// Définition de qui est l'origine et l'émeteur.
	// L'émetteur est mon adversaire : mon préfixe est l'inverse du sien
	let_origine = let_morceaux[0];
	
	// Si l'emetteur des un clt on ne peut que être un serveur.
	if( strcmp(let_origine, "clt") == 0 ) {
		let_moi = "srv" ;
	}

	// Dans le cas où l'emetteur est j1 ou j2 on ne peut que être un serveur.
	if( strcmp(let_origine, ID_J1) == 0 || strcmp(let_origine, ID_J2) == 0 ) {
		let_moi = "srv" ;
	}

	// Si l'origine est un srv on peut être sois j1, sois j2, soit clt. 
	if( strcmp(let_origine, "srv") == 0 ){
		if( joueur->numJoueur == 1 ){
			let_moi = ID_J1 ;
		} else if ( joueur->numJoueur == 2 ){
			let_moi = ID_J2 ;
		} else {
			let_moi = "clt" ;
		}
	}
	
	// On vérifie si on a récuperer une commande incomplète.
	if (let_nb < 3) {
		snprintf(reponseJeu, LG_MESSAGE, "%s_%s_%s_%s", let_moi, CAT_SYS, CMD_ERREUR, ERR_CMD_INCP);
		return CMD_INVALIDE;
	}

	// Cas de mauvais Formatage
	if ( strcmp(let_origine, "srv")   != 0 && strcmp(let_origine, "clt") != 0 && 
         strcmp(let_origine, "ID_J1") != 0 && strcmp(let_origine, ID_J2) != 0 ) {
		snprintf(reponseJeu, LG_MESSAGE, "%s_%s_%s_%s", let_moi, CAT_SYS, CMD_ERREUR, ERR_CMD_INCO);
		return CMD_INVALIDE;
	}

	// Cas Commandes système    
	if (strcmp(let_morceaux[1], CAT_SYS) == 0) {
		return exec_cmd_system( joueur, let_morceaux, let_nb, let_moi, reponseJeu );
	}

	// Cas Commandes de jeu     
	if (strcmp(let_morceaux[1], CAT_JEU) == 0) {
		return exec_cmd_jeu( joueur, let_morceaux, let_nb, let_moi, let_origine , reponseJeu );
	}

	// Si n'est rentré dans aucun cas, alors la commande est incorrectement formaté.
	snprintf(reponseJeu, LG_MESSAGE, "%s_%s_%s_%s", let_moi, CAT_SYS, CMD_ERREUR, ERR_CMD_INCO);
	return CMD_INVALIDE;
}

int exec_cmd_system( Joueur *joueur, char *let_morceaux[NB_MORCEAUX_MAX], int let_nb , const char *let_moi , char reponseJeu[LG_MESSAGE] ){
	(void)let_nb;   // pas encore utilisé (évite l'avertissement du compilateur)

	// Cas Start
	if (strcmp(let_morceaux[2], CMD_START) == 0) {
		// Réponse au début de la partie, renvoie la commande d'initialisation.
		snprintf(reponseJeu, LG_MESSAGE, "%s_%s_%s", let_moi, CAT_JEU, MSG_INIT );
		return CMD_OK;
	}

	// Cas Quit
	if (strcmp(let_morceaux[2], CMD_QUIT) == 0) {
		// Déconnexion d'un joueur, on ne renvoie rien.
		return CMD_QUITTER;
	}

	// Cas id
	if( strcmp(let_morceaux[2], CMD_ID) == 0 ) {
		// On détermine celon la réponse du serveur si on est j1 ou j2
		if( strcmp(let_morceaux[3], ID_J1) == 0 ) {
			joueur->numJoueur = 1;
		} else {
			joueur->numJoueur = 2;
		}

		// Une fois qu'on sait si on est j1 ou j2, on peut envoyer la commande d'initialisation
		// on modifie alors reponseJeu pour être jX_jeu_init_[1 argument par case du plateau des bateau]
		demarrer_jeu( joueur, let_moi , reponseJeu );
		return CMD_OK;
	}
	
	// Cas d'Erreur Système
	if (strcmp(let_morceaux[2], CMD_ERREUR) == 0) {
		// A FAIRE PLUS TARD : GESTION DES TRAITEMENT D'ERREUR SYSTEME
		return CMD_INVALIDE;
	}

	snprintf(reponseJeu, LG_MESSAGE, "%s_%s_%s_%s", let_moi, CAT_SYS, CMD_ERREUR, ERR_CMD_INCO );
	return CMD_INVALIDE;
}

int exec_cmd_jeu( Joueur *joueur, char *let_morceaux[NB_MORCEAUX_MAX], int let_nb, const char *let_moi, const char *let_origine, char reponseJeu[LG_MESSAGE] ) {
	char let_case[8];
	Indice let_row, let_col;
	unsigned short int let_num;
	int let_res;

	// Cas continue_<case> : l'adversaire essaye de tirer sur mes bateaux
	if( strcmp(let_morceaux[2], MSG_CONTINUE ) == 0) {
		// A Noté que le texte est mis en case ci-dessous
		if( let_nb < 4 || !text_vers_case(let_morceaux[3], &let_row, &let_col) ) {
			// cf. README : srv_jeu_err_tire-invalide
			snprintf(reponseJeu, LG_MESSAGE, "%s_%s_%s_%s", let_moi, CAT_JEU, CMD_ERREUR, ERR_TIRE);
			return CMD_INVALIDE;
		}
		if (joueur->bateaux[let_row][let_col] == RATE || joueur->bateaux[let_row][let_col] == TOUCHE) {
			// cf. README : srv_jeu_err_deja-jouee
			snprintf(reponseJeu, LG_MESSAGE, "%s_%s_%s_%s", let_moi, CAT_JEU, CMD_ERREUR, MSG_DEJA_JOUEE);
			return CMD_INVALIDE;
		}
		
		// On applique le tir adverse sur MES bateaux
		let_res = recevoir_tir(joueur, let_row, let_col, &let_num);

		// Ceci va être le message de réponse à une commande de de tire.
		if( let_res == COULE ) { // Cas Coulé : jeu_coule
			snprintf(reponseJeu, LG_MESSAGE, "%s_%s_%s", let_moi, CAT_JEU, MSG_COULE );
		} else if( let_res == TOUCHE ) { // Cas Touché : jeu_touche_XX 
			snprintf(reponseJeu, LG_MESSAGE, "%s_%s_%s_%s", let_moi, CAT_JEU, MSG_TOUCHE, let_morceaux[3]);
		} else { // Cas Raté : jeu_rate_XX
			snprintf(reponseJeu, LG_MESSAGE, "%s_%s_%s_%s", let_moi, CAT_JEU, MSG_RATE, let_morceaux[3]);
		}
		
		// Tous mes bateaux sont coulés : c'est l'émetteur du tir qui gagne
		if( tous_coules(joueur) ) {
			printf("Tous vos bateaux sont coulés...\n");
			// cf. README : 1wins = victoire client, 2wins = victoire serveur.
			// C'est le perdant qui annonce la victoire
			snprintf( reponseJeu, LG_MESSAGE, "%s_%s_%s", let_moi, CAT_JEU, 
			          (strcmp(let_origine, "clt") == 0) ? MSG_J1_GAGNE : MSG_J2_GAGNE );
			return CMD_QUITTER;   // le perdant envoie l'annonce puis ferme
		}

		return CMD_OK; // sans ce return, la suite écrasait la réponse touche/rate/coule
	}

	// touche_<case> : réponse de l'adversaire à MON tir
	// On met à jour MA grille de tirs avec le vrai résultat.
	if (strcmp(let_morceaux[2], MSG_TOUCHE) == 0 || strcmp(let_morceaux[2], MSG_RATE) == 0) {
		// A Noté que le texte est mis en case ci-dessous
		if (let_nb < 4 || !text_vers_case(let_morceaux[3], &let_row, &let_col)) {
			// cf. README : srv_jeu_err_tire-invalide
			snprintf(reponseJeu, LG_MESSAGE, "%s_%s_%s_%s", let_moi, CAT_JEU, CMD_ERREUR, ERR_TIRE);
			return CMD_INVALIDE;
		}

		if (strcmp(let_morceaux[2], MSG_TOUCHE) == 0) {
			joueur->tirs[let_row][let_col] = TOUCHE;
			// Ici Aucune Réponse
		} else {
			joueur->tirs[let_row][let_col] = RATE;
			// Ici Aucune Réponse
		}

		return CMD_OK;
	}
	
	// coule : mon tir a coulé un bateau adverse (srv_jeu_coule)
	if (strcmp(let_morceaux[2], MSG_COULE) == 0) {
		if (let_nb >= 4) {
			if (!text_vers_case(let_morceaux[3], &let_row, &let_col)) {
				snprintf(reponseJeu, LG_MESSAGE, "%s_%s_%s_%s", let_moi, CAT_JEU, CMD_ERREUR, ERR_TIRE);
				return CMD_INVALIDE;
			}
		} else if (joueur->dernier_tir_row != AUCUNE_CASE) {
			let_row = joueur->dernier_tir_row;
			let_col = joueur->dernier_tir_col;
		} else {
			snprintf(reponseJeu, LG_MESSAGE, "%s_%s_%s_%s", let_moi, CAT_JEU, CMD_ERREUR, ERR_TIRE);
			return CMD_INVALIDE;
		}
		
		joueur->tirs[let_row][let_col] = TOUCHE;
		joueur->coules_adversaire++;
		case_vers_texte(let_row, let_col, let_case);
		
		// Tous les bateaux adverses sont coulés : j'ai gagné
		if (joueur->coules_adversaire >= NB_BATEAUX) {
			printf("VICTOIRE ! Tous les bateaux adverses sont coulés !\n");
			
			snprintf(reponseJeu, LG_MESSAGE,  "%s_%s_%s", let_moi, CAT_JEU, (strcmp(let_origine, "clt") == 0) ? MSG_J1_GAGNE : MSG_J2_GAGNE  );
			return CMD_QUITTER;
		}
		
		printf("Tir en %s : COULÉ ! (%d/%d bateaux adverses)\n", let_case, joueur->coules_adversaire, NB_BATEAUX);
		return CMD_OK;
	}

	// init : réinitialisation de ma partie (nouvelle partie)
	/* Pas utiliser dans  la V2
l	if (strcmp(let_morceaux[2], MSG_INIT) == 0) {
		init_joueur(joueur);
		placer_bateaux_aleatoire(joueur);
		// Pas de réponse à cette commande.
		return CMD_OK;
	}
	*/
	
	// 1wins / 2wins : l'adversaire annonce la fin de la partie.
	if (strcmp(let_morceaux[2], MSG_J1_GAGNE) == 0 || strcmp(let_morceaux[2], MSG_J2_GAGNE) == 0) {
		return CMD_QUITTER;
	}
	
	// err_<raison> : la logique interne a trouver une erreur.
	if (strcmp(let_morceaux[2], CMD_ERREUR) == 0) {
		// En cas d'erreur pour l'instant on ne fait rien fonctionnellement
		// sois il faudrait recommancé toute la partie
		// sois implémenté un système de retour en arrière. a voir.
		return CMD_INVALIDE;
	}

	snprintf(reponseJeu, LG_MESSAGE, "commande de jeu inconnue : %s", let_morceaux[2]);
	return CMD_INVALIDE;
}

// Met toutes les cases de la grille à EAU
void init_grille(Plateau let_g[TAILLE][TAILLE]) {
	Indice let_i, let_j;

	for (let_i = 0; let_i < TAILLE; let_i++) {
		for (let_j = 0; let_j < TAILLE; let_j++) {
			let_g[let_i][let_j] = EAU;
		}
	}
}

// Affiche la grille avec les lettres en haut et les numéros à gauche
void afficher_grille(Plateau let_g[TAILLE][TAILLE]) {
	Indice let_i, let_j;
	char let_c;

	printf("    ");
	for (let_j = 0; let_j < TAILLE; let_j++) {
		printf("%c ", 'A' + let_j);
	}
	printf("\n");

	for (let_i = 0; let_i < TAILLE; let_i++) {
		printf("%2d  ", let_i + 1);
		for (let_j = 0; let_j < TAILLE; let_j++) {
			if (EST_UN_BATEAU(let_g[let_i][let_j])) {
				let_c = '#';
			} else if (let_g[let_i][let_j] == RATE) {
				let_c = 'o';
			} else if (let_g[let_i][let_j] == TOUCHE) {
				let_c = 'X';
			} else {
				let_c = '.';
			}
			printf("%c ", let_c);
		}
		printf("\n");
	}
	printf("  . eau   # bateau   o raté   X touché\n");
}

// Convertit une saisie ("B5", "j10") en indices ligne et colonne (renvoie 1 si valide, 0 sinon)
int text_vers_case(char *let_txt, Indice *let_row, Indice *let_col) {
	char let_char;
	int let_num, let_nb_chiffres;

	if (let_txt == NULL) {
		return 0;
	}

	// Ignore les espaces au début
	while (isspace((unsigned char)*let_txt)) {
		let_txt++;
	}

	// Vérifie la lettre de colonne (A à J)
	let_char = (char)toupper((unsigned char)*let_txt);
	if (let_char < 'A' || let_char >= 'A' + TAILLE) {
		return 0;
	}
	let_txt++;

	if (!isdigit((unsigned char)*let_txt)) {
		return 0;
	}

	// Lit le numéro de ligne (1 ou 2 chiffres)
	let_num = 0;
	let_nb_chiffres = 0;
	while (isdigit((unsigned char)*let_txt)) {
		let_num = let_num * 10 + (*let_txt - '0');
		let_txt++;
		let_nb_chiffres++;
		if (let_nb_chiffres > 2) {
			return 0;
		}
	}

	// Vérifie qu'il ne reste rien d'autre après les espaces/retour à la ligne
	while (isspace((unsigned char)*let_txt)) {
		let_txt++;
	}
	if (*let_txt != '\0' || let_num < 1 || let_num > TAILLE) {
		return 0;
	}

	*let_row = (Indice)(let_num - 1);
	*let_col = (Indice)(let_char - 'A');
	return 1;
}

// Convertit des indices ligne et colonne en texte ("B5")
void case_vers_texte(Indice let_row, Indice let_col, char *let_txt) {
	sprintf(let_txt, "%c%d", 'A' + let_col, let_row + 1);
}

// Renvoie 1 s'il reste au moins une case libre, 0 sinon
int reste_case_libre(Plateau let_g[TAILLE][TAILLE]) {
	Indice let_i, let_j;

	for (let_i = 0; let_i < TAILLE; let_i++) {
		for (let_j = 0; let_j < TAILLE; let_j++) {
			if (let_g[let_i][let_j] == EAU) {
				return 1;
			}
		}
	}
	return 0;
}

// Choisit une case libre au hasard parmi celles disponibles
void choisir_case_aleatoire(Plateau let_g[TAILLE][TAILLE], Indice *let_row, Indice *let_col) {
	unsigned short int let_libres[TAILLE * TAILLE];
	unsigned short int let_nb, let_k;
	Indice let_i, let_j;

	// Stocke les indices des cases encore libres (une case = ligne * 10 + colonne)
	let_nb = 0;
	for (let_i = 0; let_i < TAILLE; let_i++) {
		for (let_j = 0; let_j < TAILLE; let_j++) {
			if (let_g[let_i][let_j] == EAU) {
				let_libres[let_nb] = (unsigned short int)(let_i * TAILLE + let_j);
				let_nb++;
			}
		}
	}

	if (let_nb == 0) {
		*let_row = AUCUNE_CASE;
		*let_col = AUCUNE_CASE;
		return;
	}

	// Tire une case au sort et retrouve sa ligne et sa colonne
	let_k = let_libres[rand() % let_nb];
	*let_row = (Indice)(let_k / TAILLE);
	*let_col = (Indice)(let_k % TAILLE);
}

// Vide les 2 grilles du joueur et remet sa flotte à zéro
void init_joueur(Joueur *let_j) {
	unsigned short int let_b;

	init_grille(let_j->bateaux);
	init_grille(let_j->tirs);
	for (let_b = 0; let_b < NB_BATEAUX; let_b++) {
		let_j->flotte[let_b] = FLOTTE_DEBUT[let_b];
	}
	let_j->dernier_tir_row = AUCUNE_CASE;
	let_j->dernier_tir_col = AUCUNE_CASE;
	let_j->coules_adversaire = 0;
}

// Renvoie 1 si le bateau tient dans la grille sans chevaucher un autre (horizontal : la colonne avance, vertical : la ligne avance)
int peut_placer(Plateau let_g[TAILLE][TAILLE], Indice let_row, Indice let_col, unsigned short int let_taille, int let_horiz) {
	unsigned short int let_k, let_l, let_c;

	for (let_k = 0; let_k < let_taille; let_k++) {
		let_l = (unsigned short int)(let_row + (let_horiz ? 0 : let_k));
		let_c = (unsigned short int)(let_col + (let_horiz ? let_k : 0));
		// Sort de la grille ou case déjà occupée
		if (let_l >= TAILLE || let_c >= TAILLE || let_g[let_l][let_c] != EAU) {
			return 0;
		}
	}
	return 1;
}

// Écrit le numéro du bateau dans chacune de ses cases
void poser_bateau(Plateau let_g[TAILLE][TAILLE], unsigned short int let_num, unsigned short int let_taille, Indice let_row, Indice let_col, int let_horiz) {
	unsigned short int let_k, let_l, let_c;

	for (let_k = 0; let_k < let_taille; let_k++) {
		let_l = (unsigned short int)(let_row + (let_horiz ? 0 : let_k));
		let_c = (unsigned short int)(let_col + (let_horiz ? let_k : 0));
		let_g[let_l][let_c] = let_num;
	}
}

// Place les 5 bateaux au hasard (on recommence tant que la place n'est pas libre)
void placer_bateaux_aleatoire(Joueur *let_j) {
	unsigned short int let_b;
	Indice let_row, let_col;
	int let_horiz;

	for (let_b = 0; let_b < NB_BATEAUX; let_b++) {
		do {
			let_row = (Indice)(rand() % TAILLE);
			let_col = (Indice)(rand() % TAILLE);
			let_horiz = rand() % 2;
		} while (!peut_placer(let_j->bateaux, let_row, let_col, let_j->flotte[let_b].taille, let_horiz));
		poser_bateau(let_j->bateaux, let_b, let_j->flotte[let_b].taille, let_row, let_col, let_horiz);
	}
}

// Bonus : le joueur place ses bateaux au clavier (case de départ + H ou V)
void placer_bateaux_manuel(Joueur *let_j) {
	char let_saisie[LG_MESSAGE];
	unsigned short int let_b;
	Indice let_row, let_col;
	int let_horiz;
	char let_d;

	for (let_b = 0; let_b < NB_BATEAUX; let_b++) {
		while (1) {
			printf("\n");
			afficher_grille(let_j->bateaux);
			printf("%s (%d cases) - case de départ (ex. B3) : ", let_j->flotte[let_b].nom, let_j->flotte[let_b].taille);
			fflush(stdout);
			if (fgets(let_saisie, sizeof let_saisie, stdin) == NULL) {
				exit(0);
			}
			if (!text_vers_case(let_saisie, &let_row, &let_col)) {
				printf("Case invalide.\n");
				continue;
			}

			printf("Direction : H (vers la droite) ou V (vers le bas) : ");
			fflush(stdout);
			if (fgets(let_saisie, sizeof let_saisie, stdin) == NULL) {
				exit(0);
			}
			let_d = (char)toupper((unsigned char)let_saisie[0]);
			if (let_d != 'H' && let_d != 'V') {
				printf("Direction invalide.\n");
				continue;
			}
			let_horiz = (let_d == 'H');

			if (!peut_placer(let_j->bateaux, let_row, let_col, let_j->flotte[let_b].taille, let_horiz)) {
				printf("Impossible : le bateau sort de la grille ou en chevauche un autre.\n");
				continue;
			}
			poser_bateau(let_j->bateaux, let_b, let_j->flotte[let_b].taille, let_row, let_col, let_horiz);
			break;
		}
	}
	printf("\n");
	afficher_grille(let_j->bateaux);
}

// L'adversaire tire sur mes bateaux : la case contient le numéro du bateau, on sait donc tout de suite lequel est touché
int recevoir_tir(Joueur *let_j, Indice let_row, Indice let_col, unsigned short int *let_num) {
	Plateau let_v;
	Bateau *let_bat;

	// Garde-fous testés AVANT toute lecture dans la grille
	// (en V1 WIP, la 1re lecture de bateaux[row][col] se faisait avant les tests)
	if (let_num != NULL) {
		*let_num = AUCUN_BATEAU;
	}
	if (let_j == NULL)
	{
	  return ERR_PARAM;
	}
	if (let_row >= TAILLE || let_col >=TAILLE)
	{
	  return ERR_HORS_GRILLE;
	}
	let_v = let_j->bateaux[let_row][let_col];


	// Un bateau intact est là
	if (EST_UN_BATEAU(let_v)) {
		let_bat = &let_j->flotte[let_v];
		let_j->bateaux[let_row][let_col] = TOUCHE;
		let_bat->touches++;
		if (let_num != NULL) {
			*let_num = let_v;
		}
		// Coulé si toutes ses cases sont touchées
		if (let_bat->touches == let_bat->taille) {
			return COULE;
		}
		return TOUCHE;
	}

	// Case déjà touchée : on ne recompte pas
	if (let_v == TOUCHE) {
		return TOUCHE;
	}

	let_j->bateaux[let_row][let_col] = RATE;
	return A_L_EAU;
}

// Note le résultat de mon tir dans ma grille de tirs (coulé = touché)
void noter_tir(Joueur *let_j, Indice let_row, Indice let_col, int let_resultat) {
	if (let_resultat == A_L_EAU) {
		let_j->tirs[let_row][let_col] = RATE;
	} else {
		let_j->tirs[let_row][let_col] = TOUCHE;
	}
}

// Renvoie 1 si tous mes bateaux sont coulés, 0 sinon
int tous_coules(const Joueur *let_j) {
	unsigned short int let_b;

	for (let_b = 0; let_b < NB_BATEAUX; let_b++) {
		if (let_j->flotte[let_b].touches < let_j->flotte[let_b].taille) {
			return 0;
		}
	}
	return 1;
}

// Affiche mes 2 grilles côte à côte : pour chaque ligne, la ligne des bateaux puis la ligne des tirs
void afficher_deux_grilles(Joueur *let_j) {
	Indice let_i, let_j2;
	Plateau let_g;
	char let_c;
	int let_grille;

	printf("        MES BATEAUX                   MES TIRS\n");

	// Les lettres, une fois au-dessus de chaque grille
	for (let_grille = 0; let_grille < 2; let_grille++) {
		printf("    ");
		for (let_j2 = 0; let_j2 < TAILLE; let_j2++) {
			printf("%c ", 'A' + let_j2);
		}
		printf("      ");
	}
	printf("\n");

	for (let_i = 0; let_i < TAILLE; let_i++) {
		// let_grille = 0 : ligne de mes bateaux, let_grille = 1 : ligne de mes tirs
		for (let_grille = 0; let_grille < 2; let_grille++) {
			printf("%2d  ", let_i + 1);
			for (let_j2 = 0; let_j2 < TAILLE; let_j2++) {
				if (let_grille == 0) {
					let_g = let_j->bateaux[let_i][let_j2];
				} else {
					let_g = let_j->tirs[let_i][let_j2];
				}
				if (EST_UN_BATEAU(let_g)) {
					let_c = '#';
				} else if (let_g == RATE) {
					let_c = 'o';
				} else if (let_g == TOUCHE) {
					let_c = 'X';
				} else {
					let_c = '.';
				}
				printf("%c ", let_c);
			}
			printf("      ");
		}
		printf("\n");
	}
	printf("  . eau   # bateau   o raté   X touché\n");
}

// Convertit un résultat en texte pour les messages
const char *resultat_vers_texte(int let_resultat) {
	if (let_resultat == COULE) {
		return "coule";
	}
	if (let_resultat == TOUCHE) {
		return "touche";
	}
	return "rate";
}

// Convertit un texte de message en résultat (0 si inconnu)
int texte_vers_resultat(const char *let_txt) {
	if (let_txt == NULL) {
		return 0;
	}
	if (strcmp(let_txt, "rate") == 0) {
		return A_L_EAU;
	}
	if (strcmp(let_txt, "touche") == 0) {
		return TOUCHE;
	}
	if (strcmp(let_txt, "coule") == 0) {
		return COULE;
	}
	return 0;
}

// Découpe "continue_touche_H3" en "continue", "touche", "H3" : chaque '_' devient '\0' et on garde un pointeur sur le début de chaque morceau
int decouper_message(char *let_msg, char *let_morceaux[], int let_max) {
	int let_nb;

	if (let_msg == NULL || let_max <= 0) {
		return 0;
	}

	// Le premier morceau commence au début du message
	let_nb = 0;
	let_morceaux[let_nb] = let_msg;
	let_nb++;

	while (*let_msg != '\0' && let_nb < let_max) {
		if (*let_msg == '_') {
			*let_msg = '\0';
			let_morceaux[let_nb] = let_msg + 1;
			let_nb++;
		}
		let_msg++;
	}
	return let_nb;
}

//----------------------------------------------CE QUI CHANGE EN V2 ------------------------------------------------------------------------------------

// Après un sys_id_jX, on commence la partie avec cette commande. Elle initialise le tableau du joueur
// et prépare la commande pour initialiser le tableau du serveur
void demarrer_jeu( Joueur *joueur, const char *let_moi , char reponseJeu[LG_MESSAGE] ){
	// On remplis les deux tableau d'eau
	init_joueur( joueur );

	// Puis on place les bateau aléatoirement
 	placer_bateaux_aleatoire( joueur );

	// Après le tableau initialiser, on créer la réponse du client à envoyer au serveur
	creer_cmd_init( joueur, let_moi , reponseJeu );
}

// Créer Commande Init
/*
 * Paramètre :
 *    joueur : la partie du joueur auquel on transforme le tableau en commande init
 *    reponseJeu : la commande qui va être renvoyer par le joueur
 */ 
void creer_cmd_init(Joueur *joueur, const char *let_id, char reponseJeu[LG_MESSAGE]) {
    int let_r, let_c, let_len;

	// Le prefixe de l'identite joueur + les valeurs de la grille
	let_len = snprintf(reponseJeu, LG_MESSAGE, "%s_jeu_init_", let_id);
    for (let_r = 0; let_r < TAILLE; let_r++) {
        for (let_c = 0; let_c < TAILLE; let_c++) {
            let_len += sprintf(reponseJeu + let_len, "%d ",
                               joueur->bateaux[let_r][let_c]);
        }
    }
	// Le dernier espace sert de separateur, on le remplace par la fin de chaine
	if (let_len > 0) reponseJeu[let_len - 1] = '\0';
}

void init_jeu_srv( Joueur *joueur, char *let_morceaux[] , char reponseJeu[LG_MESSAGE] ){
	const char *let_moi;	//préfixe des réponses
	char *let_placement;	//groupe courant
	char *let_suivant;		//le groupe suivant
	char let_case[8];		//la case sans la direction (ex: B10)
	char let_d;  			//direction verticale ou horizontale
	size_t let_longueur;
	unsigned short int let_b, let_taille;
	Indice let_row, let_col;
	int let_horiz;

	reponseJeu[0] = '\0';
	
    if (joueur == NULL || let_morceaux == NULL || let_morceaux[0] == NULL) {
        snprintf(reponseJeu, LG_MESSAGE, "srv_%s_%s_%s", CAT_SYS, CMD_ERREUR, ERR_JR_NULL);
        return;
    }

	let_moi = (strcmp(let_morceaux[0],"srv") == 0) ? "clt" : "srv";
	if (let_morceaux[3] == NULL || let_morceaux[3][0] == '\0') {
		snprintf(reponseJeu, LG_MESSAGE, "%s_%s_%s_%s", let_moi, CAT_SYS, CMD_ERREUR, ERR_CMD_INCP);
		return;
	}

	// grille propre avant de construire
	init_joueur(joueur);

	let_placement = let_morceaux[3];
	for (let_b = 0; let_b < NB_BATEAUX; let_b++){
		if (let_placement == NULL){
			init_joueur(joueur);
			snprintf(reponseJeu, LG_MESSAGE, "%s_%s_%s_%s", let_moi, CAT_JEU, CMD_ERREUR, ERR_PLACEMENT);
			return;
		}
		
		// On isole le groupe courant : le '_' qui suit devient '\0'
        let_suivant = strchr(let_placement, '_');
        if (let_suivant != NULL) {
           *let_suivant = '\0';
        }

        // un groupe = la case ("B10") puis la direction (H ou V)
        let_longueur = strlen(let_placement);
        if (let_longueur < 3 || let_longueur - 1 >= sizeof let_case) {
            init_joueur(joueur); // On remplis d'abord le tableau des bateaux d'eau
            snprintf(reponseJeu, LG_MESSAGE, "%s_%s_%s_%s", let_moi, CAT_JEU, CMD_ERREUR, ERR_PLACEMENT);
            return;
		}

		let_d = (char)toupper((unsigned char)let_placement[let_longueur - 1]);
		if (let_d != 'H' && let_d != 'V'){
			init_joueur(joueur);
			snprintf(reponseJeu, LG_MESSAGE, "%s_%s_%s_%s", let_moi, CAT_JEU, CMD_ERREUR, ERR_PLACEMENT);
			return;
		}
		let_horiz = (let_d == 'H');

		// case seule, en ligne-colonne
		strncpy(let_case, let_placement, let_longueur -1) ;
		let_case[let_longueur -1] = '\0';
		if (!text_vers_case(let_case, &let_row, &let_col)){
			init_joueur(joueur);
			snprintf(reponseJeu, LG_MESSAGE, "%s_%s_%s_%s", let_moi, CAT_JEU, CMD_ERREUR, ERR_PLACEMENT);
			return;
		}

		// le bateau doit tenir sans chevaucher
		let_taille = joueur->flotte[let_b].taille;
		if(!peut_placer(joueur->bateaux, let_row, let_col, let_taille, let_horiz)){
			init_joueur(joueur);
			snprintf(reponseJeu, LG_MESSAGE, "%s_%s_%s_%s", let_moi, CAT_JEU, CMD_ERREUR, ERR_PLACEMENT);
			return;
		}
		poser_bateau(joueur->bateaux, let_b, let_taille, let_row, let_col, let_horiz);

		let_placement = (let_suivant != NULL) ? let_suivant + 1 : NULL;
	}

	// Trop de placements : il reste quelque chose après les 5 bateaux
    if (let_placement != NULL && let_placement[0] != '\0') {
        init_joueur(joueur);
        snprintf(reponseJeu, LG_MESSAGE, "%s_%s_%s_%s", let_moi, CAT_JEU, CMD_ERREUR, ERR_PLACEMENT);
        return;
    }
    // Grille construite côté serveur
    snprintf(reponseJeu, LG_MESSAGE, "srv_%s_%s", CAT_SYS, CMD_START);
}

/*
// Lit l'annonce de rôle de l'arbitre : "srv_sys_start_1" -> JOUEUR_1, "srv_sys_start_2" -> JOUEUR_2, sinon 0
// On va pas l'utiliser, désolé Selim...
int role_depuis_start(const char *let_msg) {
	char let_copie[LG_MESSAGE];
	char *let_morceaux[NB_MORCEAUX_MAX];
	int let_nb;

	if (let_msg == NULL) {
		return 0;
	}
	// decouper_message modifie le texte : on travaille sur une copie
	strncpy(let_copie, let_msg, LG_MESSAGE - 1);
	let_copie[LG_MESSAGE - 1] = '\0';

	let_nb = decouper_message(let_copie, let_morceaux, NB_MORCEAUX_MAX);
	if (let_nb != 4 || strcmp(let_morceaux[1], CAT_SYS) != 0 || strcmp(let_morceaux[2], CMD_START) != 0) {
		return 0;
	}
	if (strcmp(let_morceaux[3], ARG_ROLE_J1) == 0) {
		return JOUEUR_1;
	}
	if (strcmp(let_morceaux[3], ARG_ROLE_J2) == 0) {
		return JOUEUR_2;
	}
	return 0;
}

// ça non-plus ...
int type_message(const char *let_msg, int let_num_joueur) {
	char let_copie[LG_MESSAGE];
	char *let_morceaux[NB_MORCEAUX_MAX];
	const char *let_prefixe;
	int let_nb;
	Indice let_row, let_col;

	let_prefixe = prefixe_joueur(let_num_joueur);
	if (let_msg == NULL || let_prefixe == NULL) {
		return TYPE_INVALIDE;
	}

	// decouper_message modifie le texte : on travaille sur une copie
	strncpy(let_copie, let_msg, LG_MESSAGE - 1);
	let_copie[LG_MESSAGE - 1] = '\0';
	let_nb = decouper_message(let_copie, let_morceaux, NB_MORCEAUX_MAX);

	// Au moins "prefixe_categorie_nom", et le bon préfixe pour ce joueur
	if (let_nb < 3 || strcmp(let_morceaux[0], let_prefixe) != 0) {
		return TYPE_INVALIDE;
	}

	// Commandes système
	if (strcmp(let_morceaux[1], CAT_SYS) == 0) {
		if (strcmp(let_morceaux[2], CMD_QUIT) == 0) {
			return TYPE_QUIT;
		}
		if (strcmp(let_morceaux[2], CMD_ERREUR) == 0) {
			return TYPE_ERREUR;
		}
		return TYPE_INVALIDE;
	}

	// Commandes de jeu
	if (strcmp(let_morceaux[1], CAT_JEU) != 0) {
		return TYPE_INVALIDE;
	}

	// Tir : continue_XX (la case doit être valide)
	if (strcmp(let_morceaux[2], MSG_CONTINUE) == 0) {
		if (let_nb == 4 && text_vers_case(let_morceaux[3], &let_row, &let_col)) {
			return TYPE_TIR;
		}
		return TYPE_INVALIDE;
	}

	// Réponse : touche_XX ou rate_XX (avec une case valide), ou coule (case facultative)
	if (strcmp(let_morceaux[2], MSG_TOUCHE) == 0 || strcmp(let_morceaux[2], MSG_RATE) == 0) {
		if (let_nb == 4 && text_vers_case(let_morceaux[3], &let_row, &let_col)) {
			return TYPE_REPONSE;
		}
		return TYPE_INVALIDE;
	}
	if (strcmp(let_morceaux[2], MSG_COULE) == 0) {
		if (let_nb == 3 || (let_nb == 4 && text_vers_case(let_morceaux[3], &let_row, &let_col))) {
			return TYPE_REPONSE;
		}
		return TYPE_INVALIDE;
	}

	// Fin de partie
	if (strcmp(let_morceaux[2], MSG_J1_GAGNE) == 0 || strcmp(let_morceaux[2], MSG_J2_GAGNE) == 0) {
		return TYPE_FIN;
	}

	// Erreur signalée par un joueur
	if (strcmp(let_morceaux[2], CMD_ERREUR) == 0) {
		return TYPE_ERREUR;
	}

	return TYPE_INVALIDE;
}
*/

// Renvoie le préfixe des messages du joueur : "J1" pour le joueur 1, "J2" pour le joueur 2,
// NULL si le numéro est invalide
const char *prefixe_joueur(int let_num) {
    if (let_num == JOUEUR_1) {
        return "J1";
    }
    if (let_num == JOUEUR_2) {
        return "J2";
    }
    return NULL;
}
