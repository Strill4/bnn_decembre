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
#define NB_MORCEAUX_MAX 4
#define ERR_PARAM 20
#define ERR_HORS_GRILLE 21

// Vrai si la case contient un bateau intact
#define EST_UN_BATEAU(var) ((var) < NB_BATEAUX)

/*-------------------------*/
/* Formatage des Commandes */
/*-------------------------*/
// Catégories
#define CAT_JEU "jeu"
#define CAT_SYS "sys"

// Nom de commandes
#define MSG_CONTINUE "continue" // Format du Message de transmission de tire
#define CMD_ERREUR "err"
#define CMD_START "start"
#define CMD_QUIT "quit"

// Réponses de l'adversaire à MON tir (cf. doc protocole) :
// srv_jeu_touche_XX, srv_jeu_rate_XX, srv_jeu_coule
#define MSG_TOUCHE "touche"
#define MSG_RATE "rate"
#define MSG_COULE "coule"

// Commandes de début fin de partie
#define MSG_INIT "init"
#define MSG_J1_GAGNE "1wins"
#define MSG_J2_GAGNE "2wins"

/*-------------------------*/
/* Arguments des Commandes */
/*-------------------------*/

// Arguments d'erreur
#define MSG_DEJA_JOUEE "deja-jouee" // Message d'erreur si la case est déjà jouée
#define ERR_TIRE "tire-invalide"
#define ERR_PLACEMENT "placement-invalide"
#define ERR_CMD_VIDE "commande-vide"
#define ERR_CMD_INCP "commande-incomplete"
#define ERR_CMD_INCO "commande-inconnue"
#define ERR_JR_NULL "joueur-null"

/*-------------------------*/
/* Codes retour de traitement_commande */
/*-------------------------*/
// NB : en V0, CMD_ERREUR désignait le code -1 ; ici CMD_ERREUR est déjà pris
//      pour le NOM de commande "err", d'où des noms différents de la V0.
#define CMD_OK        0    // commande valide et traitée
#define CMD_INVALIDE (-1)  // commande refusée
#define CMD_QUITTER   1    // fin de partie ou déconnexion : l'appelant ferme la connexion

/*------------*/
/* Structures */
/*------------*/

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
} Joueur;

// ---------- Repris de la V0 ----------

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

// ---------- Nouveau en V1 ----------


// Logique de Traitement de Commande, dirige vers les bonnes fonctions d'execution de commande.
int traitement_commande( char commande[LG_MESSAGE], char reponseJeu[LG_MESSAGE], Joueur *joueur );

// traitement des commandes systeme, dirige vers les bonnes fonctions systeme
int exec_cmd_system( char *let_morceaux[NB_MORCEAUX_MAX], int let_nb, const char *let_moi, char reponseJeu[LG_MESSAGE] );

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

#endif
