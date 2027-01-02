#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <time.h>
#include <gtk/gtk.h>

#include "vols.h"
#include "callbacks.h"
#include "affectation.h"
#include "interface.h"
#include "support.h"
#include "vols_ui.h"
#include "annulation.h"
#include "statistiques.h"

static void message_vol (GtkWidget *parent, GtkMessageType type, const char *texte);


/*  Utilitaires dates                                                  */


static int date_existe(int j, int m, int a)
{
    int jours[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int bissextile = (a % 4 == 0 && a % 100 != 0) || (a % 400 == 0);
    if (bissextile) jours[1] = 29;
    return (m >= 1 && m <= 12 && j >= 1 && j <= jours[m - 1]);
}

static void afficher_message(GtkWidget *parent, const char *texte)
{
    GtkWidget *dlg = gtk_message_dialog_new(
        GTK_WINDOW(gtk_widget_get_toplevel(parent)), GTK_DIALOG_MODAL,
        GTK_MESSAGE_WARNING, GTK_BUTTONS_OK, "%s", texte);
    gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
}

static int lire_date(GtkWidget *w, const char *id_check, const char *id_j,
                     const char *id_m, const char *id_a,
                     const char *nom_champ, char *resultat)
{
    GtkSpinButton *sj, *sm, *sa;
    int j, m, a;

    resultat[0] = '\0';
    if (!gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(w, id_check))))
        return 1;

    sj = GTK_SPIN_BUTTON(lookup_widget(w, id_j));
    sm = GTK_SPIN_BUTTON(lookup_widget(w, id_m));
    sa = GTK_SPIN_BUTTON(lookup_widget(w, id_a));
    gtk_spin_button_update(sj);
    gtk_spin_button_update(sm);
    gtk_spin_button_update(sa);

    j = gtk_spin_button_get_value_as_int(sj);
    m = gtk_spin_button_get_value_as_int(sm);
    a = gtk_spin_button_get_value_as_int(sa);

    if (!date_existe(j, m, a)) {
        char msg[120];
        snprintf(msg, sizeof msg, "%s invalide : %02d/%02d/%04d n'existe pas.",
                 nom_champ, j, m, a);
        afficher_message(w, msg);
        return 0;
    }
    snprintf(resultat, 11, "%02d/%02d/%04d", j, m, a);
    return 1;
}

static int date_en_entier(const char *s)
{
    int j, m, a;
    sscanf(s, "%d/%d/%d", &j, &m, &a);
    return a * 10000 + m * 100 + j;
}


/*  Interface administrateur : recherche                               */


void on_btn_rechercher_clicked(GtkButton *button, gpointer user_data)
{
    GtkWidget *w = gtk_widget_get_toplevel(GTK_WIDGET(button));
    const char *dep  = gtk_entry_get_text(GTK_ENTRY(lookup_widget(w, "entry_depart")));
    const char *dest = gtk_entry_get_text(GTK_ENTRY(lookup_widget(w, "entry_destination")));
    char d_dep[11], d_arr[11];
    const char *statut = "";
    gchar *compagnie = NULL;

    if (!lire_date(w, "check_date_depart", "spin_jour_depart", "spin_mois_depart",
                   "spin_annee_depart", "Date de départ", d_dep))
        return;
    if (!lire_date(w, "check_date_arrivee", "spin_jour_arrivee", "spin_mois_arrivee",
                   "spin_annee_arrivee", "Date d'arrivée", d_arr))
        return;

    if (d_dep[0] && d_arr[0] && date_en_entier(d_arr) < date_en_entier(d_dep)) {
        afficher_message(w, "La date d'arrivée ne peut pas être avant la date de départ.");
        return;
    }

    /* filtre statut : seulement si la case est cochee */
    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "check_statut_filtre")))) {
        if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "radio_prevu_filtre"))))
            statut = "Prevu";
        else if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "radio_alheure_filtre"))))
            statut = "A l'heure";
        else if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "radio_retarde_filtre"))))
            statut = "Retarde";
        else if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "radio_annule_filtre"))))
            statut = "Annule";
    }

    /* filtre compagnie : seulement si la case est cochee */
    if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(w, "check_compagnie_filtre")))) {
        compagnie = gtk_combo_box_get_active_text(
            GTK_COMBO_BOX(lookup_widget(w, "combo_compagnie_filtre")));
        if (compagnie != NULL)
            g_strstrip(compagnie);   /* enleve les espaces du debut et de la fin */
    }
    afficher_vols_criteres(GTK_TREE_VIEW(lookup_widget(w, "treeview_vols")),
                           dep, dest, d_dep, d_arr, "",
                           statut, compagnie != NULL ? compagnie : "");
    g_free(compagnie);
}

void on_check_date_depart_toggled(GtkToggleButton *togglebutton, gpointer user_data)
{
    GtkWidget *w = gtk_widget_get_toplevel(GTK_WIDGET(togglebutton));
    gtk_widget_set_sensitive(lookup_widget(w, "box_date_depart"),
                             gtk_toggle_button_get_active(togglebutton));
}

