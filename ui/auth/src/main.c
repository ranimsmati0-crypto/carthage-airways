#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <string.h>
#include <gtk/gtk.h>

#include "interface.h"
#include "callbacks.h"
#include "support.h"

/* Donne a un widget son nom pour que le theme (rc) puisse le cibler */
static void agrandir_login (GtkWidget *fenetre)
{
        GtkWidget *carte = lookup_widget (fenetre, "eventbox_carte");
        GtkWidget *boite = gtk_widget_get_parent (carte);
        GtkWidget *centre = gtk_alignment_new (0.5, 0.5, 0, 0);
        gint position;

        gtk_container_child_get (GTK_CONTAINER (boite), carte, "position", &position, NULL);
        g_object_ref (carte);
        gtk_container_remove (GTK_CONTAINER (boite), carte);
        gtk_container_add (GTK_CONTAINER (centre), carte);
        g_object_unref (carte);
        gtk_box_pack_start (GTK_BOX (boite), centre, TRUE, TRUE, 0);
        gtk_box_reorder_child (GTK_BOX (boite), centre, position);
        gtk_widget_show (centre);

        gtk_widget_set_size_request (carte, 440, -1);
        gtk_widget_set_size_request (fenetre, 800, 600);
}

static void nommer (GtkWidget *fenetre, const char *nom)
{
    GtkWidget *w = lookup_widget (fenetre, nom);

    if (w != NULL)
        gtk_widget_set_name (w, nom);
}

/* Coche un radio bouton */
static void cocher (GtkWidget *fenetre, const char *nom)
{
    GtkWidget *w = lookup_widget (fenetre, nom);

    if (w != NULL)
        gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (w), TRUE);
}

int
main (int argc, char *argv[])
{
    GtkWidget *fenetre;
    int inscription = (argc > 1 && strcmp (argv[1], "inscription") == 0);

    gtk_set_locale ();
    gtk_init (&argc, &argv);
    gtk_rc_parse ("data/theme_auth.rc");

    add_pixmap_directory (PACKAGE_DATA_DIR "/" PACKAGE "/pixmaps");
    add_pixmap_directory (PACKAGE_SOURCE_DIR "/pixmaps");

    if (inscription) {
        fenetre = create_fenetre_inscription ();
        nommer (fenetre, "eventbox_carte_ins");
        nommer (fenetre, "label_titre_ins");
        nommer (fenetre, "hsep_titre_ins");
        nommer (fenetre, "btn_creer_compte_ins");
        nommer (fenetre, "btn_retour_ins");
        cocher (fenetre, "radio_ins_passager");
    } else {
        fenetre = create_fenetre_login ();
        gtk_widget_set_name (fenetre, "fenetre_login");
        nommer (fenetre, "eventbox_carte");
        nommer (fenetre, "eventbox_souligne");
        nommer (fenetre, "label_titre_login");
        nommer (fenetre, "label_login_msg");
        nommer (fenetre, "btn_connecter");
        nommer (fenetre, "label_erreur");
        agrandir_login (fenetre);
        gtk_window_set_default_size (GTK_WINDOW (fenetre), 800, 600);
        gtk_window_set_resizable (GTK_WINDOW (fenetre), FALSE);
        {
            GtkWidget *carte = lookup_widget (fenetre, "eventbox_carte");
            GtkWidget *boite = carte ? gtk_widget_get_parent (carte) : NULL;

            if (boite != NULL && GTK_IS_BOX (boite)) {
                GtkWidget *al = gtk_alignment_new (0.5, 0.5, 0, 0);
                int pos = 0;

                gtk_container_child_get (GTK_CONTAINER (boite), carte, "position", &pos, NULL);
                g_object_ref (carte);
                gtk_container_remove (GTK_CONTAINER (boite), carte);
                gtk_widget_set_size_request (carte, 340, -1);
                gtk_container_add (GTK_CONTAINER (al), carte);
                g_object_unref (carte);
                gtk_box_pack_start (GTK_BOX (boite), al, TRUE, TRUE, 0);
                gtk_box_reorder_child (GTK_BOX (boite), al, pos);
                gtk_widget_show (al);
            }
        }
        g_signal_connect (lookup_widget (fenetre, "btn_connecter"), "clicked",
                          G_CALLBACK (on_btn_connecter_clicked), NULL);
        g_signal_connect (lookup_widget (fenetre, "check_afficher_mdp"), "toggled",
                          G_CALLBACK (on_check_afficher_mdp_toggled), NULL);
        g_signal_connect (lookup_widget (fenetre, "entry_login_mdp"), "activate",
                          G_CALLBACK (on_mdp_activate), NULL);
        gtk_entry_set_visibility (GTK_ENTRY (lookup_widget (fenetre, "entry_login_mdp")), FALSE);
    }

    g_signal_connect (fenetre, "destroy", G_CALLBACK (gtk_main_quit), NULL);
    gtk_widget_show (fenetre);
    gtk_main ();
    return 0;
}
