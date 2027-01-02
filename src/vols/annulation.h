#ifndef ANNULATION_H
#define ANNULATION_H

/* MODULE PROVISOIRE : formats a valider avec les membres
   Reservations et Personnel.
   data/reservations.txt : id;id_vol;login;statut
   data/equipage.txt     : id_vol;login */
#define FICHIER_RESERVATIONS "data/reservations.txt"
#define FICHIER_EQUIPAGE     "data/equipage.txt"

/* Retournent le nombre de lignes traitees, ou -1 en cas d'erreur */
int annuler_reservations (int id_vol);
int liberer_equipage (int id_vol);

/* 1 = vol annule, 0 = echec. nr et ne : reservations et equipage traites */
int annuler_vol (int id_vol, int *nr, int *ne);

#endif
