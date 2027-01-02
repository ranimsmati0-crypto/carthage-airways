#include <gtk/gtk.h>

void on_btn_rechercher_clicked (GtkButton *button, gpointer user_data);
void on_btn_ajouter_clicked (GtkButton *button, gpointer user_data);
void on_btn_modifier_clicked (GtkButton *button, gpointer user_data);
void on_btn_supprimer_clicked (GtkButton *button, gpointer user_data);
void on_btn_affecter_clicked (GtkButton *button, gpointer user_data);

void on_check_date_depart_toggled (GtkToggleButton *togglebutton, gpointer user_data);
void on_check_date_arrivee_toggled (GtkToggleButton *togglebutton, gpointer user_data);

void on_btn_enregistrer_aj_clicked (GtkButton *button, gpointer user_data);
void on_btn_annuler_aj_clicked (GtkButton *button, gpointer user_data);

void on_check_date_p_toggled (GtkToggleButton *togglebutton, gpointer user_data);
void on_btn_rechercher_p_clicked (GtkButton *button, gpointer user_data);
void on_treeview_vols_p_cursor_changed (GtkTreeView *treeview, gpointer user_data);
void on_btn_reserver_p_clicked (GtkButton *button, gpointer user_data);

void preparer_passager (GtkWidget *w);

void
on_button_rechercher_clicked           (GtkButton       *button,
                                        gpointer         user_data);

void
on_button_details_clicked              (GtkButton       *button,
                                        gpointer         user_data);

void
on_button3_clicked                     (GtkButton       *button,
                                        gpointer         user_data);

void on_entry_date_icon_press (GtkEntry *entry, GtkEntryIconPosition pos,
                               GdkEvent *event, gpointer user_data);

void on_tv_passager_cursor_changed (GtkTreeView *tv, gpointer user_data);

void on_btn_deconnexion_clicked (GtkButton *button, gpointer user_data);

void on_btn_deconnexion_clicked (GtkButton *button, gpointer user_data);

void
on_btn_annuler_vol_clicked             (GtkButton       *button,
                                        gpointer         user_data);

void
on_btn_statistiques_clicked            (GtkButton       *button,
                                        gpointer         user_data);
