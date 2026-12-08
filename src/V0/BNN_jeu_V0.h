#ifndef JEU_H
#define JEU_H

typedef unsigned short int Plateau;
typedef unsigned short int Indice;

#define TAILLE 10
#define NB_BATEAUX 5

#define EAU 5
#define RATE 6
#define TOUCHE 7

#define AUCUNE_CASE TAILLE

#define EST_UN_BATEAU(var) ((var) < NB_BATEAUX)

void init_grille(Plateau let_g[TAILLE][TAILLE]);

void afficher_grille(Plateau let_g[TAILLE][TAILLE]);

int text_vers_case(char *let_txt, Indice *let_row, Indice *let_col);

void case_vers_texte(Indice let_row, Indice let_col, char *let_txt);

int reste_case_libre(Plateau let_g[TAILLE][TAILLE]);

void choisir_case_aleatoire(Plateau let_g[TAILLE][TAILLE], Indice *let_row, Indice *let_col);

#endif
