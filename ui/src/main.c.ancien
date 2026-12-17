#include "decor_passager.h"
#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <stdio.h>
#include <string.h>
#include <gtk/gtk.h>

#include "interface.h"
#include "callbacks.h"
#include "support.h"
#include "vols_ui.h"

/* Aligne a gauche les icones et textes du menu lateral de l'admin */
static void aligner_menu (GtkWidget *fenetre)
{
    static const char *pages[] = { "tableau", "vols", "reservations", "passagers",
                                   "personnel", "avions", "aeroports", "parametres" };
    char nom[64];
    int i;

    for (i = 0; i < 8; i++) {
        GtkWidget *bouton, *enfant;

        snprintf (nom, sizeof nom, "btn_menu_%s", pages[i]);
        bouton = lookup_widget (fenetre, nom);
        if (bouton == NULL)
            continue;
        enfant = gtk_bin_get_child (GTK_BIN (bouton));
        if (enfant != NULL && GTK_IS_ALIGNMENT (enfant)) {
            gtk_alignment_set (GTK_ALIGNMENT (enfant), 0.0, 0.5, 0.0, 0.0);
            gtk_alignment_set_padding (GTK_ALIGNMENT (enfant), 0, 0, 12, 0);
        }
    }
}

int
main (int argc, char *argv[])
{
    GtkWidget *fenetre;
    int passager = (argc > 1 && strcmp (argv[1], "passager") == 0);

    gtk_set_locale ();
    gtk_init (&argc, &argv);
    gtk_rc_parse ("data/theme.rc");

    add_pixmap_directory (PACKAGE_DATA_DIR "/" PACKAGE "/pixmaps");
    add_pixmap_directory ("pixmaps");
    add_pixmap_directory ("ui/pixmaps");

    if (passager) {
        gtk_rc_parse ("data/theme_passager.rc");   /* apres theme.rc : il gagne */
        fenetre = create_fenetre_passager_vols ();
        gtk_widget_set_name (fenetre, "passager");
        preparer_passager (fenetre);
        decorer_passager (fenetre);
        gtk_widget_set_sensitive (lookup_widget (fenetre, "box_date_p"), FALSE);
        afficher_vols_passager (GTK_TREE_VIEW (lookup_widget (fenetre, "treeview_vols_p")),
                                "", "", "");
    } else {
        fenetre = create_fenetre_admin_vols ();
        aligner_menu (fenetre);
        afficher_vols (GTK_TREE_VIEW (lookup_widget (fenetre, "treeview_vols")), NULL);
    }

    g_signal_connect (fenetre, "destroy", G_CALLBACK (gtk_main_quit), NULL);
    gtk_widget_show (fenetre);
    gtk_main ();
    return 0;
}
