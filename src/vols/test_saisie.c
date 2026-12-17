
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define TAILLE 128
#define MAX_BASE 20

static const char *COMPAGNIES[] = { "Tunisair", "Nouvelair", "Air France",
    "Turkish Airlines", "Lufthansa", "Emirates", "Qatar Airways" };
#define NB_COMPAGNIES 7
static const char *STATUTS[] = { "Prevu", "A l'heure", "Retarde", "Annule" };
#define NB_STATUTS 4
static const char *MOIS[] = { "janvier", "fevrier", "mars", "avril", "mai", "juin",
    "juillet", "aout", "septembre", "octobre", "novembre", "decembre" };

typedef struct { const char *code; const char *nom; const char *ville; const char *pays; int ouvert; } Aeroport;
static const Aeroport AEROPORTS[] = {
    { "TUN", "Tunis-Carthage", "Tunis",      "Tunisie", 1 },
    { "MIR", "Monastir",       "Monastir",   "Tunisie", 1 },
    { "DJE", "Djerba",         "Djerba",     "Tunisie", 1 },
    { "SFA", "Sfax",           "Sfax",       "Tunisie", 0 },
    { "CDG", "Paris-CDG",      "Paris",      "France",  1 },
    { "MAD", "Madrid",         "Madrid",     "Espagne", 1 },
    { "FCO", "Rome",           "Rome",       "Italie",  0 },
    { "CMN", "Casablanca",     "Casablanca", "Maroc",   1 },
    { "RAK", "Marrakech",      "Marrakech",  "Maroc",   1 },
    { "AGA", "Agadir",         "Agadir",     "Maroc",   0 },
    { "ALG", "Alger",          "Alger",      "Algerie", 1 },
    { "ORN", "Oran",           "Oran",       "Algerie", 1 },
    { "TIP", "Tripoli",        "Tripoli",    "Libye",   1 },
    { "CAI", "Le Caire",       "Le Caire",   "Egypte",  1 } };
#define NB_AEROPORTS 14


typedef struct {
    int id;
    char depart[TAILLE], destination[TAILLE];
    int jd, md, ad, hd, mnd;          
    int ja, ma, aa, ha, mna;          
    int comp, stat;                   
    int aero_dep, aero_arr;           
} Vol;


static Vol BASE[MAX_BASE] = {
    { 101, "Tunis", "Paris",  15, 11, 2026,  8, 30,  15, 11, 2026, 11,  0, 0, 0, 0, 4 },
    { 102, "Tunis", "Madrid", 16, 11, 2026,  9, 15,  16, 11, 2026, 10, 45, 1, 1, 0, 5 },
    { 103, "Paris", "Tunis",  17, 11, 2026, 14,  0,  17, 11, 2026, 16, 30, 2, 2, 4, 0 }
};
static int nb_base = 3;


static void lire_ligne (const char *invite, char *dest, int taille)
{
    char tampon[TAILLE];
    char *debut = tampon;
    size_t n;
    int c;

    printf ("%s", invite);
    fflush (stdout);
    if (fgets (tampon, sizeof tampon, stdin) == NULL) {
        printf ("\nFin de la saisie. Programme arrete.\n");
        exit (1);
    }
    n = strlen (tampon);
    if (n > 0 && tampon[n - 1] == '\n')
        tampon[--n] = '\0';
    else
        while ((c = getchar ()) != '\n' && c != EOF)
            ;                              
    while (*debut == ' ' || *debut == '\t')
        debut++;
    n = strlen (debut);
    while (n > 0 && (debut[n - 1] == ' ' || debut[n - 1] == '\t' || debut[n - 1] == '\r'))
        debut[--n] = '\0';
    snprintf (dest, taille, "%s", debut);
}


static int lire_entier (const char *invite, int min, int max)
{
    char saisie[TAILLE];
    int i;

    for (;;) {
        lire_ligne (invite, saisie, sizeof saisie);
        if (saisie[0] == '\0') {
            printf ("  Erreur : champ vide.\n");
            continue;
        }
        if (saisie[0] == '-') {
            printf ("  Erreur : la valeur ne peut pas etre negative.\n");
            continue;
        }
        for (i = 0; saisie[i] != '\0' && isdigit ((unsigned char) saisie[i]); i++)
            ;
        if (saisie[i] != '\0') {
            printf ("  Erreur : saisir uniquement des chiffres (pas de lettres, d'espace ni de virgule).\n");
            continue;
        }
        if (strlen (saisie) > 6 || atoi (saisie) < min || atoi (saisie) > max) {
            printf ("  Erreur : la valeur doit etre comprise entre %d et %d.\n", min, max);
            continue;
        }
        return atoi (saisie);
    }
}