void on_check_date_arrivee_toggled(GtkToggleButton *togglebutton, gpointer user_data)
{
    GtkWidget *w = gtk_widget_get_toplevel(GTK_WIDGET(togglebutton));
    gtk_widget_set_sensitive(lookup_widget(w, "box_date_arrivee"),
                             gtk_toggle_button_get_active(togglebutton));
}


/*  Formulaire ajout / modification                                    */


#define CREER_FORMULAIRE create_fenetre_ajoute_vol

/* Recalcule et affiche la duree a partir des heures du formulaire */
static void maj_duree (GtkWidget *form)
{
    char h_dep[6], h_arr[6], duree[10];

    snprintf (h_dep, sizeof h_dep, "%02d:%02d",
              gtk_spin_button_get_value_as_int (GTK_SPIN_BUTTON (lookup_widget (form, "spin_h_dep_aj"))),
              gtk_spin_button_get_value_as_int (GTK_SPIN_BUTTON (lookup_widget (form, "spin_min_dep_aj"))));
    snprintf (h_arr, sizeof h_arr, "%02d:%02d",
              gtk_spin_button_get_value_as_int (GTK_SPIN_BUTTON (lookup_widget (form, "spin_h_arr_aj"))),
              gtk_spin_button_get_value_as_int (GTK_SPIN_BUTTON (lookup_widget (form, "spin_min_arr_aj"))));
    calculer_duree (h_dep, h_arr, duree);
    gtk_entry_set_text (GTK_ENTRY (lookup_widget (form, "entry_duree_aj")), duree);
}

static void on_spin_heure_changed (GtkSpinButton *sb, gpointer form)
{
    maj_duree (GTK_WIDGET (form));
}

static const char *LISTE_STATUTS[] = { "Prevu", "A l'heure", "Retarde", "Annule" };

static const char *RADIOS_STATUT[] = { "radio_prevu_aj", "radio_alheure_aj",
                                       "radio_retarde_aj", "radio_annule_aj" };

/* Coche le bouton radio du statut donne (Prevu par defaut) */
static void statut_set (GtkWidget *form, const char *texte)
{
    int i, choix = 0;
    GtkWidget *radio;
    for (i = 0; i < 4; i++)
        if (texte != NULL && strcmp (texte, LISTE_STATUTS[i]) == 0)
            choix = i;
    radio = lookup_widget (form, RADIOS_STATUT[choix]);
    if (radio != NULL)
        gtk_toggle_button_set_active (GTK_TOGGLE_BUTTON (radio), TRUE);
}

/* Copie dans out le statut dont le bouton radio est coche */
static void statut_lire (GtkWidget *form, char *out)
{
    int i;
    GtkWidget *radio;
    strcpy (out, LISTE_STATUTS[0]);
    for (i = 0; i < 4; i++) {
        radio = lookup_widget (form, RADIOS_STATUT[i]);
        if (radio != NULL && gtk_toggle_button_get_active (GTK_TOGGLE_BUTTON (radio)))
            strcpy (out, LISTE_STATUTS[i]);
    }
}

/* Compagnie : lecture / selection dans le combo (les items ont des espaces devant) */
static void compagnie_set (GtkWidget *form, const char *nom)
{
    GtkComboBox *cb = GTK_COMBO_BOX (lookup_widget (form, "combo_compagnie_aj"));
    int i;

    for (i = 0; i < 7; i++) {
        gchar *t;
        int trouve;

        gtk_combo_box_set_active (cb, i);
        t = gtk_combo_box_get_active_text (cb);
        if (t == NULL)
            continue;
        g_strstrip (t);
        trouve = (strcmp (t, nom) == 0);
        g_free (t);
        if (trouve)
            return;
    }
    gtk_combo_box_set_active (cb, -1);   /* compagnie inconnue : aucune selection */
}

static int compagnie_lire (GtkWidget *form, char *dest, size_t taille)
{
    GtkComboBox *cb = GTK_COMBO_BOX (lookup_widget (form, "combo_compagnie_aj"));
    gchar *t = gtk_combo_box_get_active_text (cb);

    if (t == NULL)
        return 0;
    g_strstrip (t);
    snprintf (dest, taille, "%s", t);
    g_free (t);
    return 1;
}

static void preparer_formulaire (GtkWidget *form)
{
    static const char *spins[] = { "spin_h_dep_aj", "spin_min_dep_aj",
                                   "spin_h_arr_aj", "spin_min_arr_aj" };
    int i;

    statut_set (form, "Prevu");
    gtk_editable_set_editable (GTK_EDITABLE (lookup_widget (form, "entry_duree_aj")), FALSE);
    gtk_label_set_text (GTK_LABEL (lookup_widget (form, "label_duree_aj")), "Duree (auto)");
    for (i = 0; i < 4; i++)
        g_signal_connect (lookup_widget (form, spins[i]), "value-changed",
                          G_CALLBACK (on_spin_heure_changed), form);
    maj_duree (form);
}

void
on_btn_ajouter_clicked                 (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *principale = gtk_widget_get_toplevel (GTK_WIDGET (button));
    GtkWidget *formulaire = CREER_FORMULAIRE ();

    preparer_formulaire (formulaire);
    g_object_set_data (G_OBJECT (formulaire), "mode", "ajout");
    g_object_set_data (G_OBJECT (formulaire), "principale", principale);
    gtk_window_set_transient_for (GTK_WINDOW (formulaire), GTK_WINDOW (principale));
    gtk_widget_show (formulaire);
}

