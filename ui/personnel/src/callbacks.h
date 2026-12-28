#include <gtk/gtk.h>

void
on_window_connexion_destroy            (GtkObject       *object,
                                        gpointer         user_data);

void
on_cnx_entry_login_activate            (GtkEntry        *entry,
                                        gpointer         user_data);

void
on_cnx_entry_mdp_activate              (GtkEntry        *entry,
                                        gpointer         user_data);

void
on_cnx_btn_connecter_clicked           (GtkButton       *button,
                                        gpointer         user_data);

void
on_cnx_btn_quitter_clicked             (GtkButton       *button,
                                        gpointer         user_data);

void
on_window_admin_personnel_destroy      (GtkObject       *object,
                                        gpointer         user_data);

void
on_admin_menu_personnel_clicked        (GtkButton       *button,
                                        gpointer         user_data);

void
on_admin_menu_licences_clicked         (GtkButton       *button,
                                        gpointer         user_data);

void
on_admin_menu_stats_clicked            (GtkButton       *button,
                                        gpointer         user_data);

void
on_admin_menu_deconnexion_clicked      (GtkButton       *button,
                                        gpointer         user_data);

void
on_admin_entry_recherche_activate      (GtkEntry        *entry,
                                        gpointer         user_data);

void
on_admin_btn_rechercher_clicked        (GtkButton       *button,
                                        gpointer         user_data);

void
on_admin_btn_reinitialiser_clicked     (GtkButton       *button,
                                        gpointer         user_data);

void
on_admin_btn_ajouter_clicked           (GtkButton       *button,
                                        gpointer         user_data);

void
on_admin_btn_modifier_clicked          (GtkButton       *button,
                                        gpointer         user_data);

void
on_admin_treeview_personnel_row_activated (GtkTreeView     *treeview,
                                        GtkTreePath     *path,
                                        GtkTreeViewColumn *column,
                                        gpointer         user_data);

void
on_admin_btn_supprimer_clicked         (GtkButton       *button,
                                        gpointer         user_data);

void
on_fiche_btn_enregistrer_clicked       (GtkButton       *button,
                                        gpointer         user_data);

void
on_fiche_btn_annuler_clicked           (GtkButton       *button,
                                        gpointer         user_data);

void
on_lic_check_alertes_toggled           (GtkToggleButton *togglebutton,
                                        gpointer         user_data);

void
on_lic_treeview_cursor_changed         (GtkTreeView     *treeview,
                                        gpointer         user_data);

void
on_lic_btn_enregistrer_clicked         (GtkButton       *button,
                                        gpointer         user_data);

void
on_lic_btn_supprimer_clicked           (GtkButton       *button,
                                        gpointer         user_data);

void
on_window_personnel_destroy            (GtkObject       *object,
                                        gpointer         user_data);

void
on_pers_menu_planning_clicked          (GtkButton       *button,
                                        gpointer         user_data);

void
on_pers_menu_vols_clicked              (GtkButton       *button,
                                        gpointer         user_data);

void
on_pers_menu_coord_clicked             (GtkButton       *button,
                                        gpointer         user_data);

void
on_pers_menu_deconnexion_clicked       (GtkButton       *button,
                                        gpointer         user_data);

void
on_pers_entry_ville_activate           (GtkEntry        *entry,
                                        gpointer         user_data);

void
on_pers_btn_rechercher_clicked         (GtkButton       *button,
                                        gpointer         user_data);

void
on_pers_btn_reinitialiser_clicked      (GtkButton       *button,
                                        gpointer         user_data);

void
on_pers_btn_affecter_clicked           (GtkButton       *button,
                                        gpointer         user_data);

void
on_pers_btn_retirer_clicked            (GtkButton       *button,
                                        gpointer         user_data);

void
on_pers_btn_enregistrer_clicked        (GtkButton       *button,
                                        gpointer         user_data);
