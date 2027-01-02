#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <gtk/gtk.h>
#include "vols.h"
#include "annulation.h"
#include "statistiques.h"

#define MAX_STAT 200

typedef struct {
    char nom[40];
    int vols, retards, annules, reservations;
} Stat;

/* indice de la ligne "nom" (ajoutee si elle n'existe pas) */
static int indice (Stat t[], int *n, const char *nom)
{
    int i;

    for (i = 0; i < *n; i++)
        if (g_ascii_strcasecmp (t[i].nom, nom) == 0)
            return i;
    memset (&t[*n], 0, sizeof (Stat));
    g_strlcpy (t[*n].nom, nom, sizeof t[*n].nom);
    return (*n)++;
}

/* pourcentage de vols ni retardes ni annules */
static int fiabilite (const Stat *s)
{
    return 100 * (s->vols - s->retards - s->annules) / s->vols;
}

/* compte les reservations non annulees par destination */
static int compter_reservations (Stat dest[], int *nd)
{
    FILE *f = fopen (FICHIER_RESERVATIONS, "r");
    char ligne[200], login[30], statut[15];
    int id, vol, total = 0;
    Vol v;

    if (f == NULL)
        return 0;
    while (fgets (ligne, sizeof ligne, f) != NULL) {
        if (sscanf (ligne, "%d;%d;%29[^;];%14[^\r\n]", &id, &vol, login, statut) != 4
            || strcmp (statut, "Annulee") == 0 || !chercher_vol (vol, &v))
            continue;
        dest[indice (dest, nd, v.destination)].reservations++;
        total++;
    }
    fclose (f);
    return total;
}

/* ---------- Graphiques dessines avec Cairo ---------- */

#define NB_MOIS 12

typedef struct {
    Stat comp[MAX_STAT], dest[MAX_STAT];
    int nc, nd;
    int statut[4];              /* Prevu, A l'heure, Retarde, Annule */
    int mois[NB_MOIS];          /* vols par mois de depart */
    int premier, nb_mois;       /* premier mois = annee * 12 + mois - 1 */
} Donnees;

static const double COULEURS[4][3] = {
    {0.263, 0.380, 0.933}, {0.063, 0.725, 0.506},
    {0.984, 0.573, 0.235}, {0.957, 0.247, 0.369}
};

/* une couleur differente par barre de destination */
static const double PALETTE[6][3] = {
    {0.263, 0.380, 0.933}, {0.486, 0.227, 0.929}, {0.055, 0.647, 0.914},
    {0.925, 0.282, 0.600}, {0.961, 0.620, 0.043}, {0.078, 0.722, 0.651}
};

static void couleur (cairo_t *cr, const double c[3])
{
    cairo_set_source_rgb (cr, c[0], c[1], c[2]);
}

/* rectangle aux coins arrondis */
static void arrondi (cairo_t *cr, double x, double y, double l, double h, double r)
{
    r = MIN (r, MIN (l, h) / 2);
    cairo_new_sub_path (cr);
    cairo_arc (cr, x + l - r, y + r, r, -G_PI / 2, 0);
    cairo_arc (cr, x + l - r, y + h - r, r, 0, G_PI / 2);
    cairo_arc (cr, x + r, y + h - r, r, G_PI / 2, G_PI);
    cairo_arc (cr, x + r, y + r, r, G_PI, 3 * G_PI / 2);
    cairo_close_path (cr);
}

/* couleur eclaircie (k > 1) ou assombrie (k < 1) */
static void nuance (cairo_t *cr, const double c[3], double k)
{
    cairo_set_source_rgb (cr, MIN (c[0] * k, 1), MIN (c[1] * k, 1), MIN (c[2] * k, 1));
}

/* barre en relief : face avant, dessus et cote droit */
static void barre_3d (cairo_t *cr, double x, double y, double l, double h,
                      const double c[3])
{
    double p = 8;               /* profondeur */

    nuance (cr, c, 1);
    cairo_rectangle (cr, x, y, l, h);
    cairo_fill (cr);
    nuance (cr, c, 1.3);
    cairo_move_to (cr, x, y);
    cairo_line_to (cr, x + p, y - p);
    cairo_line_to (cr, x + l + p, y - p);
    cairo_line_to (cr, x + l, y);
    cairo_close_path (cr);
    cairo_fill (cr);
    nuance (cr, c, 0.7);
    cairo_move_to (cr, x + l, y);
    cairo_line_to (cr, x + l + p, y - p);
    cairo_line_to (cr, x + l + p, y + h - p);
    cairo_line_to (cr, x + l, y + h);
    cairo_close_path (cr);
    cairo_fill (cr);
}

