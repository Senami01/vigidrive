# VigiDrive

**L'assistant anti-fatigue au volant.**

VigiDrive simule un boîtier embarqué qui veille sur la vigilance du conducteur. Il surveille la durée de conduite et des signes de fatigue simulés, mesure un vrai temps de réaction au clavier, calcule un score de vigilance et conseille une pause au bon moment.

Les données suivent une chaîne complète : **boîtier C++ → SQLite → synchronisation Node.js → PostgreSQL → tableau de bord Vue.js**.

> Le score de vigilance est une **règle simplifiée** pour la démonstration.

**Tableau de bord en ligne :** https://senami01.github.io/vigidrive/

---

## Sommaire

- [Fonctionnement](#fonctionnement)
- [Technologies](#technologies)
- [Prérequis](#prérequis)
- [Installation](#installation)
- [1. Le boîtier](#1-le-boîtier)
- [2. La base centrale et la synchronisation](#2-la-base-centrale-et-la-synchronisation)
- [3. Le tableau de bord](#3-le-tableau-de-bord)
- [Score de vigilance](#score-de-vigilance)
- [Structure du projet](#structure-du-projet)
- [Documentation](#documentation)
- [Auteur](#auteur)

---

## Fonctionnement

| Étape | Rôle |
|---|---|
| **Boîtier C++** | Démarre avec un autotest, simule le trajet minute par minute, mesure le temps de réaction, calcule le score et déclenche les alertes |
| **SQLite** | Base locale du boîtier, dans un seul fichier (`data/vigidrive.db`) |
| **sync.js** | Copie vers PostgreSQL uniquement les trajets pas encore envoyés (chargement incrémental, sans doublon) |
| **PostgreSQL** | Base centrale, prête à recevoir plusieurs boîtiers, avec les requêtes d'analyse |
| **export.js** | Transforme les analyses en `dashboard/public/data.json` |
| **Tableau de bord** | Page Vue.js statique qui lit `data.json`, hébergée sur GitHub Pages |

L'option **6. Synchroniser** du boîtier enchaîne `sync.js` puis `export.js` : un seul geste suffit pour mettre à jour la base centrale et le tableau de bord.

## Technologies

| Partie | Technologie |
|---|---|
| Boîtier embarqué | C++17, CMake |
| Base locale | SQLite |
| Synchronisation | Node.js 22 (`better-sqlite3`, `pg`) |
| Base centrale | PostgreSQL 16 (Docker) |
| Tableau de bord | Vue.js 3, Vite, Chart.js, police Montserrat |
| Hébergement | GitHub Pages (GitHub Actions) |

## Prérequis

Le projet se lance sous **Linux** (testé sur Ubuntu 24.04).

| Outil | Version minimale | Vérifier |
|---|---|---|
| g++ | 9 (C++17) | `g++ --version` |
| CMake | 3.16 | `cmake --version` |
| SQLite (bibliothèque) | 3 | `dpkg -l libsqlite3-dev` |
| Node.js | 20.12 | `node --version` |
| Docker et Docker Compose | — | `docker compose version` |
| Git | — | `git --version` |

Installation des outils de compilation sur Ubuntu :

```bash
sudo apt install build-essential cmake libsqlite3-dev git
```

## Installation

```bash
git clone git@github.com:Senami01/vigidrive.git
cd vigidrive
```

Toutes les commandes suivantes se lancent **depuis la racine du projet**.

## 1. Le boîtier

**Compiler**

```bash
cmake -S . -B build
cmake --build build
```

**Lancer**

```bash
./build/vigidrive
```

Au premier démarrage, le boîtier crée le dossier `data/` avec la base `data/vigidrive.db` et le fichier `data/reglages.conf`. Il lit le schéma dans `sql/schema_sqlite.sql`, c'est pourquoi il doit être lancé depuis la racine.

**Le menu**

| Option | Rôle |
|---|---|
| **1. Démarrer un trajet** | Simule la conduite (une minute dure 0,25 s), affiche le score en direct, demande un test de réaction toutes les 30 minutes et propose une pause quand il le faut |
| **2. Test de réaction** | Un signal apparaît après 2 à 5 secondes : appuyez sur Entrée le plus vite possible |
| **3. Historique des trajets** | Durée, distance, score moyen et minimal, pauses prises |
| **4. Alertes et pauses** | Alertes déclenchées, pauses prises ou ignorées |
| **5. Réglages** | Nom du conducteur, durée maximale sans pause, seuils du score |
| **6. Synchroniser** | Envoie les nouvelles données vers PostgreSQL et met à jour le tableau de bord |
| **0. Éteindre** | Ferme proprement la base et quitte |

**Lecture du test de réaction**

| Temps | Appréciation |
|---|---|
| moins de 0,40 s | Très bon réflexe |
| de 0,40 à 0,60 s | Réflexe correct |
| plus de 0,60 s | Réflexe lent |

Un appui sur Entrée avant le signal n'est pas pris en compte.

## 2. La base centrale et la synchronisation

**Démarrer PostgreSQL**

```bash
docker compose up -d
```

Le conteneur `vigidrive-postgres` écoute sur le port **5433** (pour ne pas gêner un PostgreSQL déjà installé sur 5432). Le schéma `sql/schema_postgres.sql` est chargé automatiquement au premier lancement.

**Installer les scripts Node.js**

```bash
cd sync
npm install
cp .env.example .env
cd ..
```

Le fichier `.env` contient la connexion à PostgreSQL. Les valeurs par défaut correspondent à `docker-compose.yml`.

**Synchroniser**

Depuis le boîtier : option **6. Synchroniser**. On peut aussi lancer les scripts à la main :

```bash
node sync/sync.js
node sync/export.js
```

Relancer la synchronisation n'envoie rien de nouveau : chaque ligne garde son identifiant d'origine (`id_local`), protégé par une contrainte `UNIQUE` dans PostgreSQL.

**Consulter la base centrale**

```bash
docker exec -it vigidrive-postgres psql -U vigidrive -d vigidrive
```

Les requêtes d'analyse sont dans `sql/analyses.sql`.

## 3. Le tableau de bord

**En local**

```bash
cd dashboard
npm install
npm run dev
```

Puis ouvrir http://localhost:5173/vigidrive/

Le tableau de bord affiche le dernier trajet synchronisé : compteur de vigilance, temps de conduite sans pause, temps de réaction moyen, alertes et distance, courbe du score avec les zones Vigilant / Attention / Pause conseillée, détail des tests de réaction, dernières alertes et historique des trajets.

**Mise en ligne**

Le fichier `.github/workflows/dashboard.yml` publie le tableau de bord sur GitHub Pages à chaque mise à jour de `dashboard/` sur la branche `main`. Pour publier de nouvelles données : faire des trajets, synchroniser, puis commiter `dashboard/public/data.json`.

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

Les seuils 70 et 40 se modifient dans les réglages du boîtier. Un écart de trajectoire est détecté quand le véhicule se décale de plus de 50 cm ou quand le volant fait une correction brusque de plus de 15°.

## Structure du projet

```
vigidrive/
├── CMakeLists.txt          compilation du boîtier
├── docker-compose.yml      PostgreSQL
├── include/                en-têtes C++
├── src/                    code du boîtier
├── sql/
│   ├── schema_sqlite.sql   base locale
│   ├── schema_postgres.sql base centrale
│   └── analyses.sql        requêtes d'analyse
├── sync/
│   ├── sync.js             SQLite vers PostgreSQL
│   ├── export.js           PostgreSQL vers data.json
│   └── .env.example        connexion à PostgreSQL
├── dashboard/              tableau de bord Vue.js
├── data/                   base SQLite et réglages (non versionnés)
├── docs/                   cahier des charges, analyse et diagrammes UML
└── .github/workflows/      mise en ligne du tableau de bord
```

## Documentation

- [Cahier des charges](docs/cahier-des-charges.pdf)
- [Dossier d'analyse](docs/analyse.md) : besoins, règles métier, base de données
- [Diagramme de classes](docs/diagrammes/classes.png)
- [Séquence d'un trajet](docs/diagrammes/sequence-trajet.png)
- [Séquence de synchronisation](docs/diagrammes/sequence-synchronisation.png)

## Auteur

**Martinez ALOKO** · [GitHub @Senami01](https://github.com/Senami01)