void
on_btn_annuler_aj_clicked              (GtkButton       *button,
                                        gpointer         user_data)
{
    gtk_widget_destroy (gtk_widget_get_toplevel (GTK_WIDGET (button)));
}

static void spin_set (GtkWidget *form, const char *nom, int valeur)
{
    gtk_spin_button_set_value (GTK_SPIN_BUTTON (lookup_widget (form, nom)), valeur);
}

static void texte_set (GtkWidget *form, const char *nom, const char *texte)
{
    gtk_entry_set_text (GTK_ENTRY (lookup_widget (form, nom)), texte);
}

/* Remplit le formulaire avec les donnees d'un vol existant */
static void remplir_formulaire (GtkWidget *form, const Vol *v)
{
    char tmp[16];
    int j, m, a, h, mn;

    statut_set (form, v->statut);

    snprintf (tmp, sizeof tmp, "%d", v->id);
    texte_set (form, "entry_id_aj", tmp);
    gtk_editable_set_editable (GTK_EDITABLE (lookup_widget (form, "entry_id_aj")), FALSE);

    texte_set (form, "entry_depart_aj", v->depart);
    texte_set (form, "entry_destination_aj", v->destination);
    texte_set (form, "entry_aeroport_aj", v->aeroport);
    texte_set (form, "entry_duree_aj", v->duree);
    compagnie_set (form, v->compagnie);

    if (sscanf (v->date, "%d/%d/%d", &j, &m, &a) == 3) {
        spin_set (form, "spin_jour_dep_aj", j);
        spin_set (form, "spin_mois_dep_aj", m);
        spin_set (form, "spin_annee_dep_aj", a);
    }
    if (sscanf (v->h_depart, "%d:%d", &h, &mn) == 2) {
        spin_set (form, "spin_h_dep_aj", h);
        spin_set (form, "spin_min_dep_aj", mn);
    }
    if (sscanf (v->date_arrivee, "%d/%d/%d", &j, &m, &a) == 3) {
        spin_set (form, "spin_jour_arr_aj", j);
        spin_set (form, "spin_mois_arr_aj", m);
        spin_set (form, "spin_annee_arr_aj", a);
    }
    if (sscanf (v->h_arrivee, "%d:%d", &h, &mn) == 2) {
        spin_set (form, "spin_h_arr_aj", h);
        spin_set (form, "spin_min_arr_aj", mn);
    }
}

void
on_btn_modifier_clicked                (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *principale = gtk_widget_get_toplevel (GTK_WIDGET (button));
    GtkTreeView *tv = GTK_TREE_VIEW (lookup_widget (principale, "treeview_vols"));
    GtkTreeSelection *sel = gtk_tree_view_get_selection (tv);
    GtkTreeModel *model;
    GtkTreeIter iter;
    GtkWidget *form;
    gchar *id_txt = NULL;
    Vol v;
    int id;

    if (!gtk_tree_selection_get_selected (sel, &model, &iter)) {
        message_vol (principale, GTK_MESSAGE_WARNING,
                     "Selectionne d'abord un vol dans le tableau.");
        return;
    }
    gtk_tree_model_get (model, &iter, 0, &id_txt, -1);
    id = atoi (id_txt);
    g_free (id_txt);

    if (!chercher_vol (id, &v)) {
        message_vol (principale, GTK_MESSAGE_ERROR, "Ce vol est introuvable dans le fichier.");
        return;
    }

    form = CREER_FORMULAIRE ();
    preparer_formulaire (form);
    g_object_set_data (G_OBJECT (form), "mode", "modif");
    g_object_set_data (G_OBJECT (form), "principale", principale);
    gtk_window_set_title (GTK_WINDOW (form), "Modifier un vol");
    gtk_window_set_transient_for (GTK_WINDOW (form), GTK_WINDOW (principale));
    remplir_formulaire (form, &v);
    gtk_widget_show (form);
}

static void message_vol (GtkWidget *parent, GtkMessageType type, const char *texte)
{
    GtkWidget *dialogue = gtk_message_dialog_new (GTK_WINDOW (gtk_widget_get_toplevel (parent)),
                                                  GTK_DIALOG_MODAL, type,
                                                  GTK_BUTTONS_OK, "%s", texte);
    gtk_dialog_run (GTK_DIALOG (dialogue));
    gtk_widget_destroy (dialogue);
}

