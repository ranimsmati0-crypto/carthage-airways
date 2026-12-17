#include <gtk/gtk.h>
#include <string.h>

static void chercher (GtkWidget *w, gpointer data)
{
    gpointer *d = data;   /* d[0] = texte cherche, d[1] = resultat */
    if (GTK_IS_LABEL (w) && strcmp (gtk_label_get_text (GTK_LABEL (w)), d[0]) == 0)
        d[1] = w;
    if (GTK_IS_CONTAINER (w))
        gtk_container_forall (GTK_CONTAINER (w), chercher, d);
}

static GtkWidget *trouver (GtkWidget *racine, const char *texte)
{
    gpointer d[2] = { (gpointer) texte, NULL };
    chercher (racine, d);
    return d[1];
}

static void colorer (GtkWidget *w, const char *bg, const char *fg)
{
    GdkColor cbg, cfg;
    int e;
    gdk_color_parse (bg, &cbg);
    gdk_color_parse (fg, &cfg);
    for (e = GTK_STATE_NORMAL; e <= GTK_STATE_INSENSITIVE; e++) {
        if (GTK_IS_LABEL (w)) gtk_widget_modify_fg (w, e, &cfg);
        else gtk_widget_modify_bg (w, e, &cbg);
    }
}

static gboolean dessiner_sieges (GtkWidget *w, GdkEventExpose *ev, gpointer data)
{
    cairo_t *cr = gdk_cairo_create (w->window);
    int l, c;
    double x0 = (w->allocation.width - 180) / 2.0;

    cairo_set_source_rgb (cr, 0.95, 0.96, 0.97);
    cairo_rectangle (cr, x0, 0, 180, 150);
    cairo_fill (cr);
    for (l = 0; l < 6; l++)
        for (c = 0; c < 6; c++) {
            if ((l == 0 && c >= 3) || (l == 1 && (c == 0 || c >= 4)))
                cairo_set_source_rgb (cr, 0.18, 0.50, 0.85);
            else
                cairo_set_source_rgb (cr, 0.78, 0.80, 0.83);
            cairo_rectangle (cr, x0 + 14 + c * 24 + (c >= 3 ? 16 : 0),
                             10 + l * 23, 18, 17);
            cairo_fill (cr);
        }
    cairo_destroy (cr);
    return TRUE;
}

static void decorer_passager (GtkWidget *fenetre)
{
    GtkWidget *l, *b, *p, *plan, *vbox, *contenu, *barre, *hbox, *menu, *profil;
    const char *boutons[] = { "Rechercher", "Reserver ce vol" };
    int i, x, y;

    /* titre de la carte */
    l = trouver (fenetre, "Details du vol");
    if (l) gtk_label_set_markup (GTK_LABEL (l),
                                 "<span size='x-large' weight='bold'>Ma réservation</span>");

    /* plan des sieges au-dessus de Rechercher */
    l = trouver (fenetre, "Rechercher");
    b = l ? gtk_widget_get_ancestor (l, GTK_TYPE_BUTTON) : NULL;
    if (b) {
        p = gtk_widget_get_parent (b);
        plan = gtk_drawing_area_new ();
        gtk_widget_set_size_request (plan, 268, 150);
        g_signal_connect (plan, "expose-event", G_CALLBACK (dessiner_sieges), NULL);
        if (GTK_IS_FIXED (p)) {
            gtk_container_child_get (GTK_CONTAINER (p), b, "x", &x, "y", &y, NULL);
            gtk_fixed_put (GTK_FIXED (p), plan, x, y);
            gtk_fixed_move (GTK_FIXED (p), b, x, y + 165);
        } else if (GTK_IS_BOX (p)) {
            gtk_container_child_get (GTK_CONTAINER (p), b, "position", &i, NULL);
            gtk_box_pack_start (GTK_BOX (p), plan, FALSE, FALSE, 8);
            gtk_box_reorder_child (GTK_BOX (p), plan, i);
        } else
            g_print ("Plan non place, conteneur : %s\n", G_OBJECT_TYPE_NAME (p));
        gtk_widget_show (plan);
    }

    /* boutons bleu nuit, texte blanc */
    for (i = 0; i < 2; i++) {
        l = trouver (fenetre, boutons[i]);
        if (!l) continue;
        b = gtk_widget_get_ancestor (l, GTK_TYPE_BUTTON);
        if (b) colorer (b, "#1B2233", "#FFFFFF");
        colorer (l, "#1B2233", "#FFFFFF");
        if (i == 1) gtk_label_set_text (GTK_LABEL (l), "Confirmer la réservation");
    }

    /* barre du haut */
    contenu = gtk_bin_get_child (GTK_BIN (fenetre));
    g_object_ref (contenu);
    gtk_container_remove (GTK_CONTAINER (fenetre), contenu);
    vbox = gtk_vbox_new (FALSE, 0);
    barre = gtk_event_box_new ();
    colorer (barre, "#FFFFFF", "#111111");
    hbox = gtk_hbox_new (FALSE, 0);
    gtk_container_set_border_width (GTK_CONTAINER (hbox), 10);
    menu = gtk_label_new ("☰");
    profil = gtk_label_new ("Profil");
    gtk_box_pack_start (GTK_BOX (hbox), menu, FALSE, FALSE, 8);
    gtk_box_pack_end (GTK_BOX (hbox), profil, FALSE, FALSE, 8);
    gtk_container_add (GTK_CONTAINER (barre), hbox);
    gtk_box_pack_start (GTK_BOX (vbox), barre, FALSE, FALSE, 0);
    gtk_box_pack_start (GTK_BOX (vbox), contenu, TRUE, TRUE, 0);
    gtk_container_add (GTK_CONTAINER (fenetre), vbox);
    g_object_unref (contenu);
    gtk_widget_show_all (barre);
    gtk_widget_show (vbox);
}
