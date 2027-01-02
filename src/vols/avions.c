#include <stdio.h>
#include <string.h>
#include "vols.h"
#include "avions.h"

int charger_avions (Avion tab[], int max)
{
    FILE *f = fopen (FICHIER_AVIONS, "r");
    Avion a;
    int n = 0;

    if (f == NULL)
        return 0;
    while (n < max && fscanf (f, " %19[^;];%29[^;];%d;%19s",
                              a.immat, a.modele, &a.capacite, a.statut) == 4)
        tab[n++] = a;
    fclose (f);
    return n;
}

int chercher_avion (const char *immat, Avion *a)
{
    Avion tab[100];
    int i, n = charger_avions (tab, 100);

    for (i = 0; i < n; i++)
        if (strcmp (tab[i].immat, immat) == 0) {
            *a = tab[i];
            return 1;
        }
    return 0;
}

/* "JJ/MM/AAAA" + "HH:MM" -> nombre de minutes (ordre chronologique) */
static long en_minutes (const char *date, const char *heure)
{
    int j = 0, m = 0, a = 0, h = 0, mn = 0;

    sscanf (date, "%d/%d/%d", &j, &m, &a);
    sscanf (heure, "%d:%d", &h, &mn);
    return (((long) a * 372 + m * 31 + j) * 24 + h) * 60 + mn;
}

/* l'avion est-il deja affecte a un autre vol qui chevauche celui-ci ? */
static int deja_pris (Vol v, const char *immat)
{
    Vol tab[500];
    int i, n = charger_vols (tab, 500, NULL);
    long d1 = en_minutes (v.date, v.h_depart);
    long a1 = en_minutes (v.date_arrivee, v.h_arrivee);

    for (i = 0; i < n; i++) {
        if (tab[i].id == v.id || strcmp (tab[i].avion, immat) != 0
            || strcmp (tab[i].statut, "Annule") == 0)
            continue;
        if (d1 < en_minutes (tab[i].date_arrivee, tab[i].h_arrivee)
            && en_minutes (tab[i].date, tab[i].h_depart) < a1)
            return 1;
    }
    return 0;
}

int affecter_avion (int id_vol, const char *immat, int nb_passagers)
{
    Vol v;
    Avion a;

    if (!chercher_vol (id_vol, &v) || !chercher_avion (immat, &a))
        return -1;
    if (strcmp (v.statut, "Annule") == 0)
        return -4;
    if (strcmp (a.statut, "Operationnel") != 0)
        return -2;
    if (a.capacite < nb_passagers)
        return 0;
    if (deja_pris (v, immat))
        return -3;
    strcpy (v.avion, immat);
    return modifier_vol (id_vol, v) ? 1 : -1;
}

int avion_disponible (Vol v, const char *immat)
{
    Avion a;

    if (!chercher_avion (immat, &a))
        return 0;
    if (strcmp (a.statut, "Operationnel") != 0)
        return 0;
    return !deja_pris (v, immat);
}