/* part de camembert inclinee, decalee de dy vers le bas */
static void part (cairo_t *cr, double cx, double cy, double r, double a, double b,
                  double dy)
{
    cairo_save (cr);
    cairo_translate (cr, cx, cy + dy);
    cairo_scale (cr, 1, 0.58);  /* aplatissement = effet de perspective */
    cairo_move_to (cr, 0, 0);
    cairo_arc (cr, 0, 0, r, a, b);
    cairo_close_path (cr);
    cairo_restore (cr);
    cairo_fill (cr);
}

static void ecrire (cairo_t *cr, double x, double y, const char *texte, int centre)
{
    cairo_text_extents_t e;

    cairo_set_source_rgb (cr, 0.15, 0.17, 0.22);
    if (centre) {
        cairo_text_extents (cr, texte, &e);
        x -= e.width / 2;
    }
    cairo_move_to (cr, x, y);
    cairo_show_text (cr, texte);
}

static void police (cairo_t *cr, double taille, int gras)
{
    cairo_select_font_face (cr, "Ubuntu", CAIRO_FONT_SLANT_NORMAL,
                            gras ? CAIRO_FONT_WEIGHT_BOLD : CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size (cr, taille);
}

static void fond (cairo_t *cr, const char *titre)
{
    cairo_set_source_rgb (cr, 1, 1, 1);
    cairo_paint (cr);
    couleur (cr, PALETTE[0]);
    arrondi (cr, 14, 12, 5, 22, 2.5);
    cairo_fill (cr);
    police (cr, 17, 1);
    ecrire (cr, 28, 29, titre, 0);
    police (cr, 13, 0);
}

/* diagramme circulaire 3D : repartition des statuts */
static void dessiner_statuts (cairo_t *cr, int w, int h, const Donnees *d)
{
    static const char *noms[4] = {"Prevu", "A l'heure", "Retarde", "Annule"};
    double angle[5], cx = w * 0.32, cy = h / 2.0, r = MIN (w * 0.27, h * 0.52);
    int i, z, total = d->statut[0] + d->statut[1] + d->statut[2] + d->statut[3];
    char txt[80];

    fond (cr, "Repartition des vols par statut");
    if (total == 0)
        return;
    angle[0] = -G_PI / 2;
    for (i = 0; i < 4; i++)
        angle[i + 1] = angle[i] + 2 * G_PI * d->statut[i] / total;

    /* epaisseur : couches foncees, de bas en haut, puis le dessus */
    for (z = 30; z >= 0; z--)
        for (i = 0; i < 4; i++)
            if (d->statut[i] > 0) {
                nuance (cr, COULEURS[i], z > 0 ? 0.68 : 1);
                part (cr, cx, cy, r, angle[i], angle[i + 1], z);
            }

    for (i = 0; i < 4; i++) {
        couleur (cr, COULEURS[i]);
        arrondi (cr, w * 0.64, 82 + i * 34, 18, 18, 5);
        cairo_fill (cr);
        sprintf (txt, "%s : %d (%d%%)", noms[i], d->statut[i], 100 * d->statut[i] / total);
        ecrire (cr, w * 0.64 + 28, 96 + i * 34, txt, 0);
    }
    sprintf (txt, "Total : %d vols", total);
    police (cr, 14, 1);
    ecrire (cr, w * 0.64, 96 + 4 * 34 + 10, txt, 0);
    police (cr, 13, 0);
}

/* diagramme a barres horizontales */
static void barres (cairo_t *cr, int w, int h, const Stat t[], int n, int pourcent)
{
    int i, max = 1, valeur;
    double pas, y, longueur;
    char txt[20], nom[19];

    if (n > 10)
        n = 10;                 /* les 10 premiers */
    for (i = 0; i < n; i++)
        if (t[i].vols > max)
            max = t[i].vols;
    if (pourcent)
        max = 100;
    pas = MIN ((h - 64.0) / (n > 0 ? n : 1), 44);
    for (i = 0; i < n; i++) {
        valeur = pourcent ? fiabilite (&t[i]) : t[i].vols;
        y = 52 + i * pas;
        longueur = (w - 210.0) * valeur / max;
        g_strlcpy (nom, t[i].nom, sizeof nom);
        ecrire (cr, 16, y + pas * 0.6, nom, 0);
        /* piste grise */
        cairo_set_source_rgb (cr, 0.93, 0.94, 0.96);
        cairo_rectangle (cr, 150, y + pas * 0.28, w - 210.0, pas * 0.48);
        cairo_fill (cr);
        if (longueur > 0)       /* fiabilite : vert, orange ou rouge */
            barre_3d (cr, 150, y + pas * 0.28, longueur, pas * 0.48,
                      pourcent ? COULEURS[valeur >= 80 ? 1 : valeur >= 50 ? 2 : 3]
                               : PALETTE[i % 6]);
        sprintf (txt, pourcent ? "%d%%" : "%d", valeur);
        ecrire (cr, w - 44, y + pas * 0.6, txt, 0);
    }
}

/* courbe : nombre de vols par mois de depart */
static void dessiner_courbe (cairo_t *cr, int w, int h, const Donnees *d)
{
    double x0 = 40, y0 = h - 40, larg = w - 70, haut = h - 90, x, y;
    int i, m, max = 1;
    char txt[20];

    fond (cr, "Evolution du nombre de vols par mois");
    for (i = 0; i < d->nb_mois; i++)
        if (d->mois[i] > max)
            max = d->mois[i];
    cairo_set_source_rgb (cr, 0.7, 0.7, 0.7);
    cairo_set_line_width (cr, 1);
    cairo_move_to (cr, x0, y0 - haut);
    cairo_line_to (cr, x0, y0);
    cairo_line_to (cr, x0 + larg, y0);
    cairo_stroke (cr);

    if (d->nb_mois > 0) {
        cairo_move_to (cr, x0 + larg * 0.5 / d->nb_mois, y0);
        for (i = 0; i < d->nb_mois; i++)
            cairo_line_to (cr, x0 + larg * (i + 0.5) / d->nb_mois,
                           y0 - haut * d->mois[i] / max);
        cairo_line_to (cr, x0 + larg * (d->nb_mois - 0.5) / d->nb_mois, y0);
        cairo_close_path (cr);
        cairo_set_source_rgba (cr, 0.47, 0.35, 0.83, 0.16);
        cairo_fill (cr);
    }

    couleur (cr, PALETTE[1]);
    cairo_set_line_width (cr, 3);
    for (i = 0; i < d->nb_mois; i++) {
        x = x0 + larg * (i + 0.5) / d->nb_mois;
        y = y0 - haut * d->mois[i] / max;
        if (i == 0)
            cairo_move_to (cr, x, y);
        else
            cairo_line_to (cr, x, y);
    }
    cairo_stroke (cr);

    for (i = 0; i < d->nb_mois; i++) {
        x = x0 + larg * (i + 0.5) / d->nb_mois;
        y = y0 - haut * d->mois[i] / max;
        couleur (cr, PALETTE[1]);
        cairo_arc (cr, x, y, 5, 0, 2 * G_PI);
        cairo_fill (cr);
        sprintf (txt, "%d", d->mois[i]);
        ecrire (cr, x, y - 10, txt, 1);
        m = d->premier + i;
        sprintf (txt, "%02d/%02d", m % 12 + 1, (m / 12) % 100);
        ecrire (cr, x, y0 + 18, txt, 1);
    }
}

static void dessiner (cairo_t *cr, int w, int h, int type, const Donnees *d)
{
    if (type == 0)
        dessiner_statuts (cr, w, h, d);
    else if (type == 1) {
        fond (cr, "Fiabilite par compagnie");
        barres (cr, w, h, d->comp, d->nc, 1);
    } else if (type == 2) {
        fond (cr, "Nombre de vols par destination");
        barres (cr, w, h, d->dest, d->nd, 0);
    } else
        dessiner_courbe (cr, w, h, d);
}

static gboolean on_expose (GtkWidget *zone, GdkEventExpose *event, gpointer data)
{
    cairo_t *cr = gdk_cairo_create (zone->window);

    dessiner (cr, zone->allocation.width, zone->allocation.height,
              GPOINTER_TO_INT (g_object_get_data (G_OBJECT (zone), "type")),
              (const Donnees *) data);
    cairo_destroy (cr);
    return TRUE;
}

static void colorer_fond (GtkWidget *widget, const char *code)
{
    GdkColor c;

    gdk_color_parse (code, &c);
    gtk_widget_modify_bg (widget, GTK_STATE_NORMAL, &c);
}

/* un bloc de texte sur fond colore */
static GtkWidget *bloc_texte (char *markup, const char *fond_couleur)
{
    GtkWidget *bandeau = gtk_event_box_new ();
    GtkWidget *l = gtk_label_new (NULL);

    gtk_label_set_markup (GTK_LABEL (l), markup);
    g_free (markup);
    gtk_label_set_line_wrap (GTK_LABEL (l), TRUE);
    gtk_widget_set_size_request (l, 550, -1);
    gtk_misc_set_alignment (GTK_MISC (l), 0, 0.5);
    gtk_misc_set_padding (GTK_MISC (l), 16, 10);
    colorer_fond (bandeau, fond_couleur);
    gtk_container_add (GTK_CONTAINER (bandeau), l);
    return bandeau;
}

/* une carte : le graphique, son explication puis sa conclusion */
static void ajouter_graphique (GtkWidget *box, int type, Donnees *d, const char *explication)
{
    static const char *fonds[4] = {"#e3effd", "#e3f5ea", "#fdf0dc", "#eee9fb"};
    static const char *teintes[4] = {"#1d5fbf", "#1f7a48", "#a85d00", "#5b3fb5"};
    GtkWidget *zone = gtk_drawing_area_new ();
    GtkWidget *carte = gtk_vbox_new (FALSE, 0);
    const char *fin = strstr (explication, "Conclusion :");
    char *debut = fin ? g_strndup (explication, fin - explication)
                      : g_strdup (explication);

    g_strchomp (debut);
    gtk_widget_set_size_request (zone, 580, 300);
    g_object_set_data (G_OBJECT (zone), "type", GINT_TO_POINTER (type));
    g_signal_connect (zone, "expose-event", G_CALLBACK (on_expose), d);
    gtk_box_pack_start (GTK_BOX (carte), zone, FALSE, FALSE, 0);

    gtk_box_pack_start (GTK_BOX (carte), bloc_texte (g_markup_printf_escaped (
        "<span font='Ubuntu 12' foreground='#334155'>%s</span>", debut),
        "#f4f6fa"), FALSE, FALSE, 0);
    if (fin != NULL)
        gtk_box_pack_start (GTK_BOX (carte), bloc_texte (g_markup_printf_escaped (
            "<span font='Ubuntu Bold 13' foreground='%s'>Conclusion</span>\n"
            "<span font='Ubuntu Medium 12' foreground='#1e293b'>%s</span>",
            teintes[type], fin + strlen ("Conclusion : ")),
            fonds[type]), FALSE, FALSE, 0);

    g_free (debut);
    gtk_box_pack_start (GTK_BOX (box), carte, FALSE, FALSE, 7);
}

/* tri des destinations : le plus de vols en premier */
static int comparer_vols (const void *a, const void *b)
{
    return ((const Stat *) b)->vols - ((const Stat *) a)->vols;
}

static void calculer_mois (Donnees *d, const Vol vols[], int n)
{
    int i, j, m, a, k, dernier = 0;

    d->premier = 0;
    for (i = 0; i < n; i++)
        if (sscanf (vols[i].date, "%d/%d/%d", &j, &m, &a) == 3) {
            k = a * 12 + m - 1;
            if (k > dernier)
                dernier = k;
            if (d->premier == 0 || k < d->premier)
                d->premier = k;
        }
    if (dernier == 0)
        return;
    if (dernier - d->premier >= NB_MOIS)        /* les 12 derniers mois */
        d->premier = dernier - NB_MOIS + 1;
    d->nb_mois = dernier - d->premier + 1;
    for (i = 0; i < n; i++)
        if (sscanf (vols[i].date, "%d/%d/%d", &j, &m, &a) == 3) {
            k = a * 12 + m - 1 - d->premier;
            if (k >= 0 && k < NB_MOIS)
                d->mois[k]++;
        }
}

void ouvrir_statistiques (GtkWidget *parent)
{
    Vol vols[MAX_STAT];
    Donnees donnees;
    Stat *comp = donnees.comp, *dest = donnees.dest;
    int n, nc = 0, nd = 0, i, c, d, total_res;
    int best = 0, top_res = 0;
    char txt[1000], res[120];
    GtkWidget *dlg, *box, *defil, *entete, *titre;

    memset (&donnees, 0, sizeof donnees);
    n = charger_vols (vols, MAX_STAT, NULL);
    for (i = 0; i < n; i++) {
        c = indice (comp, &nc, vols[i].compagnie);
        d = indice (dest, &nd, vols[i].destination);
        comp[c].vols++;
        dest[d].vols++;
        if (strcmp (vols[i].statut, "Prevu") == 0)
            donnees.statut[0]++;
        else if (strcmp (vols[i].statut, "A l'heure") == 0)
            donnees.statut[1]++;
        else if (strcmp (vols[i].statut, "Retarde") == 0) {
            donnees.statut[2]++;
            comp[c].retards++;
        } else if (strcmp (vols[i].statut, "Annule") == 0) {
            donnees.statut[3]++;
            comp[c].annules++;
        }
    }
    total_res = compter_reservations (dest, &nd);
    qsort (dest, nd, sizeof (Stat), comparer_vols);
    donnees.nc = nc;
    donnees.nd = nd;
    calculer_mois (&donnees, vols, n);

    dlg = gtk_dialog_new_with_buttons ("Statistiques des vols", GTK_WINDOW (parent),
              GTK_DIALOG_MODAL | GTK_DIALOG_DESTROY_WITH_PARENT,
              GTK_STOCK_CLOSE, GTK_RESPONSE_CLOSE, NULL);
    gtk_window_set_default_size (GTK_WINDOW (dlg), 660, 560);
    box = gtk_vbox_new (FALSE, 4);
    gtk_container_set_border_width (GTK_CONTAINER (box), 12);
    entete = gtk_event_box_new ();
    colorer_fond (entete, "#1e3a5f");
    titre = gtk_label_new (NULL);
    gtk_label_set_markup (GTK_LABEL (titre),
        "<span font='Ubuntu Bold 17' foreground='white'>Tableau de bord des vols</span>");
    gtk_misc_set_padding (GTK_MISC (titre), 12, 14);
    gtk_container_add (GTK_CONTAINER (entete), titre);
    gtk_box_pack_start (GTK_BOX (GTK_DIALOG (dlg)->vbox), entete, FALSE, FALSE, 0);

    defil = gtk_scrolled_window_new (NULL, NULL);
    gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (defil),
                                    GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_scrolled_window_add_with_viewport (GTK_SCROLLED_WINDOW (defil), box);
    colorer_fond (gtk_bin_get_child (GTK_BIN (defil)), "#eef1f7");
    gtk_box_pack_start (GTK_BOX (GTK_DIALOG (dlg)->vbox), defil, TRUE, TRUE, 0);

    if (n == 0)
        gtk_box_pack_start (GTK_BOX (box), gtk_label_new ("Aucun vol enregistre."),
                            FALSE, FALSE, 0);
    else {
        int worst = 0, pic = 0, creux = 0, perturbes, m1, m2;
        const char *avis;

        /* compagnies la plus et la moins fiable */
        for (i = 1; i < nc; i++) {
            if (fiabilite (&comp[i]) > fiabilite (&comp[best])
                || (fiabilite (&comp[i]) == fiabilite (&comp[best])
                    && comp[i].vols > comp[best].vols))
                best = i;
            if (fiabilite (&comp[i]) < fiabilite (&comp[worst]))
                worst = i;
        }
        for (i = 1; i < nd; i++)
            if (dest[i].reservations > dest[top_res].reservations)
                top_res = i;

        /* 1. statuts */
        perturbes = 100 * (donnees.statut[2] + donnees.statut[3]) / n;
        avis = perturbes <= 20 ? "la situation est satisfaisante."
             : perturbes <= 40 ? "la situation est a surveiller."
             : "la situation est preoccupante.";
        snprintf (txt, sizeof txt,
                  "Ce cercle montre la part de chaque statut sur les %d vols : "
                  "%d prevu(s), %d a l'heure, %d retarde(s) et %d annule(s).\n\n"
                  "Conclusion : %d%% des vols sont perturbes (retard ou annulation), %s",
                  n, donnees.statut[0], donnees.statut[1],
                  donnees.statut[2], donnees.statut[3], perturbes, avis);
        ajouter_graphique (box, 0, &donnees, txt);

        /* 2. fiabilite */
        if (fiabilite (&comp[best]) == fiabilite (&comp[worst]))
            snprintf (txt, sizeof txt,
                      "La fiabilite est le pourcentage de vols ni retardes ni annules.\n\n"
                      "Conclusion : toutes les compagnies ont la meme fiabilite (%d%%).",
                      fiabilite (&comp[best]));
        else
            snprintf (txt, sizeof txt,
                      "La fiabilite est le pourcentage de vols ni retardes ni annules. "
                      "La compagnie la plus fiable est %s (%d%%, %d vol(s)) et la moins "
                      "fiable est %s (%d%%, %d vol(s)).\n\n"
                      "Conclusion : %s est a privilegier, tandis que les retards et "
                      "annulations de %s sont a surveiller. Avec peu de vols, ce "
                      "classement reste indicatif.",
                      comp[best].nom, fiabilite (&comp[best]), comp[best].vols,
                      comp[worst].nom, fiabilite (&comp[worst]), comp[worst].vols,
                      comp[best].nom, comp[worst].nom);
        ajouter_graphique (box, 1, &donnees, txt);

        /* 3. destinations */
        if (total_res == 0)
            g_strlcpy (res, "Aucune reservation enregistree.", sizeof res);
        else
            snprintf (res, sizeof res, "La plus reservee est %s (%d sur %d reservation(s)).",
                      dest[top_res].nom, dest[top_res].reservations, total_res);
        avis = nd > 1 && dest[1].vols == dest[0].vols
             ? "plusieurs destinations sont a egalite en tete."
             : "l'offre est la plus forte vers la premiere destination du classement.";
        snprintf (txt, sizeof txt,
                  "Chaque barre donne le nombre de vols vers une destination (10 au maximum). "
                  "En tete : %s, avec %d vol(s), soit %d%% du total. %s\n\n"
                  "Conclusion : %s Comparer les vols et les reservations aide a "
                  "ajuster l'offre a la demande.",
                  dest[0].nom, dest[0].vols, 100 * dest[0].vols / n, res, avis);
        ajouter_graphique (box, 2, &donnees, txt);

        /* 4. evolution par mois */
        for (i = 1; i < donnees.nb_mois; i++) {
            if (donnees.mois[i] > donnees.mois[pic])
                pic = i;
            if (donnees.mois[i] < donnees.mois[creux])
                creux = i;
        }
        if (donnees.nb_mois < 2)
            g_strlcpy (txt, "Cette courbe suit le nombre de vols par mois de depart.\n\n"
                       "Conclusion : il faut au moins deux mois de donnees pour "
                       "degager une tendance.", sizeof txt);
        else {
            m1 = donnees.premier + pic;
            m2 = donnees.premier + creux;
            i = donnees.mois[donnees.nb_mois - 1] - donnees.mois[0];
            avis = i > 0 ? "le dernier mois compte plus de vols que le premier."
                 : i < 0 ? "le dernier mois compte moins de vols que le premier."
                 : "le premier et le dernier mois comptent autant de vols.";
            snprintf (txt, sizeof txt,
                      "Cette courbe suit le nombre de vols par mois de depart "
                      "(12 mois au maximum). Maximum : %02d/%d (%d vol(s)). "
                      "Minimum : %02d/%d (%d vol(s)).\n\n"
                      "Conclusion : %s Les mois charges demandent plus d'avions "
                      "et de personnel.",
                      m1 % 12 + 1, m1 / 12, donnees.mois[pic],
                      m2 % 12 + 1, m2 / 12, donnees.mois[creux], avis);
        }
        ajouter_graphique (box, 3, &donnees, txt);
    }

    gtk_widget_show_all (GTK_DIALOG (dlg)->vbox);
    gtk_dialog_run (GTK_DIALOG (dlg));
    gtk_widget_destroy (dlg);
}


