#include <stdio.h>
#include <string.h>
#include "vols.h"
#include "annulation.h"

int annuler_reservations (int id_vol)
{
    FILE *f, *tmp;
    char ligne[200], login[30], statut[15];
    int id, vol, n = 0;

    f = fopen (FICHIER_RESERVATIONS, "r");
    if (f == NULL)
        return 0;                       /* aucune reservation */
    tmp = fopen (FICHIER_RESERVATIONS ".tmp", "w");
    if (tmp == NULL) {
        fclose (f);
        return -1;
    }
    while (fgets (ligne, sizeof ligne, f) != NULL) {
        if (sscanf (ligne, "%d;%d;%29[^;];%14[^\r\n]", &id, &vol, login, statut) == 4
            && vol == id_vol && strcmp (statut, "Annulee") != 0) {
            fprintf (tmp, "%d;%d;%s;Annulee\n", id, vol, login);
            n++;
        } else
            fputs (ligne, tmp);
    }
    fclose (f);
    if (fclose (tmp) != 0
        || rename (FICHIER_RESERVATIONS ".tmp", FICHIER_RESERVATIONS) != 0)
        return -1;
    return n;
}

int liberer_equipage (int id_vol)
{
    FILE *f, *tmp;
    char ligne[200];
    int vol, n = 0;

    f = fopen (FICHIER_EQUIPAGE, "r");
    if (f == NULL)
        return 0;
    tmp = fopen (FICHIER_EQUIPAGE ".tmp", "w");
    if (tmp == NULL) {
        fclose (f);
        return -1;
    }
    while (fgets (ligne, sizeof ligne, f) != NULL) {
        if (sscanf (ligne, "%d;", &vol) == 1 && vol == id_vol)
            n++;                        /* ligne supprimee = membre libere */
        else
            fputs (ligne, tmp);
    }
    fclose (f);
    if (fclose (tmp) != 0
        || rename (FICHIER_EQUIPAGE ".tmp", FICHIER_EQUIPAGE) != 0)
        return -1;
    return n;
}

int annuler_vol (int id_vol, int *nr, int *ne)
{
    Vol v;

    if (!chercher_vol (id_vol, &v))
        return 0;
    strcpy (v.statut, "Annule");
    strcpy (v.avion, "Non affecte");      /* libere l'avion */
    if (!modifier_vol (id_vol, v))
        return 0;
    *nr = annuler_reservations (id_vol);
    *ne = liberer_equipage (id_vol);
    return *nr >= 0 && *ne >= 0;
}
