
#ifndef JEU_H
#define JEU_H

typedef unsigned short int Plateau;
typedef unsigned short int Indice;

#define TAILLE 10
#define NB_BATEAUX 5

// Contenu d'une case : 0 à 4 = numéro du bateau présent
#define EAU 5
#define RATE 6
#define TOUCHE 7

// Résultats d'un tir (renvoyés par recevoir_tir)
#define A_L_EAU RATE
#define COULE 8

#define AUCUNE_CASE TAILLE
#define AUCUN_BATEAU NB_BATEAUX
#define LG_MESSAGE 500
#define NB_MORCEAUX_MAX 104 
#define ERR_PARAM 20
#define ERR_HORS_GRILLE 21

// Vrai si la case contient un bateau intact
#define EST_UN_BATEAU(var) ((var) < NB_BATEAUX)

// Catégories
#define CAT_JEU "jeu"
#define CAT_SYS "sys"

// Nom de commandes
#define MSG_CONTINUE "continue" // Format du Message de transmission de tire
#define CMD_ERREUR "err"
#define CMD_START "start"
#define CMD_QUIT "quit"
#define CMD_ID "id"

// Réponses de l'adversaire à MON tir (cf. doc protocole) :
// srv_jeu_touche_XX, srv_jeu_rate_XX, srv_jeu_coule
#define MSG_TOUCHE "touche"
#define MSG_RATE "rate"
#define MSG_COULE "coule"

// Commandes de début fin de partie
#define MSG_INIT "init"
#define MSG_J1_GAGNE "1wins"
#define MSG_J2_GAGNE "2wins"

// Arguments d'erreur
#define MSG_DEJA_JOUEE "deja-jouee" // Message d'erreur si la case est déjà jouée
#define ERR_TIRE "tire-invalide"
#define ERR_PLACEMENT "placement-invalide"
#define ERR_CMD_VIDE "commande-vide"
#define ERR_CMD_INCP "commande-incomplete"
#define ERR_CMD_INCO "commande-inconnue"
#define ERR_JR_NULL "joueur-null"

// Arguments de id
#define ID_J1 "j1"
#define ID_J2 "j2"

// Code Retour de traitement_commande
#define CMD_OK        0    // commande valide et traitée
#define CMD_INVALIDE (-1)  // commande refusée
#define CMD_QUITTER   1    // fin de partie ou déconnexion : l'appelant ferme la connexion

// Types de messages, pour que l'arbitre sache quoi attendre
#define TYPE_INVALIDE 0   // format incorrect, ou mauvais préfixe pour ce joueur
#define TYPE_TIR      1   // jeu_continue_XX
#define TYPE_REPONSE  2   // jeu_touche_XX, jeu_rate_XX, jeu_coule
#define TYPE_FIN      3   // jeu_1wins, jeu_2wins
#define TYPE_QUIT     4   // sys_quit
#define TYPE_ERREUR   5   // jeu_err_... ou sys_err_...

// Un bateau : son nom, sa taille et le nombre de cases déjà touchées
typedef struct {
    const char *nom;
    unsigned short int taille;
    unsigned short int touches;
} Bateau;

// Un joueur : ses 2 grilles et sa flotte
typedef struct {
    Plateau bateaux[TAILLE][TAILLE];   // mes bateaux + les tirs reçus
    Plateau tirs[TAILLE][TAILLE];      // mes tirs chez l'adversaire
    Bateau flotte[NB_BATEAUX];
    Indice dernier_tir_row;            // case de mon dernier tir validé
    Indice dernier_tir_col;            // (AUCUNE_CASE tant qu'aucun tir)
    unsigned short int coules_adversaire; // bateaux adverses coulés (via "coule")
	unsigned short int numJoueur ;
} Joueur;


// Initialise toute la grille à EAU
void init_grille(Plateau let_g[TAILLE][TAILLE]);

// Affiche une grille de jeu
void afficher_grille(Plateau let_g[TAILLE][TAILLE]);

// Convertit une saisie ("B5") en ligne et colonne (1 si valide, 0 sinon)
int text_vers_case(char *let_txt, Indice *let_row, Indice *let_col);

// Convertit des coordonnées ligne et colonne en texte ("B5")
void case_vers_texte(Indice let_row, Indice let_col, char *let_txt);

// Renvoie 1 s'il reste au moins une case libre, 0 sinon
int reste_case_libre(Plateau let_g[TAILLE][TAILLE]);

