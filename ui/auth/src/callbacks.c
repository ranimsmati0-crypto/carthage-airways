#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <gtk/gtk.h>

#include "callbacks.h"
#include "interface.h"
#include "support.h"
#include "utilisateurs.h"
#include <string.h>

static void ouvrir_interface (GtkWidget *w, const char *role);


static void message_login (GtkWidget *w, const char *texte)
{
    GtkWidget *label = lookup_widget (w, "label_erreur");

    if (label != NULL)
        gtk_label_set_text (GTK_LABEL (label), texte);
}

void
on_btn_connecter_clicked               (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *w = gtk_widget_get_toplevel (GTK_WIDGET (button));
    const char *login = gtk_entry_get_text (GTK_ENTRY (lookup_widget (w, "entry_login_id")));
    const char *mdp   = gtk_entry_get_text (GTK_ENTRY (lookup_widget (w, "entry_login_mdp")));
    char role[20] = "", texte[100];
    int r;

    if (login[0] == '\0' || mdp[0] == '\0') {
        message_login (w, "Saisissez votre identifiant et votre mot de passe.");
        return;
    }

    r = verifier_login (login, mdp, role);
    if (r == -1) {
        message_login (w, "Fichier des utilisateurs introuvable.");
    } else if (r == 0) {
        message_login (w, "Identifiant ou mot de passe incorrect.");
    } else {
        message_login (w, "");
        snprintf (texte, sizeof texte, "Connexion reussie. Role : %s", role);
        message_login (w, texte);
        ouvrir_interface (w, role);
    }
}

void
on_check_afficher_mdp_toggled          (GtkToggleButton *togglebutton,
                                        gpointer         user_data)
{
    GtkWidget *w = gtk_widget_get_toplevel (GTK_WIDGET (togglebutton));

    gtk_entry_set_visibility (GTK_ENTRY (lookup_widget (w, "entry_login_mdp")),
                              gtk_toggle_button_get_active (togglebutton));
}

/* Entree dans le champ mot de passe = clic sur Se connecter */
void
on_mdp_activate                        (GtkEntry        *entry,
                                        gpointer         user_data)
{
    GtkWidget *w = gtk_widget_get_toplevel (GTK_WIDGET (entry));

    gtk_button_clicked (GTK_BUTTON (lookup_widget (w, "btn_connecter")));
}

/* Lance le programme qui correspond au role, puis ferme la connexion */
static void ouvrir_interface (GtkWidget *w, const char *role)
{
    GError *err = NULL;
    const char *cmd = NULL;

    if (strcmp (role, "admin") == 0)
        cmd = "./vols";
    else if (strcmp (role, "passager") == 0)
        cmd = "./vols passager";

    if (cmd == NULL) {
        message_login (w, "Interface du personnel navigant : bientot disponible.");
        return;
    }
    if (!g_spawn_command_line_async (cmd, &err)) {
        message_login (w, "Impossible d'ouvrir l'interface (faites make vols).");
        g_error_free (err);
        return;
    }
    gtk_widget_destroy (w);
}
