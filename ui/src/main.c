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
        gtk_button_set_label (GTK_BUTTON (lookup_widget (fenetre, "button3")), "Réserver ce vol");
        g_signal_connect (lookup_widget (fenetre, "button3"), "clicked",
                          G_CALLBACK (on_btn_reserver_p_clicked), NULL);
        g_signal_connect (lookup_widget (fenetre, "treeview_vols_p"), "cursor-changed",
                          G_CALLBACK (on_tv_passager_cursor_changed), NULL);
        gtk_entry_set_icon_from_icon_name (GTK_ENTRY (lookup_widget (fenetre, "entry_date")),
                                           GTK_ENTRY_ICON_SECONDARY, "x-office-calendar");
        g_signal_connect (lookup_widget (fenetre, "entry_date"), "icon-press",
                          G_CALLBACK (on_entry_date_icon_press), NULL);
        gtk_window_set_default_size (GTK_WINDOW (fenetre), 820, 620);
        afficher_vols_passager (GTK_TREE_VIEW (lookup_widget (fenetre, "treeview_vols_p")), "", "", "");
    } else {
        fenetre = create_fenetre_admin_vols ();
        aligner_menu (fenetre);
        {
            GtkWidget *menu = lookup_widget (fenetre, "vbox_menu");
            GtkWidget *modele = lookup_widget (fenetre, "btn_menu_parametres");
            GtkWidget *bout = gtk_button_new_with_label ("Se déconnecter");

            gtk_button_set_image (GTK_BUTTON (bout),
                                  gtk_image_new_from_stock (GTK_STOCK_QUIT, GTK_ICON_SIZE_BUTTON));
            if (modele != NULL)
                gtk_button_set_relief (GTK_BUTTON (bout),
                                       gtk_button_get_relief (GTK_BUTTON (modele)));
            g_signal_connect (bout, "clicked", G_CALLBACK (on_btn_deconnexion_clicked), NULL);
            {
                GtkWidget *al = gtk_alignment_new (0, 0.5, 0, 0);
                GtkWidget *hb = gtk_hbox_new (FALSE, 8);

                gtk_box_pack_start (GTK_BOX (hb),
                                    gtk_image_new_from_file ("ui/pixmaps/deconnexion.png"),
                                    FALSE, FALSE, 0);
                gtk_box_pack_start (GTK_BOX (hb), gtk_label_new ("Se déconnecter"),
                                    FALSE, FALSE, 0);
                gtk_container_add (GTK_CONTAINER (al), hb);
                gtk_container_remove (GTK_CONTAINER (bout), gtk_bin_get_child (GTK_BIN (bout)));
                gtk_container_add (GTK_CONTAINER (bout), al);
                gtk_widget_show_all (al);
            }
            if (menu != NULL && GTK_IS_BOX (menu)) {
                gtk_box_pack_end (GTK_BOX (menu), bout, FALSE, FALSE, 12);
                gtk_widget_show (bout);
            }
        }
        afficher_vols (GTK_TREE_VIEW (lookup_widget (fenetre, "treeview_vols")), NULL);
    }

    g_signal_connect (fenetre, "destroy", G_CALLBACK (gtk_main_quit), NULL);
    gtk_widget_show (fenetre);
    gtk_main ();
    return 0;
}
