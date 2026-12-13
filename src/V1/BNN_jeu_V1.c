#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "BNN_jeu_V1.h"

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
 * buffer : la commande a traité
 * joueur : pointeur vers les informations du joueur à modifier
 *
 * Prend une commande et appel les autres fonctions de la logique du jeu selon la commande.
 *
 * Retourne
 * une chaine de caractère qui dicte au client/serveur si la commande est valide ou pas. 
 */
int traitement_commande( char commande[LG_MESSAGE], char reponseJeu[LG_MESSAGE], Joueur *joueur ) {
    // A remplir avec la logique que Charlie a écrit

    return 1 ;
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
    Plateau let_v = let_j->bateaux[let_row][let_col];
    Bateau *let_bat;
    
    if (let_j == NULL)
    {
      return ERR_PARAM;
    }
    if (let_row >= TAILLE || let_col >=TAILLE)
    {
      return ERR_HORS_GRILLE;
    }
    let_v = let_j->bateaux[let_row][let_col];
    

    if (let_num != NULL) {
        *let_num = AUCUN_BATEAU;
    }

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
