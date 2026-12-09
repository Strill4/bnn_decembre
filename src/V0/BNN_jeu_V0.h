#ifndef JEU_H
#define JEU_H

typedef unsigned short int Plateau;
typedef unsigned short int Indice;

#define TAILLE 10

// Contenu d'une case
#define EAU 5
#define TIR_CLIENT 6
#define TIR_SERVEUR 7

#define AUCUNE_CASE TAILLE
#define LG_MESSAGE 256

// Message d'erreur si la case est déjà jouée
#define MSG_DEJA_JOUEE "srv_err_deja_jouee"

// Initialise toute la grille à EAU
void init_grille(Plateau let_g[TAILLE][TAILLE]);

// Affiche la grille de jeu
void afficher_grille(Plateau let_g[TAILLE][TAILLE]);

// Convertit une saisie ("B5") en ligne et colonne (1 si valide, 0 sinon)
int text_vers_case(char *let_txt, Indice *let_row, Indice *let_col);

// Convertit des coordonnées ligne et colonne en texte ("B5")
void case_vers_texte(Indice let_row, Indice let_col, char *let_txt);

// Renvoie 1 s'il reste au moins une case libre, 0 sinon
int reste_case_libre(Plateau let_g[TAILLE][TAILLE]);

// Choisit une case libre au hasard
void choisir_case_aleatoire(Plateau let_g[TAILLE][TAILLE], Indice *let_row, Indice *let_col);

// Coche la case pour un joueur et vide la grille si elle est pleine
int cocher_case(Plateau let_g[TAILLE][TAILLE], Indice let_row, Indice let_col, Plateau let_joueur);

#endif