void
on_btn_supprimer_clicked               (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *fenetre = gtk_widget_get_toplevel (GTK_WIDGET (button));
    GtkWidget *treeview = lookup_widget (fenetre, "treeview_vols");
    GtkTreeSelection *selection;
    GtkTreeModel *model;
    GtkTreeIter iter;
    gchar *id_texte = NULL;
    GtkWidget *confirmation;
    gint reponse;
    char question[100];
    int id;

    selection = gtk_tree_view_get_selection (GTK_TREE_VIEW (treeview));
    if (!gtk_tree_selection_get_selected (selection, &model, &iter)) {
        message_vol (fenetre, GTK_MESSAGE_WARNING,
                     "Veuillez selectionner un vol a supprimer.");
        return;
    }

    gtk_tree_model_get (model, &iter, 0, &id_texte, -1);
    id = atoi (id_texte);
    g_free (id_texte);

    snprintf (question, sizeof question, "Voulez-vous vraiment supprimer le vol %d ?", id);
    confirmation = gtk_message_dialog_new (GTK_WINDOW (fenetre),
                                           GTK_DIALOG_MODAL,
                                           GTK_MESSAGE_QUESTION,
                                           GTK_BUTTONS_YES_NO, "%s", question);
    reponse = gtk_dialog_run (GTK_DIALOG (confirmation));
    gtk_widget_destroy (confirmation);
    if (reponse != GTK_RESPONSE_YES)
        return;

    if (supprimer_vol (id)) {
        afficher_vols (GTK_TREE_VIEW (treeview), NULL);
        message_vol (fenetre, GTK_MESSAGE_INFO, "Vol supprime avec succes.");
    } else
        message_vol (fenetre, GTK_MESSAGE_ERROR, "Impossible de supprimer ce vol.");
}

void
on_btn_affecter_clicked_ancien              (GtkButton       *button,
                                        gpointer         user_data)
{
    /* a implementer */
}

/*  Validation et enregistrement                                       */


/* Lit un champ texte obligatoire : espaces retires, pas de ';', taille limitee. */
static int champ_valide (GtkWidget *form, const char *nom, const char *libelle,
                         char *dest, size_t taille)
{
    char tmp[200], msg[160];
    const char *txt;
    int n;

    snprintf (tmp, sizeof tmp, "%s",
              gtk_entry_get_text (GTK_ENTRY (lookup_widget (form, nom))));
    n = strlen (tmp);
    while (n > 0 && tmp[n - 1] == ' ')
        tmp[--n] = '\0';
    for (txt = tmp; *txt == ' '; txt++)
        ;

    msg[0] = '\0';
    if (*txt == '\0')
        snprintf (msg, sizeof msg, "Le champ \"%s\" est obligatoire.", libelle);
    else if (strchr (txt, ';'))
        snprintf (msg, sizeof msg, "Le champ \"%s\" ne doit pas contenir de ';'.", libelle);
    else if (strlen (txt) >= taille)
        snprintf (msg, sizeof msg, "Le champ \"%s\" est trop long (%d caracteres max).",
                  libelle, (int) taille - 1);

    if (msg[0] != '\0') {
        message_vol (form, GTK_MESSAGE_WARNING, msg);
        gtk_widget_grab_focus (lookup_widget (form, nom));
        return 0;
    }
    strcpy (dest, txt);
    return 1;
}

/* Minutes ecoulees depuis une date de reference (pour comparer deux instants) */
static long long minutes_abs (int j, int m, int a, int h, int mn)
{
    int y = a - (m <= 2);
    long long era = y / 400;
    int yoe = y - era * 400;
    int doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + j - 1;
    long long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return (era * 146097 + doe) * 1440 + h * 60 + mn;
}

static int spin_val (GtkWidget *form, const char *nom)
{
    return gtk_spin_button_get_value_as_int (GTK_SPIN_BUTTON (lookup_widget (form, nom)));
}

