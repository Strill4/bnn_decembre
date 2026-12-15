# bnn_decembre
### Jeu de Bataille Naval en Réseau
#### Comment Compiler ?
Chaque version a un CMakeFile.txt.

1. Se position dans src/Vx/
2. Créer le Build : `cmake -S . -B build`
3. Compiler le Build : `cmake --build build`

Le fichiers exécutables se trouveront dans le fichier cmp/Vx/  
./BNN_serveur_VX  
./BNN_client_VX 127.0.0.1 7500 

## Documentation de Programmation

### Les Commandes de Jeu
Voici le format que les commande transmise entre les clients, le serveur et leurs logique de jeu respective est formaté.

La bon fonctionnement de l'échange `joueur->logique de jeu` et `joueur->joueur` est assuré par la formalisation des commande échanger. celà permet d'avoir une logique commune entre serveur, client et jeu.

#### Format :
```
[srv/clt]_[catégorie_commande]_[nom_commande]_[arguments] (arguments facultatif)
```

#### Commande Système :
Toute ces commandes peuvent être aussi envoyer par le client. ici ça sera les commande envoyer par le serveur.
```
srv_sys_start
srv_sys_stop
srv_sys_quit (déconnexion d'un joueur)

srv_sys_err_commande-vide
srv_sys_err_commande-incomplete
srv_sys_err_commande-inconnue
srv_sys_err_joueur-null
```

#### Commande de Jeu :
Toute ces commandes peuvent être aussi envoyer par le client. ici ça sera les commande envoyer par le serveur.
```
srv_jeu_err_tire-invalide
srv_jeu_err_placement-invalide
srv_jeu_err_deja-jouee

jX_jeu_init_...
srv_jeu_1wins (victoire client)
srv_jeu_2wins (victoire serveur)

jX_jeu_continue_XX (XX = la case sur laquel on tire)
srv_jeu_touche_XX
srv_jeu_rate_XX
srv_jeu_coule_XX
```