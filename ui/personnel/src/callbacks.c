#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <gtk/gtk.h>

#include "callbacks.h"
#include "interface.h"
#include "support.h"
#include "personnel.h"

/* un callback ne contient pas de logique : il appelle une fonction de personnel.c */


void
on_window_connexion_destroy            (GtkObject       *object,
                                        gpointer         user_data)
{
  connexion_fermee ();
}


void
on_cnx_entry_login_activate            (GtkEntry        *entry,
                                        gpointer         user_data)
{
  gtk_widget_grab_focus (lookup_widget (GTK_WIDGET (entry), "cnx_entry_mdp"));
}


void
on_cnx_entry_mdp_activate              (GtkEntry        *entry,
                                        gpointer         user_data)
{
  connexion_valider ();
}


void
on_cnx_btn_connecter_clicked           (GtkButton       *button,
                                        gpointer         user_data)
{
  connexion_valider ();
}


void
on_cnx_btn_quitter_clicked             (GtkButton       *button,
                                        gpointer         user_data)
{
  gtk_main_quit ();
}


void
on_window_admin_personnel_destroy      (GtkObject       *object,
                                        gpointer         user_data)
{
  admin_fermee ();
}


void
on_admin_menu_personnel_clicked        (GtkButton       *button,
                                        gpointer         user_data)
{
  admin_page (0);
}


void
on_admin_menu_licences_clicked         (GtkButton       *button,
                                        gpointer         user_data)
{
  admin_page (1);
}


void
on_admin_menu_stats_clicked            (GtkButton       *button,
                                        gpointer         user_data)
{
  admin_page (2);
}


void
on_admin_menu_deconnexion_clicked      (GtkButton       *button,
                                        gpointer         user_data)
{
  gtk_widget_destroy (gtk_widget_get_toplevel (GTK_WIDGET (button)));
}


void
on_admin_entry_recherche_activate      (GtkEntry        *entry,
                                        gpointer         user_data)
{
  afficher_personnel (lookup_widget (GTK_WIDGET (entry), "admin_treeview_personnel"));
}


void
on_admin_btn_rechercher_clicked        (GtkButton       *button,
                                        gpointer         user_data)
{
  afficher_personnel (lookup_widget (GTK_WIDGET (button), "admin_treeview_personnel"));
}


void
on_admin_btn_reinitialiser_clicked     (GtkButton       *button,
                                        gpointer         user_data)
{
  admin_reinitialiser ();
}


void
on_admin_btn_ajouter_clicked           (GtkButton       *button,
                                        gpointer         user_data)
{
  fiche_ouvrir (0);
}


void
on_admin_btn_modifier_clicked          (GtkButton       *button,
                                        gpointer         user_data)
{
  fiche_ouvrir (1);
}


void
on_admin_treeview_personnel_row_activated (GtkTreeView     *treeview,
                                        GtkTreePath     *path,
                                        GtkTreeViewColumn *column,
                                        gpointer         user_data)
{
  fiche_ouvrir (1);
}


void
on_admin_btn_supprimer_clicked         (GtkButton       *button,
                                        gpointer         user_data)
{
  admin_supprimer ();
}


void
on_fiche_btn_enregistrer_clicked       (GtkButton       *button,
                                        gpointer         user_data)
{
  fiche_enregistrer ();
}


void
on_fiche_btn_annuler_clicked           (GtkButton       *button,
                                        gpointer         user_data)
{
  fiche_fermer ();
}


void
on_lic_check_alertes_toggled           (GtkToggleButton *togglebutton,
                                        gpointer         user_data)
{
  afficher_licences ();
}


void
on_lic_treeview_cursor_changed         (GtkTreeView     *treeview,
                                        gpointer         user_data)
{
  licence_choisie ();
}


void
on_lic_btn_enregistrer_clicked         (GtkButton       *button,
                                        gpointer         user_data)
{
  licence_enregistrer ();
}


void
on_lic_btn_supprimer_clicked           (GtkButton       *button,
                                        gpointer         user_data)
{
  licence_supprimer ();
}


void
on_window_personnel_destroy            (GtkObject       *object,
                                        gpointer         user_data)
{
  espace_fermee ();
}


void
on_pers_menu_planning_clicked          (GtkButton       *button,
                                        gpointer         user_data)
{
  espace_page (0);
}


void
on_pers_menu_vols_clicked              (GtkButton       *button,
                                        gpointer         user_data)
{
  espace_page (1);
}


void
on_pers_menu_coord_clicked             (GtkButton       *button,
                                        gpointer         user_data)
{
  espace_page (2);
}


void
on_pers_menu_deconnexion_clicked       (GtkButton       *button,
                                        gpointer         user_data)
{
  gtk_widget_destroy (gtk_widget_get_toplevel (GTK_WIDGET (button)));
}


void
on_pers_entry_ville_activate           (GtkEntry        *entry,
                                        gpointer         user_data)
{
  afficher_vols ();
}


void
on_pers_btn_rechercher_clicked         (GtkButton       *button,
                                        gpointer         user_data)
{
  afficher_vols ();
}


void
on_pers_btn_reinitialiser_clicked      (GtkButton       *button,
                                        gpointer         user_data)
{
  espace_reinitialiser ();
}


void
on_pers_btn_affecter_clicked           (GtkButton       *button,
                                        gpointer         user_data)
{
  espace_affecter ();
}


void
on_pers_btn_retirer_clicked            (GtkButton       *button,
                                        gpointer         user_data)
{
  espace_retirer ();
}


void
on_pers_btn_enregistrer_clicked        (GtkButton       *button,
                                        gpointer         user_data)
{
  espace_enregistrer ();
}
