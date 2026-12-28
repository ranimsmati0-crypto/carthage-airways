/*
 * personnel.c - module 4 : gestion du personnel navigant (un seul .c, un seul .h)
 *   1. BACK     fonctions sur les fichiers .txt
 *   2. ECRANS   connexion, administrateur, espace du personnel
 */
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "personnel.h"
#include "interface.h"
#include "support.h"

/* #####################################################################
 * 1. BACK
 * ##################################################################### */

static const char *FONCTIONS[NB_FONCTIONS] = { "Capitaine de bord", "Officier pilote", "Personnel de cabine" };
static const char *BASES[NB_BASES] = { "Tunis-Carthage", "Monastir", "Djerba", "Sfax", "Gabès",
                                       "Gafsa", "Tabarka", "Tozeur", "Enfidha" };

/* ===================== membres ===================== */

int lire_personnel(Personnel tab[], int max)
{
    FILE *f = fopen(FICHIER_PERSONNEL, "r");
    int n = 0;

    if (f == NULL) {
        g_print("Impossible d'ouvrir %s\n", FICHIER_PERSONNEL);
        return 0;
    }
    while (n < max &&
           fscanf(f, "%d;%29[^;];%29[^;];%d;%d;%d;%19[^;];%49[^;];%29[^;];%29[^;];%29[^;];%d;%d",
                  &tab[n].id, tab[n].nom, tab[n].prenom,
                  &tab[n].jour, &tab[n].mois, &tab[n].annee,
                  tab[n].telephone, tab[n].email, tab[n].login,
                  tab[n].fonction, tab[n].base,
                  &tab[n].disponible, &tab[n].heures_vol) == 13)
        n++;
    fclose(f);
    return n;
}

/* recrit tout le fichier */
int ecrire_personnel(Personnel tab[], int n)
{
    FILE *f = fopen(FICHIER_PERSONNEL, "w");
    int i;

    if (f == NULL)
        return -1;
    for (i = 0; i < n; i++)
        fprintf(f, "%d;%s;%s;%02d;%02d;%04d;%s;%s;%s;%s;%s;%d;%d\n",
                tab[i].id, tab[i].nom, tab[i].prenom, tab[i].jour, tab[i].mois, tab[i].annee,
                tab[i].telephone, tab[i].email, tab[i].login, tab[i].fonction, tab[i].base,
                tab[i].disponible, tab[i].heures_vol);
    fclose(f);
    return 1;
}

/* plus grand id + 1 */
int nouvel_id(void)
{
    static Personnel tab[MAX_PERSONNEL];
    int i, max = 0, n = lire_personnel(tab, MAX_PERSONNEL);

    for (i = 0; i < n; i++)
        if (tab[i].id > max)
            max = tab[i].id;
    return max + 1;
}

int chercher_personnel(int id, Personnel *p)
{
    static Personnel tab[MAX_PERSONNEL];
    int i, n = lire_personnel(tab, MAX_PERSONNEL);

    for (i = 0; i < n; i++)
        if (tab[i].id == id) {
            *p = tab[i];
            return 1;
        }
    return 0;
}

int chercher_login(char *login, Personnel *p)
{
    static Personnel tab[MAX_PERSONNEL];
    int i, n = lire_personnel(tab, MAX_PERSONNEL);

    for (i = 0; i < n; i++)
        if (strcmp(tab[i].login, login) == 0) {
            *p = tab[i];
            return 1;
        }
    return 0;
}

int ajouter_personnel(Personnel p)
{
    static Personnel tab[MAX_PERSONNEL];
    int i, n = lire_personnel(tab, MAX_PERSONNEL);

    if (n >= MAX_PERSONNEL)
        return 0;
    for (i = 0; i < n; i++)
        if (tab[i].id == p.id || strcmp(tab[i].login, p.login) == 0)
            return 0;                              /* deja utilise */
    tab[n] = p;
    return ecrire_personnel(tab, n + 1);
}

int modifier_personnel(Personnel p)
{
    static Personnel tab[MAX_PERSONNEL];
    int i, n = lire_personnel(tab, MAX_PERSONNEL);

    for (i = 0; i < n; i++)
        if (tab[i].id == p.id) {
            tab[i] = p;
            return ecrire_personnel(tab, n);
        }
    return 0;
}

int supprimer_personnel(int id)
{
    static Personnel tab[MAX_PERSONNEL];
    int i, k = 0, r, n = lire_personnel(tab, MAX_PERSONNEL);

    for (i = 0; i < n; i++)
        if (tab[i].id != id) {
            tab[k] = tab[i];
            k++;
        }
    if (k == n)
        return 0;
    r = ecrire_personnel(tab, k);
    if (r == 1) {
        supprimer_licence(id, "");                 /* "" = toutes ses licences */
        retirer_affectation(id, -1);               /* -1 = tous ses vols */
    }
    return r;
}

/* texte en minuscules (les lettres accentuees restent telles quelles) */
static void minuscules(char *source, char *dest, int taille)
{
    int i;
    for (i = 0; source[i] != '\0' && i < taille - 1; i++)
        dest[i] = g_ascii_tolower(source[i]);
    dest[i] = '\0';
}

int rechercher_personnel(char *mot, char *fonction, char *base, int dispo, Personnel r[])
{
    static Personnel tab[MAX_PERSONNEL];
    char texte[160], bas[160], cle[64];
    int i, k = 0, n = lire_personnel(tab, MAX_PERSONNEL);

    minuscules(mot, cle, 64);
    for (i = 0; i < n; i++) {
        sprintf(texte, "%d %s %s %s", tab[i].id, tab[i].nom, tab[i].prenom, tab[i].nom);
        minuscules(texte, bas, 160);
        if (cle[0] != '\0' && cle[strspn(cle, "0123456789")] == '\0') {
            if (atoi(cle) != tab[i].id)            /* un nombre : c'est l'ID exact */
                continue;
        }
        else if (strstr(bas, cle) == NULL)
            continue;
        if (fonction[0] != '\0' && strcmp(fonction, tab[i].fonction) != 0)
            continue;
        if (base[0] != '\0' && strcmp(base, tab[i].base) != 0)
            continue;
        if (dispo != -1 && dispo != tab[i].disponible)
            continue;
        r[k] = tab[i];
        k++;
    }
    return k;
}

/* ===================== controles de saisie ===================== */