void
on_btn_enregistrer_aj_clicked          (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *form = gtk_widget_get_toplevel (GTK_WIDGET (button));
    GtkWidget *principale = g_object_get_data (G_OBJECT (form), "principale");
    Vol v;
    char id_txt[40], duree[10], msg[160], *fin;
    Vol ancien;
    const char *mode = g_object_get_data (G_OBJECT (form), "mode");
    int modif = (mode != NULL && strcmp (mode, "modif") == 0);
    long id;
    int jd, md, ad, hd, mnd, ja, ma, aa, ha, mna, i;
    long long t_dep, t_arr;

    memset (&v, 0, sizeof v);

    /* --- ID --- */
    if (!champ_valide (form, "entry_id_aj", "ID du vol", id_txt, sizeof id_txt))
        return;
    id = strtol (id_txt, &fin, 10);
    if (*fin != '\0' || id <= 0 || id > 999999) {
        message_vol (form, GTK_MESSAGE_WARNING, "L'ID doit etre un nombre entier positif.");
        gtk_widget_grab_focus (lookup_widget (form, "entry_id_aj"));
        return;
    }
    if (!modif && vol_existe ((int) id)) {
        message_vol (form, GTK_MESSAGE_WARNING, "Un vol avec cet ID existe deja.");
        gtk_widget_grab_focus (lookup_widget (form, "entry_id_aj"));
        return;
    }
    v.id = (int) id;

    /* --- Champs texte --- */
    if (!champ_valide (form, "entry_depart_aj", "Ville de depart", v.depart, sizeof v.depart)
     || !champ_valide (form, "entry_destination_aj", "Destination", v.destination, sizeof v.destination)
     || !champ_valide (form, "entry_aeroport_aj", "Aeroport", v.aeroport, sizeof v.aeroport))
        return;

    /* --- Compagnie (liste deroulante) --- */
    if (!compagnie_lire (form, v.compagnie, sizeof v.compagnie)) {
        message_vol (form, GTK_MESSAGE_WARNING, "Choisissez une compagnie.");
        return;
    }

    if (strcasecmp (v.depart, v.destination) == 0) {
        message_vol (form, GTK_MESSAGE_WARNING,
                     "La ville de depart et la destination doivent etre differentes.");
        return;
    }

    /* Code aeroport : 3 lettres, mis en majuscules */
    if (strlen (v.aeroport) != 3) {
        message_vol (form, GTK_MESSAGE_WARNING,
                     "Le code aeroport doit avoir 3 lettres (ex : TUN).");
        gtk_widget_grab_focus (lookup_widget (form, "entry_aeroport_aj"));
        return;
    }
    for (i = 0; i < 3; i++) {
        if (!isalpha ((unsigned char) v.aeroport[i])) {
            message_vol (form, GTK_MESSAGE_WARNING,
                         "Le code aeroport ne doit contenir que des lettres.");
            gtk_widget_grab_focus (lookup_widget (form, "entry_aeroport_aj"));
            return;
        }
        v.aeroport[i] = toupper ((unsigned char) v.aeroport[i]);
    }

    /* --- Dates, heures et duree --- */
    jd  = spin_val (form, "spin_jour_dep_aj");
    md  = spin_val (form, "spin_mois_dep_aj");
    ad  = spin_val (form, "spin_annee_dep_aj");
    hd  = spin_val (form, "spin_h_dep_aj");
    mnd = spin_val (form, "spin_min_dep_aj");
    ja  = spin_val (form, "spin_jour_arr_aj");
    ma  = spin_val (form, "spin_mois_arr_aj");
    aa  = spin_val (form, "spin_annee_arr_aj");
    ha  = spin_val (form, "spin_h_arr_aj");
    mna = spin_val (form, "spin_min_arr_aj");

    if (!date_existe (jd, md, ad)) {
        message_vol (form, GTK_MESSAGE_WARNING, "La date de depart n'existe pas.");
        return;
    }
    if (!date_existe (ja, ma, aa)) {
        message_vol (form, GTK_MESSAGE_WARNING, "La date d'arrivee n'existe pas.");
        return;
    }

    t_dep = minutes_abs (jd, md, ad, hd, mnd);
    t_arr = minutes_abs (ja, ma, aa, ha, mna);
    if (t_arr <= t_dep) {
        message_vol (form, GTK_MESSAGE_WARNING, "L'arrivee doit etre apres le depart.");
        return;
    }

    if (hd == ha && mnd == mna) {
        message_vol (form, GTK_MESSAGE_WARNING,
                     "L'heure d'arrivee doit etre differente de l'heure de depart.");
        return;
    }

    snprintf (v.date, sizeof v.date, "%02d/%02d/%04d", jd, md, ad);
    snprintf (v.h_depart, sizeof v.h_depart, "%02d:%02d", hd, mnd);
    snprintf (v.date_arrivee, sizeof v.date_arrivee, "%02d/%02d/%04d", ja, ma, aa);
    snprintf (v.h_arrivee, sizeof v.h_arrivee, "%02d:%02d", ha, mna);
    calculer_duree (v.h_depart, v.h_arrivee, duree);
    snprintf (v.duree, sizeof v.duree, "%s", duree);

    /* Avion : conserve en modification, "Non affecte" a la creation */
    if (modif && chercher_vol (v.id, &ancien))
        strcpy (v.avion, ancien.avion);
    else
        strcpy (v.avion, "Non affecte");
    statut_lire (form, v.statut);

    if (modif ? !modifier_vol (v.id, v) : !ajouter_vol (v)) {
        message_vol (form, GTK_MESSAGE_ERROR, "Erreur : le vol n'a pas pu etre enregistre.");
        return;
    }
    /* statut passe a "Annule" par Modifier : meme cascade */
    if (modif && strcmp (v.statut, "Annule") == 0) {
        int nr, ne;
        annuler_vol (v.id, &nr, &ne);
    }

    gtk_widget_destroy (form);
    if (principale != NULL) {
        afficher_vols (GTK_TREE_VIEW (lookup_widget (principale, "treeview_vols")), NULL);
        snprintf (msg, sizeof msg, "Le vol %d a ete %s (duree : %s).",
                  v.id, modif ? "modifie" : "ajoute", duree);
        message_vol (principale, GTK_MESSAGE_INFO, msg);
    }
}


/*  Interface passager                                                 */


static void details_set (GtkWidget *w, const char *nom, const char *texte)
{
    GtkWidget *label = lookup_widget (w, nom);

    if (label != NULL)
        gtk_label_set_text (GTK_LABEL (label), texte);
}

/* Le bouton Reserver n'est actif que si un vol reservable est selectionne */
static void reserver_actif (GtkWidget *w, gboolean actif)
{
    GtkWidget *b = lookup_widget (w, "btn_reserver_p");

    if (b != NULL)
        gtk_widget_set_sensitive (b, actif);
}

