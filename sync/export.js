// Analyses PostgreSQL -> dashboard/public/data.json
import { existsSync, mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import path from 'node:path';
import pg from 'pg';
import { config, messageErreur } from './config.js';

// Mêmes seuils que le boîtier (data/reglages.conf)
function lireReglages() {
  const reglages = { seuil_attention: 70, seuil_pause: 40, pause_max_minutes: 120 };
  if (!existsSync(config.reglages)) return reglages;

  for (const ligne of readFileSync(config.reglages, 'utf8').split('\n')) {
    const [cle, valeur] = ligne.split('=');
    if (cle in reglages && !Number.isNaN(Number(valeur))) reglages[cle] = Number(valeur);
  }
  return reglages;
}

function niveauDe(score, reglages) {
  if (score >= reglages.seuil_attention) return 'vigilant';
  if (score >= reglages.seuil_pause) return 'attention';
  return 'pause';
}

async function dernierTrajet(client, reglages) {
  const { rows } = await client.query(
    `SELECT id, id_local, conducteur, date_debut, date_fin, distance_km
     FROM trajets ORDER BY date_debut DESC, id DESC LIMIT 1`,
  );
  if (!rows.length) return null;
  const trajet = rows[0];

  const courbe = (await client.query(
    'SELECT minutes_conduite AS minute, score FROM mesures WHERE trajet_id = $1 ORDER BY minutes_conduite',
    [trajet.id],
  )).rows;

  // Minutes roulées depuis la dernière pause prise
  const sansPause = (await client.query(
    `SELECT COUNT(*) AS minutes FROM mesures m
     WHERE m.trajet_id = $1
       AND m.horodatage > COALESCE(
         (SELECT MAX(horodatage) FROM alertes WHERE trajet_id = $1 AND niveau = 'pause_prise'),
         '-infinity')`,
    [trajet.id],
  )).rows[0];

  const compteurs = (await client.query(
    `SELECT COUNT(*) FILTER (WHERE niveau IN ('attention', 'pause')) AS alertes,
            COUNT(*) FILTER (WHERE niveau = 'pause') AS pauses_conseillees,
            COUNT(*) FILTER (WHERE niveau = 'pause_prise') AS pauses_prises
     FROM alertes WHERE trajet_id = $1`,
    [trajet.id],
  )).rows[0];

  const reaction = (await client.query(
    'SELECT ROUND(AVG(temps_ms)) AS moyenne, COUNT(*) AS tests FROM tests_reaction WHERE trajet_id = $1',
    [trajet.id],
  )).rows[0];

  const alertes = (await client.query(
    `SELECT to_char(horodatage, 'HH24:MI') AS heure, niveau, message
     FROM alertes WHERE trajet_id = $1
     ORDER BY horodatage DESC, id DESC LIMIT 6`,
    [trajet.id],
  )).rows;

  // Chaque test avec la minute de conduite où il a eu lieu
  const tests = (await client.query(
    `SELECT to_char(t.horodatage, 'HH24:MI') AS heure, t.temps_ms, m.minutes_conduite AS minute
     FROM tests_reaction t
     LEFT JOIN mesures m ON m.trajet_id = t.trajet_id AND m.horodatage = t.horodatage
     WHERE t.trajet_id = $1 ORDER BY t.horodatage`,
    [trajet.id],
  )).rows;

  // Minutes de conduite où une pause a été prise
  const pauses = (await client.query(
    `SELECT m.minutes_conduite AS minute
     FROM alertes a JOIN mesures m ON m.trajet_id = a.trajet_id AND m.horodatage = a.horodatage
     WHERE a.trajet_id = $1 AND a.niveau = 'pause_prise' ORDER BY m.minutes_conduite`,
    [trajet.id],
  )).rows.map((p) => p.minute);

  const scoreActuel = courbe.length ? courbe.at(-1).score : 100;

  return {
    numero: trajet.id_local,
    conducteur: trajet.conducteur,
    date_debut: trajet.date_debut,
    date_fin: trajet.date_fin,
    distance_km: Number(trajet.distance_km),
    duree_conduite_minutes: courbe.length,
    score_actuel: scoreActuel,
    niveau: niveauDe(scoreActuel, reglages),
    minutes_sans_pause: Number(sansPause.minutes),
    nb_alertes: Number(compteurs.alertes),
    nb_pauses_conseillees: Number(compteurs.pauses_conseillees),
    nb_pauses_prises: Number(compteurs.pauses_prises),
    reaction_moyenne_ms: reaction.moyenne === null ? null : Number(reaction.moyenne),
    nb_tests_reaction: Number(reaction.tests),
    courbe,
    pauses,
    tests,
    alertes,
  };
}

async function exporter(client) {
  const reglages = lireReglages();

  const trajets = (await client.query(
    `SELECT t.id_local AS numero, t.conducteur, t.date_debut, t.distance_km,
            ROUND(AVG(m.score)) AS score_moyen, MIN(m.score) AS score_min, COUNT(m.id) AS minutes
     FROM trajets t JOIN mesures m ON m.trajet_id = t.id
     GROUP BY t.id ORDER BY t.date_debut DESC LIMIT 10`,
  )).rows.map((t) => ({
    ...t,
    distance_km: Number(t.distance_km),
    score_moyen: Number(t.score_moyen),
    minutes: Number(t.minutes),
  }));

  const reactionParHeure = (await client.query(
    `SELECT EXTRACT(HOUR FROM horodatage)::int AS heure, ROUND(AVG(temps_ms)) AS reaction_ms
     FROM tests_reaction GROUP BY heure ORDER BY heure`,
  )).rows.map((r) => ({ heure: r.heure, reaction_ms: Number(r.reaction_ms) }));

  const pausesParConducteur = (await client.query(
    `SELECT t.conducteur, COUNT(*) AS pauses_conseillees
     FROM alertes a JOIN trajets t ON t.id = a.trajet_id
     WHERE a.niveau = 'pause' GROUP BY t.conducteur ORDER BY pauses_conseillees DESC`,
  )).rows.map((p) => ({ conducteur: p.conducteur, pauses_conseillees: Number(p.pauses_conseillees) }));

  return {
    genere_le: new Date().toISOString(),
    boitier: config.boitierId,
    reglages,
    dernier_trajet: await dernierTrajet(client, reglages),
    trajets,
    reaction_par_heure: reactionParHeure,
    pauses_par_conducteur: pausesParConducteur,
  };
}

// Les dates PostgreSQL sans fuseau restent telles quelles (heure locale du boîtier)
pg.types.setTypeParser(1114, (valeur) => valeur.replace(' ', 'T'));

const client = new pg.Client(config.postgres);

try {
  await client.connect();
  const donnees = await exporter(client);
  mkdirSync(path.dirname(config.export), { recursive: true });
  writeFileSync(config.export, JSON.stringify(donnees, null, 2) + '\n');
  console.log(`EXPORT_OK=${path.relative(process.cwd(), config.export)}`);
} catch (erreur) {
  console.log(`ERREUR=${messageErreur(erreur)}`);
  process.exitCode = 1;
} finally {
  await client.end().catch(() => {});
}