// Choisit une case libre au hasard
void choisir_case_aleatoire(Plateau let_g[TAILLE][TAILLE], Indice *let_row, Indice *let_col);

// Logique de Traitement de Commande, dirige vers les bonnes fonctions d'execution de commande.
int traitement_commande( char commande[LG_MESSAGE], char reponseJeu[LG_MESSAGE], Joueur *joueur );

// traitement des commandes systeme, dirige vers les bonnes fonctions systeme
int exec_cmd_system( Joueur *joueur, char *let_morceaux[NB_MORCEAUX_MAX], int let_nb, const char *let_moi, char reponseJeu[LG_MESSAGE] );

// traitement des commandes de jeu, dirige vers les bonnes fonctions de jeu
int exec_cmd_jeu( Joueur *joueur, char *let_morceaux[NB_MORCEAUX_MAX], int let_nb, const char *let_moi, const char *let_origine, char reponseJeu[LG_MESSAGE] );

// Vide les 2 grilles et remet la flotte à zéro
void init_joueur(Joueur *let_j);

// Renvoie 1 si le bateau tient dans la grille sans chevaucher un autre
int peut_placer(Plateau let_g[TAILLE][TAILLE], Indice let_row, Indice let_col, unsigned short int let_taille, int let_horiz);

// Écrit le numéro du bateau dans ses cases
void poser_bateau(Plateau let_g[TAILLE][TAILLE], unsigned short int let_num, unsigned short int let_taille, Indice let_row, Indice let_col, int let_horiz);

// Place les 5 bateaux au hasard
void placer_bateaux_aleatoire(Joueur *let_j);

// Bonus : le joueur place ses bateaux au clavier
void placer_bateaux_manuel(Joueur *let_j);

// L'adversaire tire sur mes bateaux : renvoie A_L_EAU, TOUCHE ou COULE
int recevoir_tir(Joueur *let_j, Indice let_row, Indice let_col, unsigned short int *let_num);

// Note le résultat de mon tir dans ma grille de tirs
void noter_tir(Joueur *let_j, Indice let_row, Indice let_col, int let_resultat);

// Renvoie 1 si tous mes bateaux sont coulés, 0 sinon
int tous_coules(const Joueur *let_j);

// Affiche mes 2 grilles côte à côte
void afficher_deux_grilles(Joueur *let_j);

// Convertit un résultat en texte ("rate", "touche", "coule") et inversement
const char *resultat_vers_texte(int let_resultat);
int texte_vers_resultat(const char *let_txt);

// Découpe "continue_touche_H3" en "continue", "touche", "H3" (renvoie le nombre de morceaux)
int decouper_message(char *let_msg, char *let_morceaux[], int let_max);

// Renvoie le préfixe des messages du joueur ("J1" ou "J2"), NULL si numéro invalide
const char *prefixe_joueur(int let_num);

// Après un sys_id_jX, on commence la partie avec cette commande. Elle initialise le tableau du joueur
// et prépare la commande pour initialiser le tableau du serveur
void demarrer_jeu( Joueur *joueur, const char *let_moi , char reponseJeu[LG_MESSAGE] );

// Construit la commande d'initialisation : "J1_jeu_init_" suivi des 100 valeurs de la grille
void creer_cmd_init( Joueur *joueur, const char *let_id, char reponseJeu[LG_MESSAGE] );

// Le serveur récupère la commande jX_jeu_init_... 
// et créer le tableau du joueur qui l'a envoyer à partire de la commande
void init_jeu_srv( Joueur *joueur, char *let_morceaux[] , char reponseJeu[LG_MESSAGE] );

// Numéros de rôle des joueurs (renvoyés par lecture des annonces sys_start_X)
#define JOUEUR_1 1
#define JOUEUR_2 2

// Arguments attendus dans les commandes de rôle : "srv_sys_start_1" / "srv_sys_start_2"
#define ARG_ROLE_J1 "1"
#define ARG_ROLE_J2 "2"

// Lit "srv_sys_start_1" / "srv_sys_start_2" : renvoie JOUEUR_1, JOUEUR_2, ou 0 si ce n'est pas une annonce de rôle
// int role_depuis_start(const char *let_msg);

// Pour l'arbitre : renvoie le TYPE_... du message envoyé par le joueur let_num_joueur.
// Vérifie le format ET que le préfixe correspond bien à ce joueur. Le message n'est pas modifié.
// int type_message(const char *let_msg, int let_num_joueur);

#endif
