-- Base centrale VigiDrive, alimentée par sync/sync.js
-- id_local = id d'origine dans la base SQLite du boîtier.
-- Les contraintes UNIQUE sur id_local empêchent tout doublon si la synchronisation est relancée.

CREATE TABLE IF NOT EXISTS boitiers (
    id             VARCHAR(20)  PRIMARY KEY,
    libelle        VARCHAR(100),
    date_creation  TIMESTAMP    NOT NULL DEFAULT now()
);

CREATE TABLE IF NOT EXISTS trajets (
    id            SERIAL       PRIMARY KEY,
    boitier_id    VARCHAR(20)  NOT NULL REFERENCES boitiers(id),
    id_local      INTEGER      NOT NULL,
    conducteur    VARCHAR(100) NOT NULL,
    date_debut    TIMESTAMP    NOT NULL,
    date_fin      TIMESTAMP,
    distance_km   NUMERIC(7,1),
    date_synchro  TIMESTAMP    NOT NULL DEFAULT now(),
    UNIQUE (boitier_id, id_local)
);

CREATE TABLE IF NOT EXISTS mesures (
    id                SERIAL    PRIMARY KEY,
    trajet_id         INTEGER   NOT NULL REFERENCES trajets(id),
    id_local          INTEGER   NOT NULL,
    horodatage        TIMESTAMP NOT NULL,
    minutes_conduite  INTEGER   NOT NULL,
    ecarts_voie       INTEGER   NOT NULL DEFAULT 0,
    score             INTEGER   NOT NULL CHECK (score BETWEEN 0 AND 100),
    UNIQUE (trajet_id, id_local)
);

CREATE TABLE IF NOT EXISTS tests_reaction (
    id          SERIAL       PRIMARY KEY,
    boitier_id  VARCHAR(20)  NOT NULL REFERENCES boitiers(id),
    trajet_id   INTEGER      REFERENCES trajets(id),
    id_local    INTEGER      NOT NULL,
    horodatage  TIMESTAMP    NOT NULL,
    temps_ms    INTEGER      NOT NULL CHECK (temps_ms > 0),
    UNIQUE (boitier_id, id_local)
);

CREATE TABLE IF NOT EXISTS alertes (
    id          SERIAL       PRIMARY KEY,
    trajet_id   INTEGER      NOT NULL REFERENCES trajets(id),
    id_local    INTEGER      NOT NULL,
    horodatage  TIMESTAMP    NOT NULL,
    niveau      VARCHAR(20)  NOT NULL CHECK (niveau IN ('attention', 'pause', 'pause_prise', 'pause_ignoree')),
    message     TEXT         NOT NULL,
    UNIQUE (trajet_id, id_local)
);

CREATE INDEX IF NOT EXISTS idx_mesures_trajet ON mesures(trajet_id);
CREATE INDEX IF NOT EXISTS idx_alertes_trajet ON alertes(trajet_id);

INSERT INTO boitiers (id, libelle) VALUES ('VD-001', 'Boîtier de démonstration')
ON CONFLICT (id) DO NOTHING;