int date_valide(int jour, int mois, int annee)
{
    int jours[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    if ((annee % 4 == 0 && annee % 100 != 0) || annee % 400 == 0)
        jours[1] = 29;
    if (annee < 1900 || mois < 1 || mois > 12)
        return 0;
    return jour >= 1 && jour <= jours[mois - 1];
}

int age(int jour, int mois, int annee)
{
    time_t t = time(NULL);
    struct tm *d = localtime(&t);
    int a = d->tm_year + 1900 - annee;

    if (d->tm_mon + 1 < mois || (d->tm_mon + 1 == mois && d->tm_mday < jour))
        a--;
    return a;
}

int telephone_valide(char *tel)                    /* 8 chiffres */
{
    return strlen(tel) == 8 && strspn(tel, "0123456789") == 8;
}

int email_valide(char *email)                      /* texte@texte.texte */
{
    char *a = strchr(email, '@'), *point;

    if (a == NULL || a == email || strpbrk(email, " ;") != NULL || strchr(a + 1, '@') != NULL)
        return 0;
    point = strrchr(a, '.');
    return point != NULL && point != a + 1 && point[1] != '\0';
}

static int nom_valide(char *nom)                   /* pas vide, ni chiffre, ni ; */
{
    return nom[0] != '\0' && strpbrk(nom, "0123456789;") == NULL;
}

int verifier_personnel(Personnel p, char *message)
{
    static Personnel tab[MAX_PERSONNEL];
    int i, n = lire_personnel(tab, MAX_PERSONNEL);

    strcpy(message, "");
    if (!nom_valide(p.nom))
        strcpy(message, "Nom invalide : lettres seulement");
    else if (!nom_valide(p.prenom))
        strcpy(message, "Prénom invalide : lettres seulement");
    else if (!date_valide(p.jour, p.mois, p.annee))
        strcpy(message, "Cette date de naissance n'existe pas");
    else if (age(p.jour, p.mois, p.annee) < 18)
        strcpy(message, "Le membre doit avoir au moins 18 ans");
    else if (!telephone_valide(p.telephone))
        strcpy(message, "Téléphone invalide : 8 chiffres");
    else if (!email_valide(p.email))
        strcpy(message, "E-mail invalide : exemple nom@domaine.tn");
    else if (strlen(p.login) < 3 || strpbrk(p.login, " ;") != NULL)
        strcpy(message, "Login invalide : 3 caractères minimum, sans espace");
    else if (p.fonction[0] == '\0')
        strcpy(message, "Choisissez une fonction");
    else if (p.base[0] == '\0')
        strcpy(message, "Choisissez une base d'attache");

    for (i = 0; i < n && message[0] == '\0'; i++)  /* unicite */
        if (tab[i].id != p.id) {
            if (strcmp(tab[i].login, p.login) == 0)
                strcpy(message, "Ce login est déjà utilisé");
            else if (g_ascii_strcasecmp(tab[i].email, p.email) == 0)
                strcpy(message, "Cet e-mail est déjà utilisé");
        }
    return message[0] == '\0';
}

/* ===================== licences (option 2) ===================== */

/* une ligne : id_membre;type;numero;jour;mois;annee */
int lire_licences(Licence tab[], int max)
{
    FILE *f = fopen(FICHIER_LICENCES, "r");
    int n = 0;

    if (f == NULL)
        return 0;
    while (n < max && fscanf(f, "%d;%29[^;];%19[^;];%d;%d;%d", &tab[n].id_membre, tab[n].type,
                             tab[n].numero, &tab[n].jour, &tab[n].mois, &tab[n].annee) == 6)
        n++;
    fclose(f);
    return n;
}

static int ecrire_licences(Licence tab[], int n)
{
    FILE *f = fopen(FICHIER_LICENCES, "w");
    int i;

    if (f == NULL)
        return -1;
    for (i = 0; i < n; i++)
        fprintf(f, "%d;%s;%s;%02d;%02d;%04d\n", tab[i].id_membre, tab[i].type, tab[i].numero,
                tab[i].jour, tab[i].mois, tab[i].annee);
    fclose(f);
    return 1;
}

int enregistrer_licence(Licence l)
{
    static Licence tab[MAX_LICENCES];
    int i, n = lire_licences(tab, MAX_LICENCES);

    for (i = 0; i < n; i++)
        if (tab[i].id_membre == l.id_membre && strcmp(tab[i].type, l.type) == 0) {
            tab[i] = l;
            return ecrire_licences(tab, n);
        }
    if (n >= MAX_LICENCES)
        return 0;
    tab[n] = l;
    return ecrire_licences(tab, n + 1);
}

int supprimer_licence(int id_membre, char *type)
{
    static Licence tab[MAX_LICENCES];
    int i, k = 0, n = lire_licences(tab, MAX_LICENCES);

    for (i = 0; i < n; i++)
        if (tab[i].id_membre != id_membre || (type[0] != '\0' && strcmp(tab[i].type, type) != 0)) {
            tab[k] = tab[i];
            k++;
        }
    if (k == n)
        return 0;
    return ecrire_licences(tab, k);
}

/* date a midi en secondes, pour calculer un nombre de jours */
static time_t a_midi(int jour, int mois, int annee)
{
    struct tm d;

    memset(&d, 0, sizeof d);
    d.tm_mday = jour;
    d.tm_mon = mois - 1;
    d.tm_year = annee - 1900;
    d.tm_hour = 12;
    d.tm_isdst = -1;
    return mktime(&d);
}

int jours_restants(int jour, int mois, int annee)  /* negatif si la date est passee */
{
    time_t t = time(NULL);
    struct tm d = *localtime(&t);
    double s = difftime(a_midi(jour, mois, annee), a_midi(d.tm_mday, d.tm_mon + 1, d.tm_year + 1900));

    return (int) (s >= 0 ? (s + 43200) / 86400 : (s - 43200) / 86400);
}

int etat_licence(Licence l)
{
    int j = jours_restants(l.jour, l.mois, l.annee);

    if (j < 0)
        return 0;
    if (j <= JOURS_ALERTE)
        return 1;
    return 2;
}

int etat_membre(int id_membre)
{
    static Licence tab[MAX_LICENCES];
    int i, etat = -1, n = lire_licences(tab, MAX_LICENCES);

    for (i = 0; i < n; i++)
        if (tab[i].id_membre == id_membre && (etat == -1 || etat_licence(tab[i]) < etat))
            etat = etat_licence(tab[i]);
    return etat;
}

int nombre_alertes(void)
{
    static Licence tab[MAX_LICENCES];
    int i, k = 0, n = lire_licences(tab, MAX_LICENCES);

    for (i = 0; i < n; i++)
        if (etat_licence(tab[i]) != 2)
            k++;
    return k;
}

/* ===================== vols (fichier du module 2, lu seulement) ===================== */

/* une ligne : id;depart;arrivee;AAAA-MM-JJ HH:MM;AAAA-MM-JJ HH:MM;prix;escales;numero;... */
int lire_vols(Vol tab[], int max)
{
    char ligne[512];
    int n = 0;
    Vol v;
    FILE *f = fopen(FICHIER_VOLS, "r");

    if (f == NULL)
        return 0;
    while (n < max && fgets(ligne, sizeof ligne, f) != NULL)
        if (sscanf(ligne, "%d;%40[^;];%40[^;];%16[^;];%16[^;\n]", &v.id, v.depart, v.arrivee, v.date_dep, v.date_arr) == 5) {
            if (sscanf(ligne, "%*[^;];%*[^;];%*[^;];%*[^;];%*[^;];%*[^;];%*[^;];%11[^;\n]", v.numero) != 1)
                sprintf(v.numero, "%d", v.id);
            tab[n] = v;
            n++;
        }
    fclose(f);
    return n;
}

int chercher_vol(int id, Vol *v)
{
    static Vol tab[MAX_VOLS];
    int i, n = lire_vols(tab, MAX_VOLS);

    for (i = 0; i < n; i++)
        if (tab[i].id == id) {
            *v = tab[i];
            return 1;
        }
    return 0;
}

int duree_vol(Vol v)
{
    int a1 = 0, m1 = 1, j1 = 1, h1 = 0, n1 = 0, a2 = 0, m2 = 1, j2 = 1, h2 = 0, n2 = 0, jours;

    sscanf(v.date_dep, "%d-%d-%d %d:%d", &a1, &m1, &j1, &h1, &n1);
    sscanf(v.date_arr, "%d-%d-%d %d:%d", &a2, &m2, &j2, &h2, &n2);
    jours = (int) ((difftime(a_midi(j2, m2, a2), a_midi(j1, m1, a1)) + 43200) / 86400);
    return jours * 1440 + (h2 * 60 + n2) - (h1 * 60 + n1);
}

static void maintenant(char *texte)                /* "AAAA-MM-JJ HH:MM" */
{
    time_t t = time(NULL);
    strftime(texte, 17, "%Y-%m-%d %H:%M", localtime(&t));
}

static void trier_vols(Vol t[], int n)             /* tri a bulles par date de depart */
{
    int i, j;
    Vol aux;

    for (i = 0; i < n - 1; i++)
        for (j = 0; j < n - 1 - i; j++)
            if (strcmp(t[j].date_dep, t[j + 1].date_dep) > 0) {
                aux = t[j];
                t[j] = t[j + 1];
                t[j + 1] = aux;
            }
}

/* ===================== affectations (fonction specifique) ===================== */

/* equipage d'un vol : 1 capitaine, 1 officier pilote, 4 membres de cabine */
int places_fonction(char *fonction)
{
    if (strcmp(fonction, FONCTIONS[0]) == 0 || strcmp(fonction, FONCTIONS[1]) == 0)
        return 1;
    if (strcmp(fonction, FONCTIONS[2]) == 0)
        return 4;
    return 0;
}

/* une ligne : id_membre;id_vol */
int est_affecte(int id_membre, int id_vol)
{
    int m, v, trouve = 0;
    FILE *f = fopen(FICHIER_AFFECTATIONS, "r");

    if (f == NULL)
        return 0;
    while (fscanf(f, "%d;%d", &m, &v) == 2)
        if (m == id_membre && v == id_vol)
            trouve = 1;
    fclose(f);
    return trouve;
}

int compter_fonction_vol(int id_vol, char *fonction)
{
    int m, v, n = 0;
    Personnel p;
    FILE *f = fopen(FICHIER_AFFECTATIONS, "r");

    if (f == NULL)
        return 0;
    while (fscanf(f, "%d;%d", &m, &v) == 2)
        if (v == id_vol && chercher_personnel(m, &p) && strcmp(p.fonction, fonction) == 0)
            n++;
    fclose(f);
    return n;
}

/* toutes les licences du membre couvrent-elles le jour d'arrivee ? (0 aussi s'il n'en a aucune) */
static int licences_couvrent(int id_membre, char *date_arr)
{
    static Licence tab[MAX_LICENCES];
    char fin[40];
    int i, nb = 0, n = lire_licences(tab, MAX_LICENCES);

    for (i = 0; i < n; i++)
        if (tab[i].id_membre == id_membre) {
            sprintf(fin, "%04d-%02d-%02d", tab[i].annee, tab[i].mois, tab[i].jour);
            if (strncmp(fin, date_arr, 10) < 0)
                return 0;
            nb++;
        }
    return nb > 0;
}

/* 1 = affecte ; les autres codes sont expliques par message_affectation() */
int affecter_vol(int id_membre, int id_vol)
{
    static Vol mes_vols[MAX_VOLS];
    char now[17];
    Personnel p;
    Vol v;
    FILE *f;
    int i, n;

    if (!chercher_personnel(id_membre, &p) || !chercher_vol(id_vol, &v))
        return 0;
    maintenant(now);
    if (strcmp(v.date_dep, now) <= 0)
        return -2;
    if (p.disponible == 0)
        return -3;
    if (!licences_couvrent(id_membre, v.date_arr))
        return -4;
    if (est_affecte(id_membre, id_vol))
        return -5;
    if (compter_fonction_vol(id_vol, p.fonction) >= places_fonction(p.fonction))
        return -6;
    n = planning(id_membre, mes_vols);
    for (i = 0; i < n; i++)                        /* chacun commence avant la fin de l'autre */
        if (strcmp(v.date_dep, mes_vols[i].date_arr) < 0 && strcmp(mes_vols[i].date_dep, v.date_arr) < 0)
            return -7;
    f = fopen(FICHIER_AFFECTATIONS, "a");
    if (f == NULL)
        return -1;
    fprintf(f, "%d;%d\n", id_membre, id_vol);
    fclose(f);
    return 1;
}

char *message_affectation(int code)
{
    switch (code) {
    case 1:  return "Affectation confirmée";
    case 0:  return "Vol ou membre introuvable";
    case -2: return "Ce vol est déjà parti";
    case -3: return "Vous êtes indisponible (voir Mes coordonnées)";
    case -4: return "Licence manquante ou expirée à la date de ce vol";
    case -5: return "Vous êtes déjà sur ce vol";
    case -6: return "Il n'y a plus de place pour votre fonction";
    case -7: return "Ce vol chevauche un autre de vos vols";
    default: return "Impossible d'ouvrir affectations.txt";
    }
}

int retirer_affectation(int id_membre, int id_vol)
{
    static int membres[20000], vols[20000];
    int m, v, i, n = 0, retires = 0;
    FILE *f = fopen(FICHIER_AFFECTATIONS, "r");

    if (f == NULL)
        return -1;
    while (n < 20000 && fscanf(f, "%d;%d", &m, &v) == 2)
        if (m == id_membre && (id_vol == -1 || v == id_vol))
            retires++;
        else {
            membres[n] = m;
            vols[n] = v;
            n++;
        }
    fclose(f);
    if (retires == 0)
        return 0;
    f = fopen(FICHIER_AFFECTATIONS, "w");
    if (f == NULL)
        return -1;
    for (i = 0; i < n; i++)
        fprintf(f, "%d;%d\n", membres[i], vols[i]);
    fclose(f);
    return 1;
}

int planning(int id_membre, Vol r[])
{
    static Vol tab[MAX_VOLS];
    int i, k = 0, n = lire_vols(tab, MAX_VOLS);

    for (i = 0; i < n; i++)
        if (est_affecte(id_membre, tab[i].id)) {
            r[k] = tab[i];
            k++;
        }
    trier_vols(r, k);
    return k;
}

/* vols a venir ou il reste une place pour la fonction du membre */
int vols_disponibles(int id_membre, Vol r[])
{
    static Vol tab[MAX_VOLS];
    char now[17];
    Personnel p;
    int i, k = 0, n = lire_vols(tab, MAX_VOLS);

    if (!chercher_personnel(id_membre, &p))
        return 0;
    maintenant(now);
    for (i = 0; i < n; i++)
        if (strcmp(tab[i].date_dep, now) > 0 && !est_affecte(id_membre, tab[i].id)
            && compter_fonction_vol(tab[i].id, p.fonction) < places_fonction(p.fonction)) {
            r[k] = tab[i];
            k++;
        }
    trier_vols(r, k);
    return k;
}

/* ===================== statistiques (option 1) ===================== */

int heures_totales(Personnel p)
{
    static Vol tab[MAX_VOLS];
    char now[17];
    int i, minutes = 0, n = planning(p.id, tab);

    maintenant(now);
    for (i = 0; i < n; i++)
        if (strcmp(tab[i].date_arr, now) <= 0)     /* seulement les vols arrives */
            minutes += duree_vol(tab[i]);
    return p.heures_vol + minutes / 60;
}

int taux_disponibilite(Personnel p)
{
    static Vol tab[MAX_VOLS];
    char jour[11];
    int i, j, occupe, libres = 0, n;
    time_t t = time(NULL), x;
    struct tm d;

    if (p.disponible == 0)
        return 0;
    n = planning(p.id, tab);
    for (j = 0; j < 30; j++) {
        d = *localtime(&t);
        d.tm_mday += j;                            /* mktime corrige les fins de mois */
        d.tm_isdst = -1;
        x = mktime(&d);
        strftime(jour, 11, "%Y-%m-%d", localtime(&x));
        occupe = 0;
        for (i = 0; i < n; i++)
            if (strncmp(tab[i].date_dep, jour, 10) <= 0 && strncmp(jour, tab[i].date_arr, 10) <= 0)
                occupe = 1;
        if (occupe == 0)
            libres++;
    }
    return libres * 100 / 30;
}

/* ===================== connexion ===================== */

/* une ligne : login;mot_de_passe;role */
int verifier_utilisateur(char *login, char *mdp, char *role)
{
    char l[30], m[30], r[20];
    int trouve = 0;
    FILE *f = fopen(FICHIER_USERS, "r");

    if (f == NULL)
        return -1;
    while (trouve == 0 && fscanf(f, " %29[^;];%29[^;];%19s", l, m, r) == 3)
        if (strcmp(l, login) == 0 && strcmp(m, mdp) == 0) {
            strcpy(role, r);
            trouve = 1;
        }
    fclose(f);
    return trouve;
}

/* #####################################################################
 * 2. ECRANS
 * ##################################################################### */

static GtkWidget *win_connexion = NULL, *win_admin = NULL, *win_fiche = NULL, *win_espace = NULL;
static int id_fiche = 0;                           /* 0 = nouveau membre */
static int id_connecte = 0;                        /* membre connecte */

/* ---------- petits outils ---------- */

#define VERT  "#4ade80"
#define JAUNE "#fbbf24"
#define ROUGE "#f87171"
#define GRIS  "#9ca3af"

static void lire_champ(GtkWidget *fen, const char *nom, char *dest, int taille)
{
    g_strlcpy(dest, gtk_entry_get_text(GTK_ENTRY(lookup_widget(fen, nom))), taille);
    g_strstrip(dest);
}

static void ecrire_champ(GtkWidget *fen, const char *nom, const char *texte)
{
    gtk_entry_set_text(GTK_ENTRY(lookup_widget(fen, nom)), texte);
}

static void ecrire_label(GtkWidget *fen, const char *nom, const char *texte)
{
    gtk_label_set_text(GTK_LABEL(lookup_widget(fen, nom)), texte);
}

/* message en vert (ok = 1) ou en rouge (ok = 0) */
static void message(GtkWidget *fen, const char *nom, int ok, const char *texte)
{
    GdkColor c;
    GtkWidget *l = lookup_widget(fen, nom);

    gdk_color_parse(ok ? VERT : ROUGE, &c);
    gtk_widget_modify_fg(l, GTK_STATE_NORMAL, &c);
    gtk_label_set_text(GTK_LABEL(l), texte);
}

static int lire_nombre(GtkWidget *fen, const char *nom)
{
    GtkWidget *s = lookup_widget(fen, nom);
    gtk_spin_button_update(GTK_SPIN_BUTTON(s));
    return gtk_spin_button_get_value_as_int(GTK_SPIN_BUTTON(s));
}

static void ecrire_nombre(GtkWidget *fen, const char *nom, int v)
{
    gtk_spin_button_set_value(GTK_SPIN_BUTTON(lookup_widget(fen, nom)), v);
}

static void lire_combo(GtkWidget *fen, const char *nom, char *dest, int taille)
{
    gchar *t = gtk_combo_box_get_active_text(GTK_COMBO_BOX(lookup_widget(fen, nom)));
    g_strlcpy(dest, t != NULL ? t : "", taille);
    g_free(t);
}

/* choisit la ligne de la combo qui contient ce texte */
static void choisir_combo(GtkWidget *fen, const char *nom, const char *texte)
{
    GtkComboBox *c = GTK_COMBO_BOX(lookup_widget(fen, nom));
    GtkTreeModel *m = gtk_combo_box_get_model(c);
    GtkTreeIter it;
    gboolean suite = gtk_tree_model_get_iter_first(m, &it);
    gchar *t;
    int i = 0, trouve = -1;

    while (suite) {
        gtk_tree_model_get(m, &it, 0, &t, -1);
        if (t != NULL && strcmp(t, texte) == 0)
            trouve = i;
        g_free(t);
        i++;
        suite = gtk_tree_model_iter_next(m, &it);
    }
    gtk_combo_box_set_active(c, trouve);
}

static void vider_combo(GtkWidget *fen, const char *nom)
{
    gtk_list_store_clear(GTK_LIST_STORE(gtk_combo_box_get_model(GTK_COMBO_BOX(lookup_widget(fen, nom)))));
}

/* ajoute une colonne ; couleur = numero de la colonne qui contient la couleur du texte, -1 = aucune */
static void colonne(GtkWidget *tv, const char *titre, int num, int couleur)
{
    GtkCellRenderer *r = gtk_cell_renderer_text_new();
    GtkTreeViewColumn *col = gtk_tree_view_column_new_with_attributes(titre, r, "text", num, NULL);

    if (couleur != -1)
        gtk_tree_view_column_add_attribute(col, r, "foreground", couleur);
    gtk_tree_view_column_set_sort_column_id(col, num);
    gtk_tree_view_column_set_resizable(col, TRUE);
    gtk_tree_view_append_column(GTK_TREE_VIEW(tv), col);
}

/* une date ou une duree affichee se trie avec une autre colonne, cachee */
static void trier_avec(GtkWidget *tv, int position, int num)
{
    gtk_tree_view_column_set_sort_column_id(gtk_tree_view_get_column(GTK_TREE_VIEW(tv), position), num);
}

/* met le nouveau contenu en gardant le tri choisi par l'utilisateur */
static void poser_liste(GtkWidget *tv, GtkListStore *store)
{
    GtkTreeModel *ancien = gtk_tree_view_get_model(GTK_TREE_VIEW(tv));
    GtkSortType ordre;
    gint col;

    if (ancien != NULL && gtk_tree_sortable_get_sort_column_id(GTK_TREE_SORTABLE(ancien), &col, &ordre))
        gtk_tree_sortable_set_sort_column_id(GTK_TREE_SORTABLE(store), col, ordre);
    gtk_tree_view_set_model(GTK_TREE_VIEW(tv), GTK_TREE_MODEL(store));
    g_object_unref(store);
}

/* nombre entier de la colonne "num" sur la ligne choisie ; 0 si rien n'est choisi */
static int ligne_choisie(GtkWidget *tv, int num)
{
    GtkTreeModel *m;
    GtkTreeIter it;
    int v = 0;

    if (gtk_tree_selection_get_selected(gtk_tree_view_get_selection(GTK_TREE_VIEW(tv)), &m, &it))
        gtk_tree_model_get(m, &it, num, &v, -1);
    return v;
}

static int confirmer(GtkWidget *fen, const char *question, const char *detail, const char *bouton)
{
    GtkWidget *b, *d = gtk_message_dialog_new(GTK_WINDOW(fen), GTK_DIALOG_MODAL, GTK_MESSAGE_WARNING, GTK_BUTTONS_NONE, "%s", question);
    int r;

    gtk_message_dialog_format_secondary_text(GTK_MESSAGE_DIALOG(d), "%s", detail);
    gtk_window_set_title(GTK_WINDOW(d), "Confirmation");
    gtk_dialog_add_button(GTK_DIALOG(d), "Annuler", GTK_RESPONSE_NO);
    b = gtk_dialog_add_button(GTK_DIALOG(d), bouton, GTK_RESPONSE_YES);
    gtk_widget_set_name(b, "admin_btn_supprimer_confirmer");       /* rouge dans gtkrc */
    gtk_dialog_set_default_response(GTK_DIALOG(d), GTK_RESPONSE_NO);
    r = gtk_dialog_run(GTK_DIALOG(d));
    gtk_widget_destroy(d);
    return r == GTK_RESPONSE_YES;
}

/* bouton du menu de la page ouverte : fond bleu */
static void menu_actif(GtkWidget *fen, const char *noms[], int n, int actif)
{
    int i;
    GdkColor bleu;
    GtkWidget *b;

    gdk_color_parse("#1d6fe8", &bleu);
    for (i = 0; i < n; i++) {
        b = lookup_widget(fen, noms[i]);
        gtk_button_set_relief(GTK_BUTTON(b), i == actif ? GTK_RELIEF_NORMAL : GTK_RELIEF_NONE);
        gtk_widget_modify_bg(b, GTK_STATE_NORMAL, i == actif ? &bleu : NULL);
        gtk_widget_modify_bg(b, GTK_STATE_PRELIGHT, i == actif ? &bleu : NULL);
    }
}

/* "2027-01-29 10:00" -> "29/01/2027 10:00" */
static void date_affichee(char *d, char *out)
{
    sprintf(out, "%.2s/%.2s/%.4s %.5s", d + 8, d + 5, d, d + 11);
}

/* ---------- connexion ---------- */

void connexion_ouvrir(void)
{
    if (win_connexion == NULL)
        win_connexion = create_window_connexion();
    ecrire_champ(win_connexion, "cnx_entry_mdp", "");
    ecrire_label(win_connexion, "cnx_message", "");
    gtk_widget_show(win_connexion);
    gtk_widget_grab_focus(lookup_widget(win_connexion, "cnx_entry_login"));
}

void connexion_valider(void)
{
    char login[30], mdp[30], role[20];
    Personnel p;
    int r;

    lire_champ(win_connexion, "cnx_entry_login", login, 30);
    lire_champ(win_connexion, "cnx_entry_mdp", mdp, 30);
    if (login[0] == '\0' || mdp[0] == '\0') {
        message(win_connexion, "cnx_message", 0, "Saisissez votre identifiant et votre mot de passe");
        return;
    }
    r = verifier_utilisateur(login, mdp, role);
    if (r == -1)
        message(win_connexion, "cnx_message", 0, "Impossible d'ouvrir users.txt");
    else if (r == 0)
        message(win_connexion, "cnx_message", 0, "Identifiant ou mot de passe incorrect");
    else if (strcmp(role, "admin") == 0) {
        gtk_widget_hide(win_connexion);
        admin_ouvrir();
    }
    else if (strcmp(role, "personnel") != 0)
        message(win_connexion, "cnx_message", 0, "Ce compte n'a pas accès à ce module");
    else if (chercher_login(login, &p) == 0)
        message(win_connexion, "cnx_message", 0, "Aucune fiche ne correspond à ce login");
    else {
        gtk_widget_hide(win_connexion);
        espace_ouvrir(p);
    }
}

void connexion_fermee(void)
{
    win_connexion = NULL;
    gtk_main_quit();
}

/* ---------- administrateur : liste ---------- */

enum { COL_ID, COL_NOM, COL_PRENOM, COL_FONCTION, COL_BASE,
       COL_DISPO, COL_HEURES, COL_COULEUR, NB_COL };

/* remplit le tableau avec la recherche et les filtres de l'ecran */
void afficher_personnel(GtkWidget *treeview)
{
    static Personnel tab[MAX_PERSONNEL];
    GtkListStore *store;
    GtkTreeIter iter;
    const char *titres[COL_COULEUR] = { "ID", "Nom", "Prénom", "Fonction",
                                        "Base d'attache", "Disponibilité",
                                        "Heures de vol" };
    char mot[60], fonction[30] = "", base[30] = "", compte[40];
    int i, n, dispo;

    /* les colonnes ne sont créées qu'une seule fois */
    if (gtk_tree_view_get_model(GTK_TREE_VIEW(treeview)) == NULL)
        for (i = 0; i < COL_COULEUR; i++)
            colonne(treeview, titres[i], i, i == COL_DISPO ? COL_COULEUR : -1);

    lire_champ(win_admin, "admin_entry_recherche", mot, 60);
    if (gtk_combo_box_get_active(GTK_COMBO_BOX(lookup_widget(win_admin, "admin_combo_fonction"))) > 0)
        lire_combo(win_admin, "admin_combo_fonction", fonction, 30);
    if (gtk_combo_box_get_active(GTK_COMBO_BOX(lookup_widget(win_admin, "admin_combo_base"))) > 0)
        lire_combo(win_admin, "admin_combo_base", base, 30);
    i = gtk_combo_box_get_active(GTK_COMBO_BOX(lookup_widget(win_admin, "admin_combo_dispo")));
    dispo = i == 1 ? 1 : i == 2 ? 0 : -1;          /* Tous, Disponible, Indisponible */

    n = rechercher_personnel(mot, fonction, base, dispo, tab);
    store = gtk_list_store_new(NB_COL, G_TYPE_INT, G_TYPE_STRING,
                               G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                               G_TYPE_STRING, G_TYPE_INT, G_TYPE_STRING);
    for (i = 0; i < n; i++) {
        gtk_list_store_append(store, &iter);
        gtk_list_store_set(store, &iter,
                           COL_ID, tab[i].id,
                           COL_NOM, tab[i].nom,
                           COL_PRENOM, tab[i].prenom,
                           COL_FONCTION, tab[i].fonction,
                           COL_BASE, tab[i].base,
                           COL_DISPO, tab[i].disponible ? "Disponible" : "Indisponible",
                           COL_HEURES, heures_totales(tab[i]),
                           COL_COULEUR, tab[i].disponible ? VERT : GRIS,
                           -1);
    }
    poser_liste(treeview, store);
    sprintf(compte, n == 0 ? "Aucun membre trouvé" : n == 1 ? "%d membre" : "%d membres", n);
    ecrire_label(win_admin, "admin_label_compte", compte);
}

static void rafraichir_personnel(void)
{
    afficher_personnel(lookup_widget(win_admin, "admin_treeview_personnel"));
}

void admin_reinitialiser(void)
{
    ecrire_champ(win_admin, "admin_entry_recherche", "");
    gtk_combo_box_set_active(GTK_COMBO_BOX(lookup_widget(win_admin, "admin_combo_fonction")), 0);
    gtk_combo_box_set_active(GTK_COMBO_BOX(lookup_widget(win_admin, "admin_combo_base")), 0);
    gtk_combo_box_set_active(GTK_COMBO_BOX(lookup_widget(win_admin, "admin_combo_dispo")), 0);
    ecrire_label(win_admin, "admin_message", "");
    rafraichir_personnel();
}

void admin_supprimer(void)
{
    char question[120], txt[120];
    Personnel p;
    int id = ligne_choisie(lookup_widget(win_admin, "admin_treeview_personnel"), COL_ID);

    if (id == 0 || !chercher_personnel(id, &p)) {
        message(win_admin, "admin_message", 0, "Choisissez d'abord un membre dans la liste");
        return;
    }
    sprintf(question, "Supprimer %s %s ?", p.prenom, p.nom);
    if (!confirmer(win_admin, question, "Ses licences et ses affectations aux vols seront aussi supprimées.", "Supprimer"))
        return;
    if (supprimer_personnel(id) != 1) {
        message(win_admin, "admin_message", 0, "Suppression impossible : personnel.txt inaccessible");
        return;
    }
    rafraichir_personnel();
    sprintf(txt, "%s %s a été supprimé(e)", p.prenom, p.nom);
    message(win_admin, "admin_message", 1, txt);
}

/* ---------- administrateur : fiche ---------- */

void fiche_ouvrir(int modifier)
{
    Personnel p;
    char titre[100];

    if (win_fiche != NULL)
        return;
    id_fiche = 0;
    if (modifier) {
        id_fiche = ligne_choisie(lookup_widget(win_admin, "admin_treeview_personnel"), COL_ID);
        if (id_fiche == 0 || !chercher_personnel(id_fiche, &p)) {
            message(win_admin, "admin_message", 0, "Choisissez d'abord un membre dans la liste");
            return;
        }
    }
    ecrire_label(win_admin, "admin_message", "");
    win_fiche = create_window_fiche();
    gtk_window_set_transient_for(GTK_WINDOW(win_fiche), GTK_WINDOW(win_admin));
    if (modifier) {
        sprintf(titre, "Modifier %s %s (ID %d)", p.prenom, p.nom, p.id);
        ecrire_champ(win_fiche, "fiche_entry_nom", p.nom);
        ecrire_champ(win_fiche, "fiche_entry_prenom", p.prenom);
        ecrire_nombre(win_fiche, "fiche_jour", p.jour);
        ecrire_nombre(win_fiche, "fiche_mois", p.mois);
        ecrire_nombre(win_fiche, "fiche_annee", p.annee);
        ecrire_champ(win_fiche, "fiche_entry_tel", p.telephone);
        ecrire_champ(win_fiche, "fiche_entry_email", p.email);
        ecrire_champ(win_fiche, "fiche_entry_login", p.login);
        choisir_combo(win_fiche, "fiche_combo_fonction", p.fonction);
        choisir_combo(win_fiche, "fiche_combo_base", p.base);
        ecrire_nombre(win_fiche, "fiche_spin_heures", p.heures_vol);
        gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(win_fiche,
                                     p.disponible ? "fiche_radio_dispo" : "fiche_radio_indispo")), TRUE);
    }
    else
        sprintf(titre, "Nouveau membre (ID %d)", nouvel_id());
    ecrire_label(win_fiche, "fiche_titre", titre);
    g_signal_connect(win_fiche, "destroy", G_CALLBACK(gtk_widget_destroyed), &win_fiche);
    gtk_widget_show(win_fiche);
}

