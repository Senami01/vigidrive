// Chargement incrémental : SQLite (boîtier) -> PostgreSQL (base centrale)
import Database from 'better-sqlite3';
import pg from 'pg';
import { config, messageErreur } from './config.js';

async function synchroniser(sqlite, client) {
  let lignes = 0;
  const inserer = async (sql, valeurs) => {
    const resultat = await client.query(sql, valeurs);
    lignes += resultat.rowCount;
    return resultat;
  };

  await client.query('INSERT INTO boitiers (id) VALUES ($1) ON CONFLICT (id) DO NOTHING', [config.boitierId]);

  // Seuls les trajets terminés et jamais envoyés
  const trajets = sqlite
    .prepare('SELECT * FROM trajets WHERE synchronise = 0 AND date_fin IS NOT NULL ORDER BY id')
    .all();

  const mesuresDu = sqlite.prepare('SELECT * FROM mesures WHERE trajet_id = ? ORDER BY id');
  const testsDu = sqlite.prepare('SELECT * FROM tests_reaction WHERE trajet_id = ? ORDER BY id');
  const alertesDu = sqlite.prepare('SELECT * FROM alertes WHERE trajet_id = ? ORDER BY id');
  const marquerEnvoye = sqlite.prepare('UPDATE trajets SET synchronise = 1 WHERE id = ?');

  for (const trajet of trajets) {
    await client.query('BEGIN');
    try {
      const resultat = await inserer(
        `INSERT INTO trajets (boitier_id, id_local, conducteur, date_debut, date_fin, distance_km)
         VALUES ($1, $2, $3, $4, $5, $6)
         ON CONFLICT (boitier_id, id_local) DO NOTHING
         RETURNING id`,
        [config.boitierId, trajet.id, trajet.conducteur, trajet.date_debut, trajet.date_fin, trajet.distance_km],
      );

      // Trajet déjà présent (envoi interrompu la dernière fois) : on reprend son id
      const trajetId = resultat.rowCount
        ? resultat.rows[0].id
        : (await client.query('SELECT id FROM trajets WHERE boitier_id = $1 AND id_local = $2',
            [config.boitierId, trajet.id])).rows[0].id;

      for (const m of mesuresDu.all(trajet.id)) {
        await inserer(
          `INSERT INTO mesures (trajet_id, id_local, horodatage, minutes_conduite, ecarts_voie, score)
           VALUES ($1, $2, $3, $4, $5, $6) ON CONFLICT DO NOTHING`,
          [trajetId, m.id, m.horodatage, m.minutes_conduite, m.ecarts_voie, m.score],
        );
      }

      for (const t of testsDu.all(trajet.id)) {
        await inserer(
          `INSERT INTO tests_reaction (boitier_id, trajet_id, id_local, horodatage, temps_ms)
           VALUES ($1, $2, $3, $4, $5) ON CONFLICT DO NOTHING`,
          [config.boitierId, trajetId, t.id, t.horodatage, t.temps_ms],
        );
      }

      for (const a of alertesDu.all(trajet.id)) {
        await inserer(
          `INSERT INTO alertes (trajet_id, id_local, horodatage, niveau, message)
           VALUES ($1, $2, $3, $4, $5) ON CONFLICT DO NOTHING`,
          [trajetId, a.id, a.horodatage, a.niveau, a.message],
        );
      }

      await client.query('COMMIT');
      marquerEnvoye.run(trajet.id);
    } catch (erreur) {
      await client.query('ROLLBACK');
      throw erreur;
    }
  }

  // Tests lancés depuis le menu, hors trajet
  const { rows } = await client.query(
    'SELECT COALESCE(MAX(id_local), 0) AS dernier FROM tests_reaction WHERE boitier_id = $1 AND trajet_id IS NULL',
    [config.boitierId],
  );
  const testsLibres = sqlite
    .prepare('SELECT * FROM tests_reaction WHERE trajet_id IS NULL AND id > ? ORDER BY id')
    .all(rows[0].dernier);

  for (const t of testsLibres) {
    await inserer(
      `INSERT INTO tests_reaction (boitier_id, id_local, horodatage, temps_ms)
       VALUES ($1, $2, $3, $4) ON CONFLICT DO NOTHING`,
      [config.boitierId, t.id, t.horodatage, t.temps_ms],
    );
  }

  return { lignes, trajets: trajets.length };
}

let sqlite;
const client = new pg.Client(config.postgres);

try {
  sqlite = new Database(config.sqlite, { fileMustExist: true });
  await client.connect();
  const { lignes, trajets } = await synchroniser(sqlite, client);
  // Lignes lues par le boîtier C++
  console.log(`TRAJETS_ENVOYES=${trajets}`);
  console.log(`LIGNES_ENVOYEES=${lignes}`);
} catch (erreur) {
  console.log(`ERREUR=${messageErreur(erreur)}`);
  process.exitCode = 1;
} finally {
  sqlite?.close();
  await client.end().catch(() => {});
}