static void details_vider (GtkWidget *w)
{
    static const char *noms[] = { "valeur_id_p", "valeur_depart_p", "valeur_dest_p",
        "valeur_date_p", "valeur_hdep_p", "valeur_darr_p", "valeur_harr_p",
        "valeur_duree_p", "valeur_compagnie_p", "valeur_statut_p" };
    int i;

    for (i = 0; i < 10; i++)
        details_set (w, noms[i], "-");
    reserver_actif (w, FALSE);
}

/* Appelee dans main.c juste apres create_fenetre_passager_vols() */
void preparer_passager (GtkWidget *w)
{
    static const char *noms[] = { "eventbox_recherche_pass", "eventbox_liste_pass",
        "eventbox_details_pass", "btn_rechercher_p", "btn_reserver_p" };
    time_t t = time (NULL);
    struct tm *lt = localtime (&t);
    int i, annee = lt->tm_year + 1900;

    /* noms utilises par les regles de data/theme_passager.rc */
    gtk_widget_set_name (w, "fenetre_passager_vols");
    for (i = 0; i < 5; i++) {
        GtkWidget *x = lookup_widget (w, noms[i]);
        if (x != NULL)
            gtk_widget_set_name (x, noms[i]);
    }

    /* date du jour par defaut (la plage des spin commence en 2026) */
    if (annee < 2026)
        annee = 2026;
    spin_set (w, "spin_jour_p", lt->tm_mday);
    spin_set (w, "spin_mois_p", lt->tm_mon + 1);
    spin_set (w, "spin_annee_p", annee);

    details_vider (w);
}

void
on_check_date_p_toggled                (GtkToggleButton *togglebutton,
                                        gpointer         user_data)
{
    GtkWidget *w = gtk_widget_get_toplevel (GTK_WIDGET (togglebutton));

    gtk_widget_set_sensitive (lookup_widget (w, "box_date_p"),
                              gtk_toggle_button_get_active (togglebutton));
}

void
on_btn_rechercher_p_clicked            (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *w = gtk_widget_get_toplevel (GTK_WIDGET (button));
    const char *dep  = gtk_entry_get_text (GTK_ENTRY (lookup_widget (w, "entry_depart_p")));
    const char *dest = gtk_entry_get_text (GTK_ENTRY (lookup_widget (w, "entry_destination_p")));
    char date[11];
    int n;

    if (!lire_date (w, "check_date_p", "spin_jour_p", "spin_mois_p", "spin_annee_p",
                    "Date de depart", date))
        return;

    n = afficher_vols_passager (GTK_TREE_VIEW (lookup_widget (w, "treeview_vols_p")),
                                dep, dest, date);
    details_vider (w);
    if (n == 0)
        message_vol (w, GTK_MESSAGE_INFO, "Aucun vol ne correspond a votre recherche.");
}

void
on_treeview_vols_p_cursor_changed      (GtkTreeView     *treeview,
                                        gpointer         user_data)
{
    GtkWidget *w = gtk_widget_get_toplevel (GTK_WIDGET (treeview));
    GtkTreeSelection *sel = gtk_tree_view_get_selection (treeview);
    GtkTreeModel *model;
    GtkTreeIter iter;
    gchar *id_txt = NULL;
    char id[12], duree[10];
    Vol v;

    if (!gtk_tree_selection_get_selected (sel, &model, &iter))
        return;
    gtk_tree_model_get (model, &iter, 0, &id_txt, -1);
    if (id_txt == NULL)
        return;
    if (!chercher_vol (atoi (id_txt), &v)) {
        g_free (id_txt);
        return;
    }
    g_free (id_txt);

    calculer_duree (v.h_depart, v.h_arrivee, duree);
    snprintf (id, sizeof id, "%d", v.id);

    details_set (w, "valeur_id_p", id);
    details_set (w, "valeur_depart_p", v.depart);
    details_set (w, "valeur_dest_p", v.destination);
    details_set (w, "valeur_date_p", v.date);
    details_set (w, "valeur_hdep_p", v.h_depart);
    details_set (w, "valeur_darr_p", v.date_arrivee);
    details_set (w, "valeur_harr_p", v.h_arrivee);
    details_set (w, "valeur_duree_p", duree);
    details_set (w, "valeur_compagnie_p", v.compagnie);
    details_set (w, "valeur_statut_p", v.statut);

    /* un vol annule ne peut pas etre reserve */
    reserver_actif (w, strcmp (v.statut, "Annule") != 0);
}

void
on_btn_reserver_p_clicked              (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *w = gtk_widget_get_toplevel (GTK_WIDGET (button));
    GtkTreeView *tv = GTK_TREE_VIEW (lookup_widget (w, "treeview_vols_p"));
    GtkTreeSelection *sel = gtk_tree_view_get_selection (tv);
    GtkTreeModel *model;
    GtkTreeIter iter;
    gchar *id_txt = NULL;
    char msg[200];
    Vol v;

    if (!gtk_tree_selection_get_selected (sel, &model, &iter)) {
        message_vol (w, GTK_MESSAGE_WARNING, "Selectionnez d'abord un vol.");
        return;
    }
    gtk_tree_model_get (model, &iter, 0, &id_txt, -1);
    if (id_txt == NULL || !chercher_vol (atoi (id_txt), &v)) {
        g_free (id_txt);
        message_vol (w, GTK_MESSAGE_ERROR, "Ce vol est introuvable.");
        return;
    }
    g_free (id_txt);

    if (strcmp (v.statut, "Annule") == 0) {
        message_vol (w, GTK_MESSAGE_WARNING, "Ce vol est annule : reservation impossible.");
        return;
    }

    /* Point d'entree du module Reservations (a brancher plus tard) */
    snprintf (msg, sizeof msg, "Vol %d : %s -> %s, le %s a %s.\n"
              "La reservation sera geree par le module Reservations.",
              v.id, v.depart, v.destination, v.date, v.h_depart);
    message_vol (w, GTK_MESSAGE_INFO, msg);
}