void fiche_enregistrer(void)
{
    Personnel p;
    char msg[120], txt[120];
    int r;

    memset(&p, 0, sizeof p);
    lire_champ(win_fiche, "fiche_entry_nom", p.nom, sizeof p.nom);
    lire_champ(win_fiche, "fiche_entry_prenom", p.prenom, sizeof p.prenom);
    p.jour = lire_nombre(win_fiche, "fiche_jour");
    p.mois = lire_nombre(win_fiche, "fiche_mois");
    p.annee = lire_nombre(win_fiche, "fiche_annee");
    lire_champ(win_fiche, "fiche_entry_tel", p.telephone, sizeof p.telephone);
    lire_champ(win_fiche, "fiche_entry_email", p.email, sizeof p.email);
    lire_champ(win_fiche, "fiche_entry_login", p.login, sizeof p.login);
    lire_combo(win_fiche, "fiche_combo_fonction", p.fonction, sizeof p.fonction);
    lire_combo(win_fiche, "fiche_combo_base", p.base, sizeof p.base);
    p.heures_vol = lire_nombre(win_fiche, "fiche_spin_heures");
    p.disponible = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(win_fiche, "fiche_radio_dispo")));
    p.id = id_fiche != 0 ? id_fiche : nouvel_id();

    /* les lettres accentuees prennent 2 octets : le nom peut depasser 29 octets */
    if (strlen(gtk_entry_get_text(GTK_ENTRY(lookup_widget(win_fiche, "fiche_entry_nom")))) > 29
        || strlen(gtk_entry_get_text(GTK_ENTRY(lookup_widget(win_fiche, "fiche_entry_prenom")))) > 29) {
        message(win_fiche, "fiche_message", 0, "Nom ou prénom trop long");
        return;
    }
    if (!verifier_personnel(p, msg)) {
        message(win_fiche, "fiche_message", 0, msg);
        return;
    }
    r = id_fiche != 0 ? modifier_personnel(p) : ajouter_personnel(p);
    if (r != 1) {
        message(win_fiche, "fiche_message", 0, "Enregistrement impossible : personnel.txt inaccessible");
        return;
    }
    sprintf(txt, id_fiche != 0 ? "La fiche de %s %s est à jour" : "%s %s a été ajouté(e)", p.prenom, p.nom);
    fiche_fermer();
    rafraichir_personnel();
    message(win_admin, "admin_message", 1, txt);
}

