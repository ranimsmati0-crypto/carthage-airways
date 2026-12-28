#ifndef PERSONNEL_H
#define PERSONNEL_H

#include <stdio.h>
#include <gtk/gtk.h>

/*
 * Carthage Airways - module 4 : gestion du personnel navigant
 * Un seul .h (ce fichier) et un seul .c (personnel.c) pour tout le module.
 */

#define MAX_PERSONNEL 200
#define MAX_LICENCES  600
#define MAX_VOLS      500
#define NB_FONCTIONS  3        /* Capitaine de bord, Officier pilote, Personnel de cabine */
#define NB_BASES      9
#define JOURS_ALERTE  60       /* une licence est "bientot expiree" a 60 jours de la fin */

#define FICHIER_PERSONNEL    PACKAGE_DATA_DIR "/../../data/personnel.txt"
#define FICHIER_LICENCES     PACKAGE_DATA_DIR "/../../data/licences.txt"
#define FICHIER_AFFECTATIONS PACKAGE_DATA_DIR "/../../data/affectations.txt"
#define FICHIER_VOLS         PACKAGE_DATA_DIR "/../../data/vols.txt"
#define FICHIER_USERS        PACKAGE_DATA_DIR "/../../data/users.txt"

typedef struct {
    int  id;                   /* cle unique, donnee par nouvel_id() */
    char nom[30];
    char prenom[30];
    int  jour, mois, annee;
    char telephone[20];
    char email[50];
    char login[30];            /* unique : sert a la connexion */
    char fonction[30];
    char base[30];
    int  disponible;
    int  heures_vol;           /* heures faites avant l'application */
} Personnel;

typedef struct {
    int  id_membre;            /* cle : id_membre + type */
    char type[30];
    char numero[20];
    int  jour, mois, annee;    /* date d'expiration */
} Licence;

typedef struct {
    int  id;
    char numero[12];
    char depart[41];
    char arrivee[41];
    char date_dep[17];         /* "AAAA-MM-JJ HH:MM" : strcmp suffit pour comparer */
    char date_arr[17];
} Vol;

/* ===================== 1. BACK (fichiers .txt) ===================== */
/* sauf indication : 1 = reussi, 0 = non, -1 = fichier inaccessible */

/* membres */
int  lire_personnel(Personnel tab[], int max);
int  ecrire_personnel(Personnel tab[], int n);
int  nouvel_id(void);
int  chercher_personnel(int id, Personnel *p);
int  chercher_login(char *login, Personnel *p);
int  ajouter_personnel(Personnel p);
int  modifier_personnel(Personnel p);
int  supprimer_personnel(int id);                 /* efface aussi ses licences et ses affectations */
int  rechercher_personnel(char *mot, char *fonction, char *base, int dispo, Personnel r[]);   /* "" ou -1 = pas de filtre */

/* controles de saisie */
int  date_valide(int jour, int mois, int annee);
int  age(int jour, int mois, int annee);
int  telephone_valide(char *tel);
int  email_valide(char *email);
int  verifier_personnel(Personnel p, char *message);   /* 0 + message si une saisie est fausse */

/* licences (option 2) */
int  lire_licences(Licence tab[], int max);
int  enregistrer_licence(Licence l);              /* ajoute, ou remplace celle du meme type */
int  supprimer_licence(int id_membre, char *type);
int  jours_restants(int jour, int mois, int annee);
int  etat_licence(Licence l);                     /* 0 expiree, 1 bientot, 2 valide */
int  etat_membre(int id_membre);                  /* le pire de ses licences ; -1 s'il n'en a aucune */
int  nombre_alertes(void);

/* vols et affectations (fonction specifique) */
int  lire_vols(Vol tab[], int max);
int  chercher_vol(int id, Vol *v);
int  duree_vol(Vol v);                            /* minutes */
int  places_fonction(char *fonction);             /* places par vol : 1, 1 et 4 */
int  compter_fonction_vol(int id_vol, char *fonction);
int  est_affecte(int id_membre, int id_vol);
int  affecter_vol(int id_membre, int id_vol);
char *message_affectation(int code);
int  retirer_affectation(int id_membre, int id_vol);   /* id_vol = -1 : tous ses vols */
int  planning(int id_membre, Vol r[]);
int  vols_disponibles(int id_membre, Vol r[]);

/* statistiques (option 1) */
int  heures_totales(Personnel p);                 /* heures du fichier + vols effectues */
int  taux_disponibilite(Personnel p);             /* % de jours sans vol sur 30 jours */

/* connexion */
int  verifier_utilisateur(char *login, char *mdp, char *role);

/* ===================== 2. ECRANS (appeles par callbacks.c) ===================== */

void connexion_ouvrir(void);
void connexion_valider(void);
void connexion_fermee(void);

void admin_ouvrir(void);
void admin_page(int page);                        /* 0 personnel, 1 licences, 2 statistiques */
void admin_fermee(void);
void afficher_personnel(GtkWidget *treeview);
void admin_reinitialiser(void);
void admin_supprimer(void);
void fiche_ouvrir(int modifier);                  /* 0 = nouveau membre, 1 = membre choisi */
void fiche_enregistrer(void);
void fiche_fermer(void);

void afficher_licences(void);
void licence_choisie(void);
void licence_enregistrer(void);
void licence_supprimer(void);

void espace_ouvrir(Personnel p);
void espace_page(int page);                       /* 0 planning, 1 vols, 2 coordonnees */
void espace_fermee(void);
void afficher_vols(void);
void espace_reinitialiser(void);
void espace_affecter(void);
void espace_retirer(void);
void espace_enregistrer(void);

#endif
