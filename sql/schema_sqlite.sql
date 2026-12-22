-- Base locale du boîtier VigiDrive (data/vigidrive.db)

CREATE TABLE IF NOT EXISTS trajets (
    id           INTEGER PRIMARY KEY AUTOINCREMENT,
    conducteur   TEXT    NOT NULL,
    date_debut   TEXT    NOT NULL,
    date_fin     TEXT,
    distance_km  REAL    NOT NULL DEFAULT 0,
    synchronise  INTEGER NOT NULL DEFAULT 0 CHECK (synchronise IN (0, 1))
);

CREATE TABLE IF NOT EXISTS mesures (
    id               INTEGER PRIMARY KEY AUTOINCREMENT,
    trajet_id        INTEGER NOT NULL REFERENCES trajets(id),
    horodatage       TEXT    NOT NULL,
    minutes_conduite INTEGER NOT NULL,
    ecarts_voie      INTEGER NOT NULL DEFAULT 0,
    score            INTEGER NOT NULL CHECK (score BETWEEN 0 AND 100)
);

-- trajet_id reste vide pour un test lancé depuis le menu
CREATE TABLE IF NOT EXISTS tests_reaction (
    id          INTEGER PRIMARY KEY AUTOINCREMENT,
    trajet_id   INTEGER REFERENCES trajets(id),
    horodatage  TEXT    NOT NULL,
    temps_ms    INTEGER NOT NULL CHECK (temps_ms > 0)
);

CREATE TABLE IF NOT EXISTS alertes (
    id          INTEGER PRIMARY KEY AUTOINCREMENT,
    trajet_id   INTEGER NOT NULL REFERENCES trajets(id),
    horodatage  TEXT    NOT NULL,
    niveau      TEXT    NOT NULL CHECK (niveau IN ('attention', 'pause', 'pause_prise', 'pause_ignoree')),
    message     TEXT    NOT NULL
);

CREATE INDEX IF NOT EXISTS idx_mesures_trajet ON mesures(trajet_id);
CREATE INDEX IF NOT EXISTS idx_alertes_trajet ON alertes(trajet_id);
