# VigiDrive

**L'assistant anti-fatigue au volant.**

VigiDrive simule un boîtier embarqué qui veille sur la vigilance du conducteur. Il surveille la durée de conduite et des signes de fatigue simulés, mesure un vrai temps de réaction au clavier, calcule un score de vigilance et conseille une pause au bon moment.

Les données suivent une chaîne complète : **boîtier C++ → SQLite → synchronisation Node.js → PostgreSQL → tableau de bord Vue.js**.

> Le score de vigilance est une **règle simplifiée** pour la démonstration.

---

## Sommaire

- [État du projet](#état-du-projet)
- [Technologies](#technologies)
- [Prérequis](#prérequis)
- [Installation](#installation)
- [Démarrer le boîtier](#démarrer-le-boîtier)
- [Utilisation](#utilisation)
- [Score de vigilance](#score-de-vigilance)
- [Structure du projet](#structure-du-projet)
- [Documentation](#documentation)
- [Auteur](#auteur)

---

## État du projet

| Partie | État |
|---|---|
| Démarrage, autotest et menu | Disponible |
| Test de réaction | Disponible |
| Réglages du conducteur | Disponible |
| Trajet simulé, score et alertes | Disponible |
| Base locale SQLite | Disponible |
| Synchronisation PostgreSQL | À venir |
| Tableau de bord Vue.js | À venir |

## Technologies

| Partie | Technologie |
|---|---|
| Boîtier embarqué | C++17, CMake |
| Base locale | SQLite |
| Synchronisation | Node.js (`better-sqlite3`, `pg`) |
| Base centrale | PostgreSQL (Docker) |
| Tableau de bord | Vue.js 3, Vite, Chart.js, hébergé sur GitHub Pages |

## Prérequis

Le boîtier se lance sous **Linux** (testé sur Ubuntu 24.04).

| Outil | Version minimale | Vérifier |
|---|---|---|
| g++ | 9 (C++17) | `g++ --version` |
| CMake | 3.16 | `cmake --version` |
| SQLite (bibliothèque) | 3 | `dpkg -l libsqlite3-dev` |
| Git | — | `git --version` |

Installation sur Ubuntu :

```bash
sudo apt install build-essential cmake libsqlite3-dev git
```

## Installation

```bash
git clone git@github.com:Senami01/vigidrive.git
cd vigidrive
```

## Démarrer le boîtier

Toutes les commandes se lancent **depuis la racine du projet**.

**1. Compiler**

```bash
cmake -S . -B build
cmake --build build
```

**2. Lancer**

```bash
./build/vigidrive
```

Le boîtier doit être lancé depuis la racine du projet : il lit le schéma de la base dans `sql/schema_sqlite.sql`. Au premier démarrage, il crée tout seul le dossier `data/` avec la base `data/vigidrive.db` et le fichier de réglages `data/reglages.conf`.

Sans CMake, on peut aussi compiler directement avec g++ :

```bash
mkdir -p build && g++ -std=c++17 -Wall -Wextra -Iinclude src/*.cpp -o build/vigidrive
```

## Utilisation

Au démarrage, le boîtier affiche son écran d'accueil, vérifie ses capteurs, puis ouvre le menu principal. On tape le numéro de l'option, puis Entrée.

| Option | Rôle |
|---|---|
| **1. Démarrer un trajet** | Simule la conduite minute par minute et affiche le score en direct |
| **2. Test de réaction** | Un signal apparaît après 2 à 5 secondes : appuyez sur Entrée le plus vite possible |
| **3. Historique des trajets** | Durée, distance, score moyen et minimal |
| **4. Alertes et pauses** | Alertes déclenchées, pauses prises ou ignorées |
| **5. Réglages** | Nom du conducteur, durée maximale sans pause, seuils du score |
| **6. Synchroniser** | Envoie les nouvelles données vers PostgreSQL *(à venir)* |
| **7. Exporter** | Crée le fichier `data.json` du tableau de bord *(à venir)* |
| **0. Éteindre** | Ferme proprement le boîtier |

**Lecture du test de réaction**

| Temps | Appréciation |
|---|---|
| moins de 0,40 s | Très bon réflexe |
| de 0,40 à 0,60 s | Réflexe correct |
| plus de 0,60 s | Réflexe lent |

Un appui sur Entrée avant le signal n'est pas pris en compte.

## Score de vigilance

Le score part de 100 et baisse selon les signes de fatigue :

| Signe observé | Effet |
|---|---|
| Chaque tranche de 30 min de conduite sans pause | − 10 points |
| Écart de trajectoire (sur les 15 dernières minutes) | − 5 points par écart |
| Temps de réaction supérieur à 0,6 s | − 10 points |
| Conduite de nuit (22 h – 6 h) | − 10 points |
| Pause de 15 minutes | le score remonte à 100 |

| Score | Niveau | Message |
|---|---|---|
| 70 à 100 | Vigilant | « Tout va bien » |
| 40 à 69 | Attention | « Votre vigilance baisse » |
| 0 à 39 | Pause conseillée | « Arrêtez-vous dès que possible » |

Les seuils 70 et 40 se modifient dans les réglages.

## Structure du projet

```
vigidrive/
├── CMakeLists.txt      compilation du boîtier
├── include/            en-têtes C++
├── src/                code du boîtier
├── sql/                schémas SQLite et PostgreSQL, requêtes d'analyse
├── sync/               scripts Node.js de synchronisation et d'export
├── dashboard/          tableau de bord Vue.js
├── data/               base SQLite et réglages (non versionnés)
└── docs/               cahier des charges, analyse et diagrammes UML
```

## Documentation

- [Cahier des charges](docs/cahier-des-charges.pdf)
- [Dossier d'analyse](docs/analyse.md) : besoins, règles métier, base de données
- [Diagramme de classes](docs/diagrammes/classes.png)
- [Séquence d'un trajet](docs/diagrammes/sequence-trajet.png)
- [Séquence de synchronisation](docs/diagrammes/sequence-synchronisation.png)

## Auteur

**Martinez ALOKO** · [GitHub @Senami01](https://github.com/Senami01)