void fiche_fermer(void)
{
    if (win_fiche != NULL)
        gtk_widget_destroy(win_fiche);
}

/* ---------- administrateur : licences ---------- */

enum { LIC_ID, LIC_MEMBRE, LIC_TYPE, LIC_NUMERO, LIC_DATE, LIC_JOURS, LIC_ETAT, LIC_COULEUR, NB_LIC };

/* combo box DYNAMIQUE : les membres lus dans personnel.txt, "3 - Yassine Gharbi" */
static void remplir_combo_membres(void)
{
    static Personnel tab[MAX_PERSONNEL];
    char txt[80];
    int i, n = lire_personnel(tab, MAX_PERSONNEL);

    vider_combo(win_admin, "lic_combo_membre");
    for (i = 0; i < n; i++) {
        sprintf(txt, "%d - %s %s", tab[i].id, tab[i].prenom, tab[i].nom);
        gtk_combo_box_append_text(GTK_COMBO_BOX(lookup_widget(win_admin, "lic_combo_membre")), txt);
    }
}

void afficher_licences(void)
{
    static Licence tab[MAX_LICENCES];
    const char *titres[LIC_COULEUR] = { "ID", "Membre", "Type", "Numéro", "Expire le", "Jours restants", "État" };
    const char *etats[3] = { "Expirée", "Bientôt expirée", "Valide" }, *couleurs[3] = { ROUGE, JAUNE, VERT };
    GtkWidget *tv = lookup_widget(win_admin, "lic_treeview");
    GtkListStore *store;
    GtkTreeIter it;
    Personnel p;
    char nom[70], date[40], txt[60];
    int i, e, n = lire_licences(tab, MAX_LICENCES), k;
    int alertes = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(win_admin, "lic_check_alertes")));

    if (gtk_tree_view_get_model(GTK_TREE_VIEW(tv)) == NULL)
        for (i = 0; i < LIC_COULEUR; i++)
            colonne(tv, titres[i], i, i == LIC_ETAT ? LIC_COULEUR : -1);
    trier_avec(tv, LIC_DATE, LIC_JOURS);
    store = gtk_list_store_new(NB_LIC, G_TYPE_INT, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                               G_TYPE_STRING, G_TYPE_INT, G_TYPE_STRING, G_TYPE_STRING);
    for (e = 0; e <= (alertes ? 1 : 2); e++)       /* les expirees en premier */
        for (i = 0; i < n; i++) {
            if (etat_licence(tab[i]) != e || !chercher_personnel(tab[i].id_membre, &p))
                continue;
            sprintf(nom, "%s %s", p.prenom, p.nom);
            sprintf(date, "%02d/%02d/%04d", tab[i].jour, tab[i].mois, tab[i].annee);
            gtk_list_store_append(store, &it);
            gtk_list_store_set(store, &it, LIC_ID, p.id, LIC_MEMBRE, nom, LIC_TYPE, tab[i].type,
                               LIC_NUMERO, tab[i].numero, LIC_DATE, date,
                               LIC_JOURS, jours_restants(tab[i].jour, tab[i].mois, tab[i].annee),
                               LIC_ETAT, etats[e], LIC_COULEUR, couleurs[e], -1);
        }
    poser_liste(tv, store);
    k = nombre_alertes();
    sprintf(txt, k > 1 ? "%d licences à renouveler" : "%d licence à renouveler", k);
    ecrire_label(win_admin, "lic_label_compte", txt);
}

