#include <stdio.h>
#include <string.h>
#include "utilisateurs.h"

int verifier_login (const char *login, const char *mdp, char role[])
{
    FILE *f = fopen (FICHIER_UTILISATEURS, "r");
    char l[50], m[50], r[20];
    int trouve = 0;

    if (f == NULL)
        return -1;
    while (!trouve && fscanf (f, " %49[^;];%49[^;];%19s", l, m, r) == 3) {
        if (strcmp (l, login) == 0 && strcmp (m, mdp) == 0) {
            strcpy (role, r);
            trouve = 1;
        }
    }
    fclose (f);
    return trouve;
}