void
on_button_rechercher_clicked           (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *w = gtk_widget_get_toplevel (GTK_WIDGET (button));
    const char *dep  = gtk_entry_get_text (GTK_ENTRY (lookup_widget (w, "entry_depart")));
    const char *dest = gtk_entry_get_text (GTK_ENTRY (lookup_widget (w, "entry_dest")));
    const char *date = gtk_entry_get_text (GTK_ENTRY (lookup_widget (w, "entry_date")));
    int j, m, a, n;

    /* la date est facultative, mais si elle est saisie : JJ/MM/AAAA */
    if (date[0] != '\0' && sscanf (date, "%d/%d/%d", &j, &m, &a) != 3) {
        message_vol (w, GTK_MESSAGE_WARNING, "Date invalide : utilisez JJ/MM/AAAA.");
        return;
    }

    n = afficher_vols_passager (GTK_TREE_VIEW (lookup_widget (w, "treeview_vols_p")),
                                dep, dest, date);
    if (n == 0)
        message_vol (w, GTK_MESSAGE_INFO, "Aucun vol ne correspond a votre recherche.");
}


void
on_button_details_clicked              (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *w = gtk_widget_get_toplevel (GTK_WIDGET (button));
    GtkTreeView *tv = GTK_TREE_VIEW (lookup_widget (w, "treeview_vols_p"));
    GtkTreeSelection *sel = gtk_tree_view_get_selection (tv);
    GtkTreeModel *model;
    GtkTreeIter iter;
    gchar *id_txt = NULL;
    char duree[10], msg[400];
    Vol v;

    if (!gtk_tree_selection_get_selected (sel, &model, &iter)) {
        message_vol (w, GTK_MESSAGE_WARNING, "Selectionnez d'abord un vol.");
        return;
    }
    gtk_tree_model_get (model, &iter, 0, &id_txt, -1);
    if (id_txt == NULL || !chercher_vol (atoi (id_txt), &v)) {
        g_free (id_txt);
        message_vol (w, GTK_MESSAGE_ERROR, "Ce vol est introuvable.");
        return;
    }
    g_free (id_txt);

    calculer_duree (v.h_depart, v.h_arrivee, duree);
    snprintf (msg, sizeof msg,
              "Vol %d : %s -> %s\n\n"
              "Depart : %s a %s\n"
              "Arrivee : %s a %s\n"
              "Duree : %s\n"
              "Compagnie : %s\n"
              "Statut : %s",
              v.id, v.depart, v.destination,
              v.date, v.h_depart, v.date_arrivee, v.h_arrivee,
              duree, v.compagnie, v.statut);
    message_vol (w, GTK_MESSAGE_INFO, msg);
}


void
on_button3_clicked                     (GtkButton       *button,
                                        gpointer         user_data)
{

}


void
on_btn_affecter_clicked                (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *w = gtk_widget_get_toplevel (GTK_WIDGET (button));
    GtkTreeView *tv = GTK_TREE_VIEW (lookup_widget (w, "treeview_vols"));
    GtkTreeSelection *sel = gtk_tree_view_get_selection (tv);
    GtkTreeModel *model;
    GtkTreeIter iter;
    gchar *id_txt = NULL;
    int id;

    if (!gtk_tree_selection_get_selected (sel, &model, &iter)) {
        message_vol (w, GTK_MESSAGE_WARNING, "Selectionnez d'abord un vol dans le tableau.");
        return;
    }
    gtk_tree_model_get (model, &iter, 0, &id_txt, -1);
    if (id_txt == NULL)
        return;
    id = atoi (id_txt);
    g_free (id_txt);

    if (ouvrir_affectation (w, id))
        afficher_vols (tv, NULL);      /* rafraichit le tableau */
}