/* clic sur une ligne : elle passe dans le formulaire du bas */
void licence_choisie(void)
{
    GtkTreeModel *m;
    GtkTreeIter it;
    gchar *nom, *type, *numero, *date;
    char txt[90];
    int id, j, mo, a;

    if (!gtk_tree_selection_get_selected(gtk_tree_view_get_selection(GTK_TREE_VIEW(lookup_widget(win_admin, "lic_treeview"))), &m, &it))
        return;
    gtk_tree_model_get(m, &it, LIC_ID, &id, LIC_MEMBRE, &nom, LIC_TYPE, &type, LIC_NUMERO, &numero, LIC_DATE, &date, -1);
    g_snprintf(txt, sizeof txt, "%d - %s", id, nom);
    choisir_combo(win_admin, "lic_combo_membre", txt);
    choisir_combo(win_admin, "lic_combo_type", type);
    ecrire_champ(win_admin, "lic_entry_numero", numero);
    if (sscanf(date, "%d/%d/%d", &j, &mo, &a) == 3) {
        ecrire_nombre(win_admin, "lic_jour", j);
        ecrire_nombre(win_admin, "lic_mois", mo);
        ecrire_nombre(win_admin, "lic_annee", a);
    }
    g_free(nom);
    g_free(type);
    g_free(numero);
    g_free(date);
}

