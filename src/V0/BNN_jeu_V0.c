#define _POSIX_C_SOURCE 200809L

#include <string.h>
#include <ctype.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include "jeu.h"

typedef unsigned short int Plateau;
typedef unsigned short int Indice;
`
#define AUCUNE_CASE TAILLE   
#define TAILLE 10
#define NB_BATEAUX 5

#define EAU 5
#define RATE 6
#define TOUCHE 7

#define TAILLE_MSG 64

#define EST_UN_BATEAU(var) ((var) < NB_BATEAUX)

Plateau grilleTirer[TAILLE][TAILLE];

void init_grille(Plateau let_g[TAILLE][TAILLE]) {
    Indice let_i, let_j;

    for (let_i = 0; let_i < TAILLE; let_i++) {
        for (let_j = 0; let_j < TAILLE; let_j++) {
            let_g[let_i][let_j] = EAU;
        }
    }
}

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
}
int text_vers_case(char *let_txt, Indice *let_row, Indice *let_col)
{
	char let_char;
	int let_num,let_nb_chiffres;
	
	if(let_txt == NULL)
	{
		return 0;
	}
	while (isspace(*let_txt))
	{
		let_txt++;
	}
	
	let_char = toupper(*let_txt);
	if(let_char < 'A'|| let_char>='A'+TAILLE)
	{
		return 0;
	}
	let_txt++;
	
	if(!isdigit(*let_txt))
	{
		return 0;
	}

	let_num = 0;
	let_nb_chiffres = 0;
	while(isdigit(*let_txt))
	{
		let_num = let_num*10+(*let_txt - '0');
		let_txt++;
		let_nb_chiffres++;
		if(let_nb_chiffres>2)
		{
			return 0;
		}
	}
	while(isspace(*let_txt))
	{
		let_txt++;
	}
	if(*let_txt != '\0' || let_num < 1 || let_num > TAILLE)
	{
		return 0;
	}
	*let_row = let_num-1;
	*let_col = let_char -'A';
	return 1;
}
void case_vers_texte(Indice let_row, Indice let_col, char *let_txt) {
    sprintf(let_txt, "%c%d", 'A' + let_col, let_row + 1);
}

int reste_case_libre(Plateau let_g[TAILLE][TAILLE]) 
{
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
void choisir_case_aleatoire(Plateau let_g[TAILLE][TAILLE], Indice *let_row, Indice *let_col) {
    unsigned short int let_libres[TAILLE * TAILLE];
    unsigned short int let_nb, let_k;
    Indice let_i, let_j;

    let_nb = 0;
    for (let_i = 0; let_i < TAILLE; let_i++) {
        for (let_j = 0; let_j < TAILLE; let_j++) {
            if (let_g[let_i][let_j] == EAU) {
                let_libres[let_nb] = let_i * TAILLE + let_j;
                let_nb++;
            }
        }
    }

    if (let_nb == 0) {
        *let_row = AUCUNE_CASE;
        *let_col = AUCUNE_CASE;
        return;
    }

    let_k = let_libres[rand() % let_nb];
    *let_row = let_k / TAILLE;
    *let_col = let_k % TAILLE;
}