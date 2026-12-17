#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <string.h>
#include <gtk/gtk.h>

#include "interface.h"
#include "support.h"

/* Donne a un widget son nom pour que le theme (rc) puisse le cibler */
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
        nommer (fenetre, "eventbox_carte");
        nommer (fenetre, "eventbox_souligne");
        nommer (fenetre, "label_titre_login");
        nommer (fenetre, "label_login_msg");
        nommer (fenetre, "btn_connecter");
        nommer (fenetre, "btn_creer_compte");
        cocher (fenetre, "radio_passager_login");
    }

    g_signal_connect (fenetre, "destroy", G_CALLBACK (gtk_main_quit), NULL);
    gtk_widget_show (fenetre);
    gtk_main ();
    return 0;
}