/* formulaire -> structure ; 0 si le membre ou le type n'est pas choisi */
static int lire_licence_ecran(Licence *l)
{
    char membre[90];

    memset(l, 0, sizeof *l);
    lire_combo(win_admin, "lic_combo_membre", membre, 90);
    lire_combo(win_admin, "lic_combo_type", l->type, sizeof l->type);
    if (sscanf(membre, "%d", &l->id_membre) != 1 || l->type[0] == '\0') {
        message(win_admin, "admin_message", 0, "Choisissez un membre et un type de licence");
        return 0;
    }
    return 1;
}

void licence_enregistrer(void)
{
    Licence l;

    if (!lire_licence_ecran(&l))
        return;
    lire_champ(win_admin, "lic_entry_numero", l.numero, sizeof l.numero);
    l.jour = lire_nombre(win_admin, "lic_jour");
    l.mois = lire_nombre(win_admin, "lic_mois");
    l.annee = lire_nombre(win_admin, "lic_annee");
    if (strlen(l.numero) < 3 || strchr(l.numero, ';') != NULL) {
        message(win_admin, "admin_message", 0, "Numéro invalide : 3 caractères minimum");
        return;
    }
    if (!date_valide(l.jour, l.mois, l.annee)) {
        message(win_admin, "admin_message", 0, "Cette date d'expiration n'existe pas");
        return;
    }
    if (enregistrer_licence(l) != 1) {
        message(win_admin, "admin_message", 0, "Enregistrement impossible : licences.txt inaccessible");
        return;
    }
    afficher_licences();
    message(win_admin, "admin_message", 1, "Licence enregistrée");
}

