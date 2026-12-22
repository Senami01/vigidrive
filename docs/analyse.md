# VigiDrive — Dossier d'analyse

> Référence : [Cahier des charges](cahier-des-charges.pdf)

---

## Sommaire

1. [Contexte et objectif](#1-contexte-et-objectif)
2. [Acteurs](#2-acteurs)
3. [Besoins fonctionnels](#3-besoins-fonctionnels)
4. [Besoins non fonctionnels](#4-besoins-non-fonctionnels)
5. [Architecture](#5-architecture)
6. [Cas d'utilisation](#6-cas-dutilisation)
7. [Règles métier](#7-règles-métier)
8. [Base de données](#8-base-de-données)
9. [Conception du boîtier (classes)](#9-conception-du-boîtier-classes)
10. [Scénarios (séquences)](#10-scénarios-séquences)
11. [Synchronisation et export](#11-synchronisation-et-export)
12. [Hypothèses et limites](#12-hypothèses-et-limites)

---

## 1. Contexte et objectif

La fatigue au volant est une cause importante d'accidents, et le conducteur s'en rend rarement compte à temps.
VigiDrive simule un **boîtier embarqué** qui surveille la vigilance du conducteur, calcule un **score de vigilance** et conseille une **pause** au bon moment.

Le projet démontre une chaîne de données complète :

**boîtier C++ → SQLite (local) → synchronisation Node.js → PostgreSQL (central) → tableau de bord Vue.js**

## 2. Acteurs

| Acteur | Type | Rôle |
|---|---|---|
| Conducteur | Principal | Utilise le boîtier : trajets, tests de réaction, réglages |
| Gestionnaire de flotte | Secondaire | Consulte le tableau de bord en ligne |
| Base centrale PostgreSQL | Système externe | Reçoit les données synchronisées |

## 3. Besoins fonctionnels

| Code | Besoin | Option du menu |
|---|---|---|
| BF-01 | Démarrer le boîtier avec un écran d'accueil et un autotest des capteurs | — |
| BF-02 | Simuler un trajet minute par minute (durée, distance, écarts de voie, volant) | 1 |
| BF-03 | Calculer et afficher le score de vigilance en direct | 1 |
| BF-04 | Déclencher des alertes et conseiller une pause aux bons seuils | 1 |
| BF-05 | Mesurer le vrai temps de réaction au clavier (en ms) | 1 et 2 |
| BF-06 | Consulter l'historique des trajets (durée, distance, score moyen et minimal, pauses) | 3 |
| BF-07 | Consulter les alertes et les pauses prises ou ignorées | 4 |
| BF-08 | Modifier les réglages (pause max, seuils, nom du conducteur) | 5 |
| BF-09 | Synchroniser les nouvelles données vers PostgreSQL sans doublon | 6 |
| BF-10 | Exporter les analyses en `data.json` pour le tableau de bord (juste après la synchronisation) | 6 |
| BF-11 | Éteindre proprement (fermeture de la base) | 0 |
| BF-12 | Afficher le tableau de bord en ligne (jauge, indicateurs, courbe, alertes) | — |

## 4. Besoins non fonctionnels

| Code | Besoin |
|---|---|
| BNF-01 | C++17, compilation avec CMake, sous Linux |
| BNF-02 | Interface console lisible : couleurs ANSI, titres en gras, barre de progression, sans cadres |
| BNF-03 | Base locale sans serveur (un seul fichier SQLite) |
| BNF-04 | Synchronisation incrémentale et idempotente (relancer ne crée aucun doublon) |
| BNF-05 | Tableau de bord statique, hébergé sur GitHub Pages, sans API |
| BNF-06 | Identifiants PostgreSQL hors du code (fichier `.env` non versionné) |
| BNF-07 | Le README précise que le score est une règle simplifiée, pas une méthode médicale |

## 5. Architecture

| Composant | Technologie | Dossier |
|---|---|---|
| Boîtier embarqué | C++17, CMake, bibliothèque `sqlite3` | `src/`, `include/` |
| Base locale | SQLite (`data/vigidrive.db`) | `sql/schema_sqlite.sql` |
| Synchronisation | Node.js, `better-sqlite3`, `pg` | `sync/sync.js` |
| Base centrale | PostgreSQL 16 (Docker) | `sql/schema_postgres.sql` |
| Export | Node.js | `sync/export.js` |
| Tableau de bord | Vue 3, Vite, Chart.js | `dashboard/` |

L'option 6 du boîtier lance `sync.js` puis `export.js` avec `popen()` et lit le nombre de lignes envoyées sur leur sortie standard.

## 6. Cas d'utilisation

| Cas | Acteur | Description courte |
|---|---|---|
| CU-01 Démarrer un trajet | Conducteur | Lance la simulation pour une durée choisie (180 min par défaut) |
| CU-02 Passer un test de réaction | Conducteur | Appuie sur Entrée dès que le signal apparaît |
| CU-03 Répondre à une pause conseillée | Conducteur | Accepte (pause de 15 min) ou ignore |
| CU-04 Consulter l'historique | Conducteur | Résumé de chaque trajet |
| CU-05 Consulter les alertes | Conducteur | Alertes et pauses, du plus récent au plus ancien |
| CU-06 Modifier les réglages | Conducteur | Pause max, seuils, nom |
| CU-07 Synchroniser | Conducteur | Envoie les nouvelles données vers PostgreSQL |
| CU-08 Exporter | Système | Génère `dashboard/public/data.json` à la fin de chaque synchronisation |
| CU-09 Consulter le tableau de bord | Gestionnaire | Page web en ligne |

## 7. Règles métier

### 7.1 Simulation du trajet

| Règle | Valeur |
|---|---|
| Vitesse d'une minute simulée | 250 ms réelles (un trajet de 3 h dure environ 45 s) |
| Vitesse du véhicule | Aléatoire entre 70 et 110 km/h, distance cumulée chaque minute |
| Capteurs simulés | Décalage latéral (cm) et correction du volant (degrés) |
| Écart de voie détecté | Décalage > 50 cm **ou** correction brusque du volant > 15° |
| Effet de la fatigue | La probabilité d'écart augmente avec le temps sans pause |
| Test de réaction pendant le trajet | Toutes les 30 minutes simulées (le trajet se met en pause le temps du test) |

### 7.2 Score de vigilance

Le score part de 100 et il est recalculé chaque minute :

```
score = 100
      - 10 × (minutes sans pause ÷ 30, arrondi à l'entier inférieur)
      -  5 × (écarts de voie sur les 15 dernières minutes)
      - 10 si le dernier temps de réaction > 600 ms
      - 10 si l'heure est entre 22 h et 6 h
score borné entre 0 et 100
```

Une pause de 15 minutes remet à zéro le temps sans pause et les écarts récents : le score remonte à 100 (moins la pénalité de nuit s'il fait nuit).

| Score | Niveau | Message |
|---|---|---|
| 70 à 100 | Vigilant | « Tout va bien » |
| 40 à 69 | Attention | « Votre vigilance baisse » |
| 0 à 39 | Pause conseillée | « Arrêtez-vous dès que possible » |

Les seuils 70 et 40 se modifient dans les réglages.

### 7.3 Alertes et pauses

Les alertes « Attention » et « Pause » ne sont enregistrées qu'**une fois par épisode de fatigue** : elles redeviennent possibles après une pause prise. On évite ainsi de répéter la même alerte quand le score oscille autour d'un seuil.

| Déclencheur | Niveau enregistré | Message |
|---|---|---|
| Passage au niveau Attention | `attention` | Votre vigilance baisse |
| Temps de réaction > 600 ms | `attention` | Réaction lente (0,71 s) |
| Passage au niveau Pause conseillée | `pause` | Arrêtez-vous dès que possible |
| Temps sans pause ≥ pause max (120 min) | `pause` | Conduite > 2 h sans pause |
| Le conducteur accepte la pause | `pause_prise` | Pause de 15 min prise |
| Le conducteur refuse la pause | `pause_ignoree` | Pause ignorée |

« Pause conseillée dans X minutes » s'affiche dès que le temps sans pause atteint la pause max moins 15 minutes.

### 7.4 Test de réaction

| Règle | Valeur |
|---|---|
| Attente avant le signal | Aléatoire entre 2 et 5 secondes |
| Mesure | `std::chrono::steady_clock`, en millisecondes |
| Appui trop tôt | Temps < 100 ms → « Trop tôt », le test recommence |
| Très bon réflexe | < 400 ms |
| Correct | 400 à 600 ms |
| Lent | > 600 ms |

## 8. Base de données

### 8.1 Base locale (SQLite)

| Table | Colonne | Type | Contrainte |
|---|---|---|---|
| **trajets** | id | INTEGER | Clé primaire, auto-incrément |
| | conducteur | TEXT | NOT NULL |
| | date_debut | TEXT | NOT NULL, format ISO 8601 |
| | date_fin | TEXT | NULL tant que le trajet est en cours |
| | distance_km | REAL | DEFAULT 0 |
| | synchronise | INTEGER | DEFAULT 0, valeurs 0 ou 1 |
| **mesures** | id | INTEGER | Clé primaire |
| | trajet_id | INTEGER | Clé étrangère → trajets.id |
| | horodatage | TEXT | NOT NULL |
| | minutes_conduite | INTEGER | NOT NULL |
| | ecarts_voie | INTEGER | Écarts sur les 15 dernières minutes |
| | score | INTEGER | Entre 0 et 100 |
| **tests_reaction** | id | INTEGER | Clé primaire |
| | trajet_id | INTEGER | Clé étrangère, **NULL** pour un test lancé depuis le menu |
| | horodatage | TEXT | NOT NULL |
| | temps_ms | INTEGER | > 0 |
| **alertes** | id | INTEGER | Clé primaire |
| | trajet_id | INTEGER | Clé étrangère → trajets.id |
| | horodatage | TEXT | NOT NULL |
| | niveau | TEXT | `attention`, `pause`, `pause_prise`, `pause_ignoree` |
| | message | TEXT | NOT NULL |

### 8.2 Base centrale (PostgreSQL)

Même structure, avec :

- une table **boitiers** et une colonne `boitier_id`, pour recevoir un jour les données de plusieurs véhicules ;
- une colonne **`id_local`** (l'id SQLite d'origine) avec une contrainte `UNIQUE`, qui rend la synchronisation idempotente (`ON CONFLICT DO NOTHING`) ;
- des types adaptés : `TIMESTAMP`, `NUMERIC(7,1)`, `SERIAL` ;
- une colonne `date_synchro` sur les trajets.

### 8.3 Requêtes d'analyse

Elles se trouvent dans `sql/analyses.sql` et alimentent l'export :

1. Score moyen et minimal par trajet
2. Temps de réaction moyen selon l'heure de la journée
3. Nombre de pauses conseillées par conducteur
4. Courbe du score du dernier trajet
5. Dernières alertes du dernier trajet

## 9. Conception du boîtier (classes)

![Diagramme de classes](diagrammes/classes.png)

Source : [`classes.mmd`](diagrammes/sources/classes.mmd) · Version modifiable : [Mermaid](https://mermaid.ai/app/projects/7eee5a1c-bea2-4b94-b4ae-68312f197d8a/diagrams/eeceb5c7-e8a4-4416-931a-31f8a828555c/edit)

| Classe | Fichier | Responsabilité |
|---|---|---|
| `Boitier` | `boitier.cpp` | Démarrage, autotest, boucle du menu, arrêt propre |
| `Menu` | `menu.cpp` | Affiche le menu principal et lit le choix |
| `Console` | `console.cpp` | Couleurs ANSI, titres, barres, effacement de l'écran |
| `Reglages` | `reglages.cpp` | Paramètres, chargés et enregistrés dans `data/reglages.conf` |
| `Base` | `base.cpp` | Accès SQLite : création des tables, insertions, requêtes |
| `SessionTrajet` | `trajet.cpp` | Déroulement d'un trajet minute par minute |
| `Simulateur` | `simulateur.cpp` | Génère les valeurs des capteurs (vitesse, décalage, volant) |
| `ScoreVigilance` | `score.cpp` | Calcul du score, niveau et message |
| `TestReactionClavier` | `reaction.cpp` | Mesure du vrai temps de réaction |
| `Synchronisation` | `synchronisation.cpp` | Lance `sync.js` et `export.js` |
| `Trajet`, `Mesure`, `TestReaction`, `Alerte`, `ResumeTrajet` | `modeles.hpp` | Structures de données (une par table) |

## 10. Scénarios (séquences)

### 10.1 Trajet en direct

![Séquence trajet](diagrammes/sequence-trajet.png)

Source : [`sequence-trajet.mmd`](diagrammes/sources/sequence-trajet.mmd) · Version modifiable : [Mermaid](https://mermaid.ai/app/projects/7eee5a1c-bea2-4b94-b4ae-68312f197d8a/diagrams/6a5dade4-0cad-4bea-9d1b-4e196d448ae0/edit)

### 10.2 Synchronisation

![Séquence synchronisation](diagrammes/sequence-synchronisation.png)

Source : [`sequence-synchronisation.mmd`](diagrammes/sources/sequence-synchronisation.mmd) · Version modifiable : [Mermaid](https://mermaid.ai/app/projects/7eee5a1c-bea2-4b94-b4ae-68312f197d8a/diagrams/ea3c9ab3-ff18-4082-8413-dfb19acaa9f8/edit)

## 11. Synchronisation et export

### 11.1 `sync.js` (chargement incrémental)

1. Lire dans SQLite les trajets **terminés** dont `synchronise = 0`.
2. Dans une transaction PostgreSQL : insérer le trajet, puis ses mesures, tests et alertes (`ON CONFLICT DO NOTHING`).
3. Après validation de la transaction, passer `synchronise = 1` dans SQLite.
4. Envoyer les tests de réaction faits hors trajet dont l'`id_local` est supérieur au dernier déjà reçu.
5. Afficher le nombre de lignes envoyées (le boîtier lit cette ligne).

### 11.2 `export.js`

Exécute les requêtes d'analyse et écrit `dashboard/public/data.json` :

```json
{
  "genere_le": "2026-12-22T15:30:00Z",
  "conducteur": "Martinez",
  "dernier_trajet": {
    "id": 5, "score_actuel": 58, "niveau": "attention",
    "minutes_sans_pause": 112, "nb_alertes": 6, "nb_pauses": 2,
    "reaction_moyenne_ms": 520,
    "courbe": [{ "minute": 0, "score": 100 }],
    "alertes": [{ "heure": "15:21", "niveau": "pause", "message": "Pause conseillée" }]
  },
  "trajets": [{ "id": 5, "score_moyen": 74, "score_min": 52 }],
  "reaction_par_heure": [{ "heure": 14, "reaction_ms": 480 }],
  "pauses_par_conducteur": [{ "conducteur": "Martinez", "pauses_conseillees": 4 }]
}
```

## 12. Hypothèses et limites

- Le score est une **règle simplifiée** pour la démonstration, pas une méthode médicale.
- Les signes de fatigue (trajectoire, volant) sont **simulés** ; seul le test de réaction est réel.
- Un seul conducteur à la fois et un seul boîtier (identifiant `VD-001`).
- Évolutions possibles : caméra (détection des yeux), vrais capteurs, alerte sonore, plusieurs conducteurs.
