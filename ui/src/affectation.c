#include <stdio.h>
#include <string.h>
#include <gtk/gtk.h>
#include "vols.h"
#include "avions.h"
#include "affectation.h"

static void info (GtkWidget *parent, GtkMessageType type, const char *texte)
{
    GtkWidget *d = gtk_message_dialog_new (GTK_WINDOW (parent), GTK_DIALOG_MODAL,
                                           type, GTK_BUTTONS_OK, "%s", texte);
    gtk_dialog_run (GTK_DIALOG (d));
    gtk_widget_destroy (d);
}

static GtkWidget *etiquette (GtkWidget *vbox, const char *texte)
{
    GtkWidget *l = gtk_label_new (texte);

    gtk_misc_set_alignment (GTK_MISC (l), 0, 0.5);
    gtk_box_pack_start (GTK_BOX (vbox), l, FALSE, FALSE, 0);
    return l;
}

int ouvrir_affectation (GtkWidget *parent, int id_vol)
{
    Vol v;
    Avion avions[50], choisi;
    GtkWidget *dialog, *vbox, *combo, *spin;
    char txt[300];
    int n, i, nb, r, valide = 0;

    if (!chercher_vol (id_vol, &v)) {
        info (parent, GTK_MESSAGE_ERROR, "Ce vol est introuvable.");
        return 0;
    }
    {
        Avion tous[50];
        int t, nt = charger_avions (tous, 50);

        n = 0;
        for (t = 0; t < nt; t++)
            if (avion_disponible (v, tous[t].immat))
                avions[n++] = tous[t];
    }
    if (n == 0) {
        info (parent, GTK_MESSAGE_ERROR,
              "Aucun avion disponible sur ce creneau.");
        return 0;
    }

    dialog = gtk_dialog_new_with_buttons ("Affecter un avion", GTK_WINDOW (parent),
                                          GTK_DIALOG_MODAL,
                                          GTK_STOCK_CANCEL, GTK_RESPONSE_CANCEL,
                                          "Affecter", GTK_RESPONSE_OK, NULL);
    vbox = GTK_DIALOG (dialog)->vbox;
    gtk_box_set_spacing (GTK_BOX (vbox), 8);
    gtk_container_set_border_width (GTK_CONTAINER (dialog), 12);

    snprintf (txt, sizeof txt, "Vol %d : %s -> %s\nDepart : %s a %s\n"
              "Arrivee : %s a %s\nAvion actuel : %s",
              v.id, v.depart, v.destination, v.date, v.h_depart,
              v.date_arrivee, v.h_arrivee, v.avion[0] ? v.avion : "aucun");
    etiquette (vbox, txt);

    etiquette (vbox, "Avion :");
    combo = gtk_combo_box_new_text ();
    for (i = 0; i < n; i++) {
        snprintf (txt, sizeof txt, "%s - %s (%d places) [%s]",
                  avions[i].immat, avions[i].modele, avions[i].capacite, avions[i].statut);
        gtk_combo_box_append_text (GTK_COMBO_BOX (combo), txt);
    }
    gtk_combo_box_set_active (GTK_COMBO_BOX (combo), 0);
    gtk_box_pack_start (GTK_BOX (vbox), combo, FALSE, FALSE, 0);

    etiquette (vbox, "Nombre de passagers prevus :");
    spin = gtk_spin_button_new_with_range (1, 1000, 1);
    gtk_box_pack_start (GTK_BOX (vbox), spin, FALSE, FALSE, 0);

    gtk_widget_show_all (dialog);
    if (gtk_dialog_run (GTK_DIALOG (dialog)) == GTK_RESPONSE_OK) {
        i = gtk_combo_box_get_active (GTK_COMBO_BOX (combo));
        nb = gtk_spin_button_get_value_as_int (GTK_SPIN_BUTTON (spin));
        if (i >= 0) {
            choisi = avions[i];
            valide = 1;
        }
    }
    gtk_widget_destroy (dialog);
    if (!valide)
        return 0;

    r = affecter_avion (id_vol, choisi.immat, nb);
    switch (r) {
    case 1:
        snprintf (txt, sizeof txt, "L'avion %s a ete affecte au vol %d.", choisi.immat, id_vol);
        info (parent, GTK_MESSAGE_INFO, txt);
        return 1;
    case 0:
        snprintf (txt, sizeof txt, "Capacite insuffisante : %s a %d places pour %d passagers prevus.",
                  choisi.immat, choisi.capacite, nb);
        info (parent, GTK_MESSAGE_WARNING, txt);
        break;
    case -2:
        info (parent, GTK_MESSAGE_WARNING, "Cet avion n'est pas operationnel.");
        break;
    case -3:
        info (parent, GTK_MESSAGE_WARNING,
              "Cet avion est deja affecte a un autre vol sur ce creneau.");
        break;
    case -4:
        info (parent, GTK_MESSAGE_WARNING, "Ce vol est annule : affectation impossible.");
        break;
    default:
        info (parent, GTK_MESSAGE_ERROR, "Vol ou avion introuvable.");
        break;
    }
    return 0;
}