void licence_supprimer(void)
{
    Licence l;
    int r;

    if (!lire_licence_ecran(&l))
        return;
    if (!confirmer(win_admin, "Supprimer cette licence ?", l.type, "Supprimer"))
        return;
    r = supprimer_licence(l.id_membre, l.type);
    if (r == 1)
        afficher_licences();
    message(win_admin, "admin_message", r == 1, r == 1 ? "Licence supprimée" : "Ce membre n'a pas de licence de ce type");
}

/* ---------- administrateur : statistiques ---------- */

static void barre(const char *code, int i, int nb, int total)
{
    char nom[40], txt[30];

    sprintf(nom, "stat_barre_%s%d", code, i);
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(lookup_widget(win_admin, nom)), total > 0 ? (double) nb / total : 0);
    sprintf(nom, "stat_nb_%s%d", code, i);
    sprintf(txt, "%d (%d %%)", nb, total > 0 ? (nb * 100 + total / 2) / total : 0);
    ecrire_label(win_admin, nom, txt);
}

static void afficher_stats(void)
{
    static Personnel tab[MAX_PERSONNEL];
    static Vol vols[MAX_VOLS];
    const char *titres[6] = { "ID", "Membre", "Fonction", "Vols affectés", "Heures de vol", "Disponibilité sur 30 jours (%)" };
    GtkWidget *tv = lookup_widget(win_admin, "stat_treeview");
    GtkListStore *store;
    GtkTreeIter it;
    char nom[70], txt[30];
    int fct[NB_FONCTIONS] = { 0 }, base[NB_BASES] = { 0 };
    int i, j, h, dispo = 0, heures = 0, n = lire_personnel(tab, MAX_PERSONNEL);

    if (gtk_tree_view_get_model(GTK_TREE_VIEW(tv)) == NULL)
        for (i = 0; i < 6; i++)
            colonne(tv, titres[i], i, -1);
    store = gtk_list_store_new(6, G_TYPE_INT, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_INT, G_TYPE_INT, G_TYPE_INT);
    for (i = 0; i < n; i++) {
        h = heures_totales(tab[i]);
        heures += h;
        dispo += tab[i].disponible;
        for (j = 0; j < NB_FONCTIONS; j++)
            if (strcmp(tab[i].fonction, FONCTIONS[j]) == 0)
                fct[j]++;
        for (j = 0; j < NB_BASES; j++)
            if (strcmp(tab[i].base, BASES[j]) == 0)
                base[j]++;
        sprintf(nom, "%s %s", tab[i].prenom, tab[i].nom);
        gtk_list_store_append(store, &it);
        gtk_list_store_set(store, &it, 0, tab[i].id, 1, nom, 2, tab[i].fonction,
                           3, planning(tab[i].id, vols), 4, h, 5, taux_disponibilite(tab[i]), -1);
    }
    poser_liste(tv, store);
    for (j = 0; j < NB_FONCTIONS; j++)
        barre("fct", j, fct[j], n);
    for (j = 0; j < NB_BASES; j++)
        barre("base", j, base[j], n);
    sprintf(txt, "%d", n);
    ecrire_label(win_admin, "stat_val1", txt);
    sprintf(txt, "%d", dispo);
    ecrire_label(win_admin, "stat_val2", txt);
    sprintf(txt, "%d h", heures);
    ecrire_label(win_admin, "stat_val3", txt);
    sprintf(txt, "%d", nombre_alertes());
    ecrire_label(win_admin, "stat_val4", txt);
}

/* ---------- administrateur : ouverture, pages, fermeture ---------- */

void admin_page(int page)
{
    const char *menus[] = { "admin_menu_personnel", "admin_menu_licences", "admin_menu_stats" };
    const char *titres[] = { "Gestion du personnel navigant", "Licences et qualifications", "Statistiques du personnel" };

    menu_actif(win_admin, menus, 3, page);
    ecrire_label(win_admin, "admin_titre", titres[page]);
    ecrire_label(win_admin, "admin_message", "");
    if (page == 0)
        rafraichir_personnel();
    else if (page == 1) {
        remplir_combo_membres();
        afficher_licences();
    }
    else
        afficher_stats();
    gtk_notebook_set_current_page(GTK_NOTEBOOK(lookup_widget(win_admin, "admin_notebook")), page);
}

void admin_ouvrir(void)
{
    char txt[80];
    int k = nombre_alertes();

    win_admin = create_window_admin_personnel();
    gtk_combo_box_set_active(GTK_COMBO_BOX(lookup_widget(win_admin, "lic_combo_type")), 0);
    admin_reinitialiser();
    admin_page(0);
    if (k > 0) {                                   /* alerte automatique */
        sprintf(txt, k > 1 ? "Attention : %d licences à renouveler (voir Licences)" : "Attention : %d licence à renouveler (voir Licences)", k);
        message(win_admin, "admin_message", 0, txt);
    }
    gtk_widget_show(win_admin);
}

void admin_fermee(void)
{
    fiche_fermer();
    win_admin = NULL;
    connexion_ouvrir();
}

/* ---------- espace du personnel ---------- */

enum { VOL_ID, VOL_NUMERO, VOL_DEPART, VOL_ARRIVEE, VOL_DECOLLAGE, VOL_ATTERRISSAGE, VOL_DUREE, VOL_INFO, VOL_COULEUR,
       VOL_TRI_DEP, VOL_TRI_ARR, VOL_TRI_DUREE, NB_VOL };

static GtkListStore *liste_vols(GtkWidget *tv, const char *derniere)
{
    const char *titres[] = { "", "Vol", "Départ", "Arrivée", "Décollage", "Atterrissage", "Durée" };
    int i;

    if (gtk_tree_view_get_model(GTK_TREE_VIEW(tv)) == NULL) {
        for (i = VOL_NUMERO; i <= VOL_DUREE; i++)  /* VOL_ID reste cache */
            colonne(tv, titres[i], i, -1);
        colonne(tv, derniere, VOL_INFO, VOL_COULEUR);
        trier_avec(tv, VOL_DECOLLAGE - 1, VOL_TRI_DEP);     /* - 1 : la colonne VOL_ID n'est pas affichee */
        trier_avec(tv, VOL_ATTERRISSAGE - 1, VOL_TRI_ARR);
        trier_avec(tv, VOL_DUREE - 1, VOL_TRI_DUREE);
    }
    return gtk_list_store_new(NB_VOL, G_TYPE_INT, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                              G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING, G_TYPE_STRING,
                              G_TYPE_STRING, G_TYPE_STRING, G_TYPE_INT);
}

static void ajouter_ligne_vol(GtkListStore *store, Vol v, const char *info, const char *couleur)
{
    GtkTreeIter it;
    char d1[20], d2[20], duree[20];
    int m = duree_vol(v);

    date_affichee(v.date_dep, d1);
    date_affichee(v.date_arr, d2);
    sprintf(duree, "%dh%02d", m / 60, m % 60);
    gtk_list_store_append(store, &it);
    gtk_list_store_set(store, &it, VOL_ID, v.id, VOL_NUMERO, v.numero, VOL_DEPART, v.depart, VOL_ARRIVEE, v.arrivee,
                       VOL_DECOLLAGE, d1, VOL_ATTERRISSAGE, d2, VOL_DUREE, duree, VOL_INFO, info, VOL_COULEUR, couleur,
                       VOL_TRI_DEP, v.date_dep, VOL_TRI_ARR, v.date_arr, VOL_TRI_DUREE, m, -1);
}

/* vols a venir d'abord, puis les vols effectues */
static void afficher_planning(void)
{
    static Vol tab[MAX_VOLS];
    GtkWidget *tv = lookup_widget(win_espace, "pers_treeview_planning");
    GtkListStore *store = liste_vols(tv, "État");
    Personnel p;
    char now[17], txt[80];
    int i, avenir = 0, n = planning(id_connecte, tab);

    maintenant(now);
    for (i = 0; i < n; i++)
        if (strcmp(tab[i].date_arr, now) > 0) {
            ajouter_ligne_vol(store, tab[i], strcmp(tab[i].date_dep, now) > 0 ? "Confirmé" : "En vol", VERT);
            avenir++;
        }
    for (i = n - 1; i >= 0; i--)
        if (strcmp(tab[i].date_arr, now) <= 0)
            ajouter_ligne_vol(store, tab[i], "Effectué", GRIS);
    poser_liste(tv, store);
    if (chercher_personnel(id_connecte, &p)) {
        sprintf(txt, "Vols à venir : %d   |   Heures de vol : %d h", avenir, heures_totales(p));
        ecrire_label(win_espace, "pers_label_heures", txt);
    }
}