/* Clic sur l'icone calendrier du champ Date */
void
on_entry_date_icon_press               (GtkEntry            *entry,
                                        GtkEntryIconPosition pos,
                                        GdkEvent            *event,
                                        gpointer             user_data)
{
    GtkWidget *w = gtk_widget_get_toplevel (GTK_WIDGET (entry));
    GtkWidget *dialog, *cal;
    guint annee, mois, jour;
    int j, m, a;
    char date[16];

    dialog = gtk_dialog_new_with_buttons ("Choisir une date", GTK_WINDOW (w),
                                          GTK_DIALOG_MODAL,
                                          GTK_STOCK_CANCEL, GTK_RESPONSE_CANCEL,
                                          GTK_STOCK_OK, GTK_RESPONSE_OK, NULL);
    cal = gtk_calendar_new ();
    gtk_box_pack_start (GTK_BOX (GTK_DIALOG (dialog)->vbox), cal, TRUE, TRUE, 0);

    /* si une date valide est deja saisie, le calendrier s'ouvre dessus */
    if (sscanf (gtk_entry_get_text (entry), "%d/%d/%d", &j, &m, &a) == 3
        && m >= 1 && m <= 12 && j >= 1 && j <= 31) {
        gtk_calendar_select_month (GTK_CALENDAR (cal), m - 1, a);
        gtk_calendar_select_day (GTK_CALENDAR (cal), j);
    }
    gtk_widget_show_all (dialog);

    if (gtk_dialog_run (GTK_DIALOG (dialog)) == GTK_RESPONSE_OK) {
        gtk_calendar_get_date (GTK_CALENDAR (cal), &annee, &mois, &jour);
        snprintf (date, sizeof date, "%02u/%02u/%04u", jour, mois + 1, annee);
        gtk_entry_set_text (entry, date);
    }
    gtk_widget_destroy (dialog);
}


/* Selection d'un vol : la carte "Ma reservation" affiche le vol choisi */
void
on_tv_passager_cursor_changed          (GtkTreeView     *tv,
                                        gpointer         user_data)
{
    GtkWidget *w = gtk_widget_get_toplevel (GTK_WIDGET (tv));
    GtkWidget *label = lookup_widget (w, "label18");
    GtkTreeSelection *sel = gtk_tree_view_get_selection (tv);
    GtkTreeModel *model;
    GtkTreeIter iter;
    gchar *id_txt = NULL, *txt;
    Vol v;

    if (label == NULL || !gtk_tree_selection_get_selected (sel, &model, &iter))
        return;
    gtk_tree_model_get (model, &iter, 0, &id_txt, -1);
    if (id_txt == NULL)
        return;
    if (chercher_vol (atoi (id_txt), &v)) {
        txt = g_markup_printf_escaped ("<b>Ma réservation</b>     Vol %d | %s - %s | %s à %s",
                                       v.id, v.depart, v.destination, v.date, v.h_depart);
        gtk_label_set_markup (GTK_LABEL (label), txt);
        g_free (txt);
    }
    g_free (id_txt);
}


/* Deconnexion : retour a la page de connexion */
void
on_btn_deconnexion_clicked             (GtkButton       *button,
                                        gpointer         user_data)
{
    GtkWidget *w = gtk_widget_get_toplevel (GTK_WIDGET (button));
    GtkWidget *d;
    GError *err = NULL;
    int rep;

    d = gtk_message_dialog_new (GTK_WINDOW (w), GTK_DIALOG_MODAL, GTK_MESSAGE_QUESTION,
                                GTK_BUTTONS_YES_NO, "Voulez-vous vous deconnecter ?");
    rep = gtk_dialog_run (GTK_DIALOG (d));
    gtk_widget_destroy (d);
    if (rep != GTK_RESPONSE_YES)
        return;

    if (!g_spawn_command_line_async ("./auth", &err)) {
        message_vol (w, GTK_MESSAGE_ERROR, "Impossible d'ouvrir la connexion (faites make auth).");
        g_error_free (err);
        return;
    }
    gtk_widget_destroy (w);      /* ferme l'application passager */
}



void on_btn_annuler_vol_clicked (GtkButton *button, gpointer user_data)
{
    GtkWidget *w = gtk_widget_get_toplevel (GTK_WIDGET (button));
    GtkWidget *tv = lookup_widget (w, "treeview_vols");
    GtkTreeModel *model;
    GtkTreeIter iter;
    GtkWidget *d;
    gchar *id_txt;
    char msg[120];
    int id, rep, nr = 0, ne = 0;

    if (!gtk_tree_selection_get_selected (
            gtk_tree_view_get_selection (GTK_TREE_VIEW (tv)), &model, &iter)) {
        afficher_message (w, "Selectionnez d'abord un vol.");
        return;
    }
    gtk_tree_model_get (model, &iter, 0, &id_txt, -1);   /* colonne 0 = ID */
    id = atoi (id_txt);
    g_free (id_txt);

    d = gtk_message_dialog_new (GTK_WINDOW (w), GTK_DIALOG_MODAL,
            GTK_MESSAGE_QUESTION, GTK_BUTTONS_YES_NO, "Annuler le vol %d ?", id);
    rep = gtk_dialog_run (GTK_DIALOG (d));
    gtk_widget_destroy (d);
    if (rep != GTK_RESPONSE_YES)
        return;

    if (annuler_vol (id, &nr, &ne)) {
        sprintf (msg, "Vol %d annule : %d reservation(s) annulee(s), %d membre(s) libere(s).",
                 id, nr, ne);
        afficher_message (w, msg);
    } else
        afficher_message (w, "Echec de l'annulation.");

    afficher_vols (GTK_TREE_VIEW (tv), NULL);
}

void on_btn_statistiques_clicked (GtkButton *button, gpointer user_data)
{
    ouvrir_statistiques (gtk_widget_get_toplevel (GTK_WIDGET (button)));
}

