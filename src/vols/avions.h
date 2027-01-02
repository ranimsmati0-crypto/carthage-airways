#ifndef AVIONS_H
#define AVIONS_H

#include "vols.h"

/* MODULE PROVISOIRE : a remplacer par celui du membre qui gere les avions.
   Format de data/avions.txt : immatriculation;modele;capacite;statut */
#define FICHIER_AVIONS "data/avions.txt"

typedef struct {
    char immat[20];
    char modele[30];
    int  capacite;
    char statut[20];     /* Operationnel, Maintenance... */
} Avion;

int charger_avions (Avion tab[], int max);
int chercher_avion (const char *immat, Avion *a);

/* Affectation d'un avion a un vol :
    1 = affecte          0 = capacite insuffisante
   -1 = vol ou avion introuvable      -2 = avion non operationnel
   -3 = avion deja affecte a un vol sur le meme creneau
   -4 = vol annule */
/* 1 si l'avion est operationnel et libre sur le creneau du vol v */
int avion_disponible (Vol v, const char *immat);

int affecter_avion (int id_vol, const char *immat, int nb_passagers);

#endif