/* combo box DYNAMIQUE : les destinations des vols disponibles */
static void remplir_combo_destinations(void)
{
    static Vol tab[MAX_VOLS];
    GtkComboBox *c = GTK_COMBO_BOX(lookup_widget(win_espace, "pers_combo_dest"));
    int i, j, deja, n = vols_disponibles(id_connecte, tab);

    vider_combo(win_espace, "pers_combo_dest");
    gtk_combo_box_append_text(c, "Toutes");
    for (i = 0; i < n; i++) {
        deja = 0;
        for (j = 0; j < i; j++)
            if (strcmp(tab[j].arrivee, tab[i].arrivee) == 0)
                deja = 1;
        if (!deja)
            gtk_combo_box_append_text(c, tab[i].arrivee);
    }
    gtk_combo_box_set_active(c, 0);
}

void afficher_vols(void)
{
    static Vol tab[MAX_VOLS];
    GtkWidget *tv = lookup_widget(win_espace, "pers_treeview_vols");
    GtkListStore *store = liste_vols(tv, "Places pour vous");
    Personnel p;
    char mot[60], cle[60], dest[41] = "", texte[110], bas[110], info[20], txt[40];
    int i, k = 0, n = vols_disponibles(id_connecte, tab);

    chercher_personnel(id_connecte, &p);
    lire_champ(win_espace, "pers_entry_ville", mot, 60);
    minuscules(mot, cle, 60);
    if (gtk_combo_box_get_active(GTK_COMBO_BOX(lookup_widget(win_espace, "pers_combo_dest"))) > 0)
        lire_combo(win_espace, "pers_combo_dest", dest, 41);
    for (i = 0; i < n; i++) {
        sprintf(texte, "%s %s %s", tab[i].numero, tab[i].depart, tab[i].arrivee);
        minuscules(texte, bas, 110);
        if (strstr(bas, cle) == NULL || (dest[0] != '\0' && strcmp(dest, tab[i].arrivee) != 0))
            continue;
        sprintf(info, "%d", places_fonction(p.fonction) - compter_fonction_vol(tab[i].id, p.fonction));
        ajouter_ligne_vol(store, tab[i], info, VERT);
        k++;
    }
    poser_liste(tv, store);
    sprintf(txt, k == 0 ? "Aucun vol trouvé" : k == 1 ? "%d vol disponible" : "%d vols disponibles", k);
    ecrire_label(win_espace, "pers_label_vols", txt);
}

void espace_reinitialiser(void)
{
    ecrire_champ(win_espace, "pers_entry_ville", "");
    remplir_combo_destinations();
    afficher_vols();
}

void espace_affecter(void)
{
    int code, id = ligne_choisie(lookup_widget(win_espace, "pers_treeview_vols"), VOL_ID);

    if (id == 0) {
        message(win_espace, "pers_message", 0, "Choisissez d'abord un vol dans la liste");
        return;
    }
    code = affecter_vol(id_connecte, id);
    if (code == 1)
        afficher_vols();
    message(win_espace, "pers_message", code == 1, message_affectation(code));
}

void espace_retirer(void)
{
    char now[17], txt[60];
    Vol v;
    int id = ligne_choisie(lookup_widget(win_espace, "pers_treeview_planning"), VOL_ID);

    if (id == 0 || !chercher_vol(id, &v)) {
        message(win_espace, "pers_message", 0, "Choisissez d'abord un vol dans la liste");
        return;
    }
    maintenant(now);
    if (strcmp(v.date_dep, now) <= 0) {
        message(win_espace, "pers_message", 0, "Ce vol est déjà parti");
        return;
    }
    sprintf(txt, "Vous retirer du vol %s ?", v.numero);
    if (!confirmer(win_espace, txt, "Votre place sera proposée à un autre membre.", "Se retirer"))
        return;
    if (retirer_affectation(id_connecte, id) != 1) {
        message(win_espace, "pers_message", 0, "Impossible d'ouvrir affectations.txt");
        return;
    }
    afficher_planning();
    sprintf(txt, "Vous n'êtes plus sur le vol %s", v.numero);
    message(win_espace, "pers_message", 1, txt);
}

static void afficher_coordonnees(void)
{
    const char *etats[] = { "Aucune licence saisie", "Expirée", "Bientôt expirée", "Valides" };
    Personnel p;
    char txt[40];

    if (!chercher_personnel(id_connecte, &p))
        return;
    sprintf(txt, "%d", p.id);
    ecrire_label(win_espace, "pers_val_id", txt);
    ecrire_label(win_espace, "pers_val_nom", p.nom);
    ecrire_label(win_espace, "pers_val_prenom", p.prenom);
    sprintf(txt, "%02d/%02d/%04d", p.jour, p.mois, p.annee);
    ecrire_label(win_espace, "pers_val_naiss", txt);
    ecrire_label(win_espace, "pers_val_fonction", p.fonction);
    ecrire_label(win_espace, "pers_val_base", p.base);
    ecrire_label(win_espace, "pers_val_licence", etats[etat_membre(p.id) + 1]);
    ecrire_champ(win_espace, "pers_entry_tel", p.telephone);
    ecrire_champ(win_espace, "pers_entry_email", p.email);
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(lookup_widget(win_espace, "pers_check_dispo")), p.disponible);
}

void espace_enregistrer(void)
{
    Personnel p;
    char msg[120];

    if (!chercher_personnel(id_connecte, &p)) {
        message(win_espace, "pers_message", 0, "Votre fiche est introuvable");
        return;
    }
    lire_champ(win_espace, "pers_entry_tel", p.telephone, sizeof p.telephone);
    lire_champ(win_espace, "pers_entry_email", p.email, sizeof p.email);
    p.disponible = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(lookup_widget(win_espace, "pers_check_dispo")));
    if (!verifier_personnel(p, msg)) {
        message(win_espace, "pers_message", 0, msg);
        return;
    }
    if (modifier_personnel(p) != 1)
        message(win_espace, "pers_message", 0, "Enregistrement impossible : personnel.txt inaccessible");
    else
        message(win_espace, "pers_message", 1, "Vos coordonnées sont enregistrées");
}

void espace_page(int page)
{
    const char *menus[] = { "pers_menu_planning", "pers_menu_vols", "pers_menu_coord" };
    const char *titres[] = { "Mon planning", "Vols disponibles", "Mes coordonnées" };

    menu_actif(win_espace, menus, 3, page);
    ecrire_label(win_espace, "pers_titre", titres[page]);
    ecrire_label(win_espace, "pers_message", "");
    if (page == 0)
        afficher_planning();
    else if (page == 1)
        espace_reinitialiser();
    else
        afficher_coordonnees();
    gtk_notebook_set_current_page(GTK_NOTEBOOK(lookup_widget(win_espace, "pers_notebook")), page);
}

void espace_ouvrir(Personnel p)
{
    char txt[100];
    int e = etat_membre(p.id);

    id_connecte = p.id;
    win_espace = create_window_personnel();
    sprintf(txt, "%s %s - %s", p.prenom, p.nom, p.fonction);
    ecrire_label(win_espace, "pers_label_user", txt);
    espace_page(0);
    if (e != 2)                                    /* alerte automatique */
        message(win_espace, "pers_message", 0, e == 1 ? "Attention : une de vos licences expire bientôt"
                : e == 0 ? "Attention : une de vos licences est expirée" : "Aucune licence saisie : contactez l'administrateur");
    gtk_widget_show(win_espace);
}

void espace_fermee(void)
{
    win_espace = NULL;
    id_connecte = 0;
    connexion_ouvrir();
}
