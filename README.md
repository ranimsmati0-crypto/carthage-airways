# Carthage Airways - Module 4 : gestion du personnel navigant

Projet C / GTK+ 2 / Glade 2 (Ubuntu 18). Interface d'origine d'Aziz, complétée dans le même style.

## Compiler et lancer

```sh
cd ui/personnel
make
./personnel
```

Utiliser `make`, pas `autogen.sh` : il remplacerait le Makefile.
Si le dossier est déplacé : `make clean` puis `make` (le chemin des données est écrit à la compilation).

| Identifiant | Mot de passe | Écran |
|---|---|---|
| `admin` | `admin123` | Administrateur |
| `kbensalah`, `strabelsi`, `ygharbi`, `ajlassi`, `wmansouri` | `1234` | Espace du personnel |

## Organisation

| Fichier | Rôle |
|---|---|
| `src/personnel/personnel.h` et `personnel.c` | tout le module : 1. back, 2. écrans |
| `ui/personnel/personnel.glade` | les 4 fenêtres |
| `ui/personnel/gtkrc` | couleurs et polices |
| `ui/personnel/src/callbacks.c` | une ligne par signal, appelle `personnel.c` |

## Cahier des charges

| Demande | Écran | Fonctions |
|---|---|---|
| Ajouter, modifier, supprimer | Personnel | `ajouter_personnel`, `modifier_personnel`, `supprimer_personnel` |
| Contrôles de saisie et unicité (login, e-mail) | Fiche | `verifier_personnel` |
| Rechercher et filtrer | Personnel | `rechercher_personnel` |
| Coordonnées du membre connecté | Mes coordonnées | `chercher_login`, `modifier_personnel` |
| Auto-affectation à un vol | Vols disponibles | `vols_disponibles`, `affecter_vol` |
| Planning individuel | Mon planning | `planning`, `retirer_affectation` |
| Option 1, statistiques | Statistiques | `heures_totales`, `taux_disponibilite` |
| Option 2, licences et alertes | Licences | `etat_licence`, `nombre_alertes`, `enregistrer_licence` |

Combo box statiques : fonction, base d'attache, disponibilité, type de licence.
Combo box dynamiques : membre (page Licences), destination (page Vols disponibles).

Une affectation est refusée si : le vol est parti, le membre est indisponible, une licence manque ou expire
avant l'arrivée, il est déjà sur le vol, sa fonction est complète, ou le vol en chevauche un autre.
Équipage par vol : 1 capitaine, 1 officier pilote, 4 membres de cabine.

## Données (`data/`)

| Fichier | Une ligne |
|---|---|
| `personnel.txt` | `id;nom;prenom;jour;mois;annee;telephone;email;login;fonction;base;disponible;heures_vol` |
| `licences.txt` | `id_membre;type;numero;jour;mois;annee` |
| `affectations.txt` | `id_membre;id_vol` |
| `vols.txt` | fichier du module Vols, lu seulement |
| `users.txt` | `login;mot_de_passe;role` |

`licences.txt` et `affectations.txt` contiennent des exemples inventés pour la démonstration.
