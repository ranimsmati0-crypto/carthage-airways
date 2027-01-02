#ifndef AFFECTATION_H
#define AFFECTATION_H

#include <gtk/gtk.h>

/* Ouvre la fenetre d'affectation d'un avion au vol id_vol.
   Retourne 1 si une affectation a ete enregistree (pour rafraichir le tableau). */
int ouvrir_affectation (GtkWidget *parent, int id_vol);

#endif