static void lire_texte (const char *invite, char *dest, int min, int max, int chiffres_ok)
{
    int i, len, ok;
    unsigned char c;

    for (;;) {
        lire_ligne (invite, dest, TAILLE);
        len = (int) strlen (dest);
        if (len == 0) {
            printf ("  Erreur : champ vide.\n");
            continue;
        }
        if (len < min || len > max) {
            printf ("  Erreur : %d a %d caracteres attendus (vous en avez %d).\n", min, max, len);
            continue;
        }
        ok = 1;
        for (i = 0; i < len; i++) {
            c = (unsigned char) dest[i];
            if (!(isalpha (c) || c >= 128 || c == ' ' || c == '-' || (chiffres_ok && isdigit (c)))) {
                printf ("  Erreur : caractere interdit '%c'. Autorises : lettres, espaces, tirets%s.\n",
                        c, chiffres_ok ? ", chiffres" : "");
                ok = 0;
                break;
            }
        }
        if (ok && dest[0] == '-') {
            printf ("  Erreur : ne doit pas commencer par un tiret.\n");
            ok = 0;
        }
        if (ok)
            return;
    }
}

static int bissextile (int a)
{
    return (a % 4 == 0 && a % 100 != 0) || a % 400 == 0;
}

static int jours_du_mois (int m, int a)
{
    static const int j[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (m == 2 && bissextile (a))
        return 29;
    return j[m - 1];
}

static long cle_date (int j, int m, int a)
{
    return a * 10000L + m * 100 + j;
}


static void lire_date (const char *titre, int *j, int *m, int *a)
{
    printf ("\n-- %s --\n", titre);
    for (;;) {
        *j = lire_entier ("  Jour  (1-31)       : ", 1, 31);
        *m = lire_entier ("  Mois  (1-12)       : ", 1, 12);
        *a = lire_entier ("  Annee (2000-2100)  : ", 2000, 2100);
        if (*j <= jours_du_mois (*m, *a))
            return;
        printf ("  Erreur : %s %d n'a que %d jours. Resaisir la date.\n",
                MOIS[*m - 1], *a, jours_du_mois (*m, *a));
    }
}

static void lire_heure (const char *titre, int *h, int *mn)
{
    printf ("\n-- %s --\n", titre);
    *h  = lire_entier ("  Heure   (0-23) : ", 0, 23);
    *mn = lire_entier ("  Minutes (0-59) : ", 0, 59);
}

static int oui_non (const char *invite)
{
    char rep[TAILLE];
    for (;;) {
        lire_ligne (invite, rep, sizeof rep);
        if (strcmp (rep, "o") == 0 || strcmp (rep, "O") == 0) return 1;
        if (strcmp (rep, "n") == 0 || strcmp (rep, "N") == 0) return 0;
        printf ("  Erreur : repondre par o ou n.\n");
    }
}


static int meme_texte (const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0' && tolower ((unsigned char) *a) == tolower ((unsigned char) *b)) {
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}


static int aeroport_de (int i, const char *lieu)
{
    return meme_texte (lieu, AEROPORTS[i].ville) || meme_texte (lieu, AEROPORTS[i].pays);
}

static int lieu_connu (const char *lieu)
{
    int i;
    for (i = 0; i < NB_AEROPORTS; i++)
        if (aeroport_de (i, lieu))
            return 1;
    return 0;
}


static void traduire_lieu (char *lieu)
{
    static const char *ALIAS[][2] = {
        { "Spain", "Espagne" },   { "Italy", "Italie" },     { "Morocco", "Maroc" },
        { "Tunisia", "Tunisie" }, { "Algeria", "Algerie" },  { "Libya", "Libye" },
        { "Egypt", "Egypte" },    { "Cairo", "Le Caire" },   { "Algiers", "Alger" },
        { "Casablanca", "Casablanca" }
    };
    int i;
    for (i = 0; i < (int) (sizeof ALIAS / sizeof ALIAS[0]); i++)
        if (meme_texte (lieu, ALIAS[i][0])) {
            snprintf (lieu, TAILLE, "%s", ALIAS[i][1]);
            return;
        }
}


static int nb_ouverts (const char *lieu, int exclu)
{
    int i, n = 0;
    for (i = 0; i < NB_AEROPORTS; i++)
        if (i != exclu && aeroport_de (i, lieu) && AEROPORTS[i].ouvert)
            n++;
    return n;
}

static void afficher_aeroports_de (const char *lieu);


static void lire_lieu (const char *invite, char *dest)
{
    int i;
    for (;;) {
        lire_texte (invite, dest, 2, 29, 0);
        traduire_lieu (dest);
        if (!lieu_connu (dest)) {
            printf ("  Erreur : aucun aeroport connu pour \"%s\". Lieux desservis :\n", dest);
            for (i = 0; i < NB_AEROPORTS; i++)
                printf ("    %s (%s) - aeroport %s\n", AEROPORTS[i].ville, AEROPORTS[i].pays, AEROPORTS[i].code);
            continue;
        }
        if (nb_ouverts (dest, -1) == 0) {
            printf ("  Erreur : tous les aeroports de %s sont FERMES, aucun vol n'est possible pour le moment.\n", dest);
            afficher_aeroports_de (dest);
            printf ("  Choisir une autre ville ou un autre pays.\n");
            continue;
        }
        return;
    }
}

static void afficher_aeroports_de (const char *lieu)
{
    int i;
    printf ("\n-- Aeroports de %s --\n", lieu);
    for (i = 0; i < NB_AEROPORTS; i++)
        if (aeroport_de (i, lieu))
            printf ("  %s  %-16s %s\n", AEROPORTS[i].code, AEROPORTS[i].nom,
                    AEROPORTS[i].ouvert ? "ouvert" : "FERME");
}


static int lire_code_aeroport (const char *invite, const char *lieu)
{
    char saisie[TAILLE];
    int i, k;

    for (;;) {
        lire_texte (invite, saisie, 3, 3, 0);
        for (k = 0; saisie[k] != '\0'; k++)
            saisie[k] = (char) toupper ((unsigned char) saisie[k]);
        for (i = 0; i < NB_AEROPORTS; i++)
            if (strcmp (saisie, AEROPORTS[i].code) == 0)
                break;
        if (i == NB_AEROPORTS) {
            printf ("  Erreur : code d'aeroport inconnu (voir la liste ci-dessus).\n");
            continue;
        }
        if (!aeroport_de (i, lieu)) {
            printf ("  Erreur : l'aeroport %s (%s) ne dessert pas %s. Choisir un aeroport de %s.\n",
                    AEROPORTS[i].code, AEROPORTS[i].nom, lieu, lieu);
            continue;
        }
        return i;
    }
}


static int horaires_incoherents (const Vol *v)
{
    if (v->aa == 0)                      
        return 0;
    if (cle_date (v->ja, v->ma, v->aa) < cle_date (v->jd, v->md, v->ad))
        return 1;
    if (cle_date (v->ja, v->ma, v->aa) == cle_date (v->jd, v->md, v->ad)
        && v->ha * 60 + v->mna <= v->hd * 60 + v->mnd)
        return 2;
    return 0;
}

static int date_arrivee_avant_depart (const Vol *v)
{
    if (v->aa == 0)                      
        return 0;
    return cle_date (v->ja, v->ma, v->aa) < cle_date (v->jd, v->md, v->ad);
}

static void erreur_date (const Vol *v)
{
    printf ("  Erreur : la date d'arrivee (%02d/%02d/%04d) ne peut pas etre avant la date de depart (%02d/%02d/%04d).\n",
            v->ja, v->ma, v->aa, v->jd, v->md, v->ad);
}

static void erreur_horaires (int code)
{
    if (code == 1)
        printf ("  Erreur : la date d'arrivee est avant la date de depart. Resaisir la date et l'heure.\n");
    else
        printf ("  Erreur : meme jour, l'heure d'arrivee doit etre posterieure a l'heure de depart. Resaisir.\n");
}

static int saisir_champ (Vol *v, int champ);

static int saisir_aeroports (Vol *v)
{
    int i, choix, dep_ok = 0;            

    for (;;) {
        if (nb_ouverts (v->depart, -1) == 0) {
            printf ("\n  ATTENTION : aucun aeroport ouvert pour %s.\n", v->depart);
            afficher_aeroports_de (v->depart);
            choix = lire_entier ("  1 = changer la ville de depart, 0 = abandonner : ", 0, 1);
            if (choix == 0)
                return 0;
            saisir_champ (v, 1);
            dep_ok = 0;
            continue;
        }
        if (nb_ouverts (v->destination, -1) == 0) {
            printf ("\n  ATTENTION : aucun aeroport ouvert pour %s.\n", v->destination);
            afficher_aeroports_de (v->destination);
            choix = lire_entier ("  1 = changer la destination, 0 = abandonner : ", 0, 1);
            if (choix == 0)
                return 0;
            saisir_champ (v, 2);
            continue;
        }

        if (!dep_ok) {
            afficher_aeroports_de (v->depart);
            for (;;) {
                i = lire_code_aeroport ("Aeroport de depart (code)  : ", v->depart);
                if (!AEROPORTS[i].ouvert) {
                    printf ("  Erreur : l'aeroport %s (%s) est FERME. Choisir un aeroport ouvert.\n",
                            AEROPORTS[i].code, AEROPORTS[i].nom);
                    continue;
                }
                v->aero_dep = i;
                break;
            }
            dep_ok = 1;
        }

        if (nb_ouverts (v->destination, v->aero_dep) == 0) {
            printf ("\n  ATTENTION : l'aeroport ouvert de %s (%s) est deja utilise au depart : "
                    "il n'y a pas d'autre aeroport d'arrivee.\n", v->destination, AEROPORTS[v->aero_dep].code);
            choix = lire_entier ("  1 = changer la destination, 0 = abandonner : ", 0, 1);
            if (choix == 0)
                return 0;
            saisir_champ (v, 2);
            continue;
        }

        afficher_aeroports_de (v->destination);
        for (;;) {
            i = lire_code_aeroport ("Aeroport d'arrivee (code)  : ", v->destination);
            if (!AEROPORTS[i].ouvert) {
                printf ("  Erreur : l'aeroport %s (%s) est FERME. Choisir un aeroport ouvert.\n",
                        AEROPORTS[i].code, AEROPORTS[i].nom);
                continue;
            }
            if (i == v->aero_dep) {
                printf ("  Erreur : l'aeroport d'arrivee doit etre different de celui de depart (%s).\n",
                        AEROPORTS[v->aero_dep].code);
                continue;
            }
            v->aero_arr = i;
            return 1;
        }
    }
}

static int saisir_champ (Vol *v, int champ)
{
    int i, code;
    char saisie[TAILLE];

    switch (champ) {
    case 1:
        for (;;) {
            lire_lieu ("Ville de depart : ", saisie);
            if (v->destination[0] != '\0' && meme_texte (saisie, v->destination)) {
                printf ("  Erreur : la ville de depart doit etre differente de la destination (%s).\n",
                        v->destination);
                continue;
            }
            strcpy (v->depart, saisie);
            break;
        }
        break;
    case 2:
        for (;;) {
            lire_lieu ("Destination     : ", saisie);
            if (meme_texte (saisie, v->depart)) {
                printf ("  Erreur : la destination doit etre differente de la ville de depart (%s).\n",
                        v->depart);
                continue;
            }
            strcpy (v->destination, saisie);
            break;
        }
        break;
    case 3:
        return saisir_aeroports (v);
    case 4:
        for (;;) {
            for (;;) {
                lire_date ("Date de depart", &v->jd, &v->md, &v->ad);
                if (!date_arrivee_avant_depart (v))
                    break;
                erreur_date (v);
            }
            lire_heure ("Heure de depart", &v->hd, &v->mnd);
            code = horaires_incoherents (v);
            if (code == 0)
                break;
            erreur_horaires (code);
        }
        break;
    case 5:
        for (;;) {
            for (;;) {
                lire_date ("Date d'arrivee", &v->ja, &v->ma, &v->aa);
                if (!date_arrivee_avant_depart (v))
                    break;
                erreur_date (v);
            }
            lire_heure ("Heure d'arrivee", &v->ha, &v->mna);
            code = horaires_incoherents (v);
            if (code == 0)
                break;
            erreur_horaires (code);
        }
        break;
    case 6:
        printf ("\n-- Compagnie --\n");
        for (i = 0; i < NB_COMPAGNIES; i++)
            printf ("  %d) %s\n", i + 1, COMPAGNIES[i]);
        v->comp = lire_entier ("  Votre choix (1-7) : ", 1, NB_COMPAGNIES) - 1;
        break;
    case 7:
        printf ("\n-- Statut --\n");
        for (i = 0; i < NB_STATUTS; i++)
            printf ("  %d) %s\n", i + 1, STATUTS[i]);
        v->stat = lire_entier ("  Votre choix (1-4) : ", 1, NB_STATUTS) - 1;
        break;
    }
    return 1;
}


static int duree_minutes (const Vol *v)
{
    int d = (v->ha * 60 + v->mna) - (v->hd * 60 + v->mnd);
    if (d < 0)
        d += 1440;
    return d;
}


static int verifier_coherence (const Vol *v)
{
    int erreurs = 0, horaires_ok = 1, aeroports_ok = 1;
    int d;

    printf ("  Controles de coherence :\n");

    if (meme_texte (v->depart, v->destination)) {
        printf ("   [ERREUR] la ville de depart (%s) doit etre differente de la destination\n", v->depart);
        erreurs++;
    } else
        printf ("   [OK]     ville de depart differente de la destination\n");

    if (cle_date (v->ja, v->ma, v->aa) < cle_date (v->jd, v->md, v->ad)) {
        printf ("   [ERREUR] la date d'arrivee est avant la date de depart\n");
        erreurs++;
        horaires_ok = 0;
    } else if (cle_date (v->ja, v->ma, v->aa) == cle_date (v->jd, v->md, v->ad)
               && v->ha * 60 + v->mna <= v->hd * 60 + v->mnd) {
        printf ("   [ERREUR] meme jour : l'heure d'arrivee (%02d:%02d) doit etre posterieure a l'heure de depart (%02d:%02d)\n",
                v->ha, v->mna, v->hd, v->mnd);
        erreurs++;
        horaires_ok = 0;
    } else
        printf ("   [OK]     arrivee posterieure au depart\n");

    if (!aeroport_de (v->aero_dep, v->depart)) {
        printf ("   [ERREUR] l'aeroport de depart %s (%s) ne dessert pas %s : choisir un autre aeroport (champ 3)\n",
                AEROPORTS[v->aero_dep].code, AEROPORTS[v->aero_dep].nom, v->depart);
        erreurs++;
        aeroports_ok = 0;
    }
    if (!aeroport_de (v->aero_arr, v->destination)) {
        printf ("   [ERREUR] l'aeroport d'arrivee %s (%s) ne dessert pas %s : choisir un autre aeroport (champ 3)\n",
                AEROPORTS[v->aero_arr].code, AEROPORTS[v->aero_arr].nom, v->destination);
        erreurs++;
        aeroports_ok = 0;
    }
    if (!AEROPORTS[v->aero_dep].ouvert) {
        printf ("   [ERREUR] l'aeroport de depart %s (%s) est FERME\n",
                AEROPORTS[v->aero_dep].code, AEROPORTS[v->aero_dep].nom);
        erreurs++;
        aeroports_ok = 0;
    }
    if (!AEROPORTS[v->aero_arr].ouvert) {
        printf ("   [ERREUR] l'aeroport d'arrivee %s (%s) est FERME\n",
                AEROPORTS[v->aero_arr].code, AEROPORTS[v->aero_arr].nom);
        erreurs++;
        aeroports_ok = 0;
    }
    if (v->aero_dep == v->aero_arr) {
        printf ("   [ERREUR] l'aeroport d'arrivee doit etre different de celui de depart\n");
        erreurs++;
        aeroports_ok = 0;
    }
    if (aeroports_ok)
        printf ("   [OK]     aeroports ouverts et situes dans les bonnes villes (%s a %s, %s a %s)\n",
                AEROPORTS[v->aero_dep].code, v->depart, AEROPORTS[v->aero_arr].code, v->destination);

    if (horaires_ok) {
        d = duree_minutes (v);
        printf ("   [OK]     duree calculee automatiquement : %02dh%02d\n", d / 60, d % 60);
    } else
        printf ("   [--]     duree non calculee (horaires incoherents)\n");

    return erreurs;
}

static void afficher_vol (const Vol *v, const char *titre)
{
    int d = duree_minutes (v);
    printf ("\n========== %s ==========\n", titre);
    printf ("  1) Ville de depart : %s\n", v->depart);
    printf ("  2) Destination     : %s\n", v->destination);
    printf ("  3) Aeroports       : %s (%s) -> %s (%s)\n",
            AEROPORTS[v->aero_dep].code, AEROPORTS[v->aero_dep].ouvert ? "ouvert" : "FERME",
            AEROPORTS[v->aero_arr].code, AEROPORTS[v->aero_arr].ouvert ? "ouvert" : "FERME");
    printf ("  4) Depart le       : %02d/%02d/%04d a %02d:%02d\n", v->jd, v->md, v->ad, v->hd, v->mnd);
    printf ("  5) Arrivee le      : %02d/%02d/%04d a %02d:%02d\n", v->ja, v->ma, v->aa, v->ha, v->mna);
    printf ("     Duree           : %02dh%02d (calculee)\n", d / 60, d % 60);
    printf ("  6) Compagnie       : %s\n", COMPAGNIES[v->comp]);
    printf ("  7) Statut          : %s\n", STATUTS[v->stat]);
    printf ("     ID              : %d\n", v->id);
    printf ("-----------------------------------\n");
}

static int chercher_base (int id)
{
    int i;
    for (i = 0; i < nb_base; i++)
        if (BASE[i].id == id)
            return i;
    return -1;
}


static void afficher_ligne (const Vol *v)
{
    int d = duree_minutes (v);
    printf ("%d;%s;%s;%02d/%02d/%04d;%02d:%02d;%02d/%02d/%04d;%02d:%02d;-;%s;%s;%s;%02dh%02d\n",
            v->id, v->depart, v->destination, v->jd, v->md, v->ad, v->hd, v->mnd,
            v->ja, v->ma, v->aa, v->ha, v->mna, STATUTS[v->stat], COMPAGNIES[v->comp],
            AEROPORTS[v->aero_dep].code, d / 60, d % 60);
}

int main (void)
{
    Vol v;
    int mode, id, pos, choix, i, erreurs, abandon;

    printf ("=====================================\n");
    printf ("  CARTHAGE AIRWAYS - Saisie d'un vol\n");
    printf ("  (test dans le terminal, rien n'est ecrit sur le disque)\n");
    printf ("=====================================\n");

    do {
        printf ("\n");
        mode = lire_entier ("Mode : 1) Creation   2) Modification : ", 1, 2);

        printf ("(vols existants :");
        for (i = 0; i < nb_base; i++)
            printf (" %d", BASE[i].id);
        printf (")\n");

        for (;;) {
            id = lire_entier ("ID du vol (1-999999) : ", 1, 999999);
            pos = chercher_base (id);
            if (mode == 1 && pos >= 0) {
                printf ("  Erreur : creation impossible, l'ID %d existe deja.\n", id);
                continue;
            }
            if (mode == 2 && pos < 0) {
                printf ("  Erreur : modification impossible, le vol %d n'existe pas.\n", id);
                continue;
            }
            break;
        }

        if (mode == 1) {
            if (nb_base == MAX_BASE) {
                printf ("  Base de test pleine.\n");
                continue;
            }
            memset (&v, 0, sizeof v);
            v.id = id;
            abandon = 0;
            for (choix = 1; choix <= 7 && !abandon; choix++)
                if (!saisir_champ (&v, choix))
                    abandon = 1;
            if (abandon) {
                printf ("\nCreation abandonnee, rien n'est enregistre.\n");
                continue;
            }
        } else {
            v = BASE[pos];
            printf ("\nVol %d charge : voici ses valeurs actuelles.\n", id);
        }

        for (;;) {
            afficher_vol (&v, mode == 1 ? "RECAPITULATIF (creation)" : "VOL (modification)");
            erreurs = verifier_coherence (&v);
            if (erreurs == 0) {
                if (oui_non ("\nEnregistrer ce vol tel quel ? (o = oui, n = modifier un champ) : ")) {
                    if (mode == 1)
                        BASE[nb_base++] = v;
                    else
                        BASE[pos] = v;
                    printf ("\n%s : ligne qui serait ecrite dans data/vols.txt (affichage seulement) :\n",
                            mode == 1 ? "CREATION" : "MODIFICATION");
                    afficher_ligne (&v);
                    break;
                }
            } else
                printf ("\n  %d incoherence(s) : corrigez-les avant d'enregistrer.\n", erreurs);

            choix = lire_entier ("Champ a modifier (1-7, 0 = abandonner) : ", 0, 7);
            if (choix == 0) {
                printf ("\nOperation abandonnee, rien n'est enregistre.\n");
                break;
            }
            if (!saisir_champ (&v, choix)) {
                printf ("\nOperation abandonnee, rien n'est enregistre.\n");
                break;
            }
        }
    } while (oui_non ("\nTraiter un autre vol ? (o/n) : "));

    printf ("\nFin du test.\n");
    return 0;
}
