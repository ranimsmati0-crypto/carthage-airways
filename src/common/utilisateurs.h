#ifndef UTILISATEURS_H
#define UTILISATEURS_H

#define FICHIER_UTILISATEURS "data/utilisateurs.txt"

/* 1 = login et mot de passe corrects (role rempli), 0 = incorrects,
   -1 = fichier introuvable. role doit pouvoir contenir 20 caracteres. */
int verifier_login (const char *login, const char *mdp, char role[]);

#endif
