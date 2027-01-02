#include <stdio.h>
#include <string.h>
#include <gtk/gtk.h>
#include "vols.h"
#include "vols_ui.h"


#define MAX_VOLS 200

enum { COL_ID, COL_DEPART, COL_DEST, COL_DATE, COL_HDEP, COL_DARR,
       COL_HARR, COL_DUREE, COL_COMPAGNIE, COL_AEROPORT, COL_AVION,
       COL_STATUT, NB_COL };

static void creer_colonnes(GtkTreeView *tv)
{
    const char *titres[NB_COL] = {"ID", "Depart", "Destination", "Date depart",
        "Heure depart", "Date arrivee", "Heure arrivee", "Duree",
        "Compagnie", "Aeroport", "Avion", "Statut"};
    int i;

    for (i = 0; i < NB_COL; i++) {
        GtkCellRenderer *r = gtk_cell_renderer_text_new();
        GtkTreeViewColumn *c = gtk_tree_view_column_new_with_attributes(
            titres[i], r, "text", i, NULL);
        gtk_tree_view_append_column(tv, c);
    }
}

static void remplir_tableau(GtkTreeView *tv, Vol tab[], int n)
{
    GtkListStore *store;
    GtkTreeIter iter;
    char id[12], duree[10];
    int i;

    if (gtk_tree_view_get_column(tv, 0) == NULL)
        creer_colonnes(tv);

    store = gtk_list_store_new(NB_COL,
        G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
        G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
        G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);

    for (i = 0; i < n; i++) {
        sprintf(id, "%d", tab[i].id);
        calculer_duree(tab[i].h_depart, tab[i].h_arrivee, duree);
        gtk_list_store_append(store, &iter);
        gtk_list_store_set(store, &iter,
            COL_ID, id,
            COL_DEPART, tab[i].depart,
            COL_DEST, tab[i].destination,
            COL_DATE, tab[i].date,
            COL_HDEP, tab[i].h_depart,
            COL_DARR, tab[i].date_arrivee,
            COL_HARR, tab[i].h_arrivee,
            COL_DUREE, duree,
            COL_COMPAGNIE, tab[i].compagnie,
            COL_AEROPORT, tab[i].aeroport,
            COL_AVION, tab[i].avion,
            COL_STATUT, tab[i].statut,
            -1);
    }
    gtk_tree_view_set_model(tv, GTK_TREE_MODEL(store));
    g_object_unref(store);
}

void afficher_vols(GtkTreeView *tv, const char *filtre)
{
    Vol tab[MAX_VOLS];
    int n = charger_vols(tab, MAX_VOLS, filtre);

    remplir_tableau(tv, tab, n);
}

void afficher_vols_criteres(GtkTreeView *tv, const char *depart,
                            const char *destination, const char *date,
                            const char *date_arrivee, const char *heure,
                            const char *statut, const char *compagnie)
{
    Vol tab[MAX_VOLS];
    int n = charger_vols_criteres(tab, MAX_VOLS, depart, destination,
                                  date, date_arrivee, heure);
    int i, k = 0;
    for (i = 0; i < n; i++)
        printf("n=%d statut=[%s]/[%s] comp=[%s]/[%s]\n",
               n, tab[i].statut, statut, tab[i].compagnie, compagnie);
    printf("total avant filtre : %d\n", n);

    /* chaine vide = pas de filtre */
    for (i = 0; i < n; i++) {
        if ((statut[0] == '\0' || strcmp(tab[i].statut, statut) == 0)
            && (compagnie[0] == '\0' || strcmp(tab[i].compagnie, compagnie) == 0))
            tab[k++] = tab[i];
    }

    remplir_tableau(tv, tab, k);
}


/* ---- Liste des resultats cote passager : 5 colonnes ---- */
enum { PCOL_ID, PCOL_DEPART, PCOL_DEST, PCOL_DATE, PCOL_HDEP, PNB_COL };

int afficher_vols_passager(GtkTreeView *tv, const char *depart,
                           const char *destination, const char *date)
{
    const char *titres[PNB_COL] = {"Vol", "Depart", "Destination", "Date", "Heure depart"};
    Vol tab[MAX_VOLS];
    GtkListStore *store;
    GtkTreeIter iter;
    char id[12];
    int n, i;

    n = charger_vols_criteres(tab, MAX_VOLS, depart, destination, date, "", "");

    if (gtk_tree_view_get_column(tv, 0) == NULL) {
        for (i = 0; i < PNB_COL; i++) {
            GtkCellRenderer *r = gtk_cell_renderer_text_new();
            GtkTreeViewColumn *c = gtk_tree_view_column_new_with_attributes(
                titres[i], r, "text", i, NULL);
            gtk_tree_view_append_column(tv, c);
        }
    }

    store = gtk_list_store_new(PNB_COL, G_TYPE_STRING, G_TYPE_STRING,
                               G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING);
    for (i = 0; i < n; i++) {
        sprintf(id, "%d", tab[i].id);
        gtk_list_store_append(store, &iter);
        gtk_list_store_set(store, &iter,
            PCOL_ID, id,
            PCOL_DEPART, tab[i].depart,
            PCOL_DEST, tab[i].destination,
            PCOL_DATE, tab[i].date,
            PCOL_HDEP, tab[i].h_depart,
            -1);
    }
    gtk_tree_view_set_model(tv, GTK_TREE_MODEL(store));
    g_object_unref(store);
    return n;
}
