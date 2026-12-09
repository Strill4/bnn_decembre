#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include "BNN_jeu_V0.h"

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
            if (let_g[let_i][let_j] == TIR_CLIENT) {
                let_c = 'o';
            } else if (let_g[let_i][let_j] == TIR_SERVEUR) {
                let_c = 'x';
            } else {
                let_c = '.';
            }
            printf("%c ", let_c);
        }
        printf("\n");
    }
    printf("  . libre   o client   x serveur\n");
}

// Convertit une saisie ("B5", "j10") en indices ligne et colonne (renvoie 1 si valide, 0 sinon)
int text_vers_case(char *let_txt, Indice *let_row, Indice *let_col) {
    char let_char;
    int let_num, let_nb_chiffres;

    if (let_txt == NULL) {
        return 0;
    }

    // Ignore les espaces au début
    while (isspace(*let_txt)) {
        let_txt++;
    }

    // Vérifie la lettre de colonne (A à J)
    let_char = toupper(*let_txt);
    if (let_char < 'A' || let_char >= 'A' + TAILLE) {
        return 0;
    }
    let_txt++;

    if (!isdigit(*let_txt)) {
        return 0;
    }

    // Lit le numéro de ligne (1 ou 2 chiffres)
    let_num = 0;
    let_nb_chiffres = 0;
    while (isdigit(*let_txt)) {
        let_num = let_num * 10 + (*let_txt - '0');
        let_txt++;
        let_nb_chiffres++;
        if (let_nb_chiffres > 2) {
            return 0;
        }
    }

    // Vérifie qu'il ne reste rien d'autre après les espaces/retour à la ligne
    while (isspace(*let_txt)) {
        let_txt++;
    }
    if (*let_txt != '\0' || let_num < 1 || let_num > TAILLE) {
        return 0;
    }

    *let_row = let_num - 1;
    *let_col = let_char - 'A';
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

    // Stocke les indices des cases encore libres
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

    // Tire une case au sort et retrouve sa ligne et sa colonne
    let_k = let_libres[rand() % let_nb];
    *let_row = let_k / TAILLE;
    *let_col = let_k % TAILLE;
}

// Coche la case jouée et réinitialise la grille si elle devient pleine
int cocher_case(Plateau let_g[TAILLE][TAILLE], Indice let_row, Indice let_col, Plateau let_joueur) {
    let_g[let_row][let_col] = let_joueur;
    if (!reste_case_libre(let_g)) {
        init_grille(let_g);
        return 1;
    }
    return 0;
}

