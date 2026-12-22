import { existsSync } from 'node:fs';
import path from 'node:path';

const dossier = import.meta.dirname;
const fichierEnv = path.join(dossier, '.env');
if (existsSync(fichierEnv)) process.loadEnvFile(fichierEnv);

// Les chemins sont donnés depuis la racine du projet
const racine = path.resolve(dossier, '..');
const chemin = (valeur, defaut) => path.resolve(racine, valeur ?? defaut);

export const config = {
  boitierId: process.env.BOITIER_ID ?? 'VD-001',
  sqlite: chemin(process.env.SQLITE_PATH, 'data/vigidrive.db'),
  reglages: chemin(process.env.REGLAGES_PATH, 'data/reglages.conf'),
  export: chemin(process.env.EXPORT_PATH, 'dashboard/public/data.json'),
  postgres: {
    host: process.env.PGHOST ?? 'localhost',
    port: Number(process.env.PGPORT ?? 5433),
    user: process.env.PGUSER ?? 'vigidrive',
    password: process.env.PGPASSWORD ?? 'vigidrive',
    database: process.env.PGDATABASE ?? 'vigidrive',
  },
};

// Message lisible quand PostgreSQL ne répond pas
export function messageErreur(erreur) {
  if (erreur.code === 'ECONNREFUSED') return 'PostgreSQL injoignable, lancez "docker compose up -d"';
  if (erreur.code === 'SQLITE_CANTOPEN') return 'Base SQLite introuvable, faites d\'abord un trajet';
  return erreur.message;
}
