// 112 -> "1 h 52" (espaces insécables pour ne pas couper la durée)
export function duree(minutes) {
  const h = Math.floor(minutes / 60);
  const m = String(minutes % 60).padStart(2, '0');
  return h ? `${h} h ${m}` : `${minutes} min`;
}

// pluriel(2, 'pause conseillée', 'pauses conseillées') -> "2 pauses conseillées"
export function pluriel(nombre, singulier, plurielForme) {
  return `${nombre} ${nombre > 1 ? plurielForme : singulier}`;
}

// 520 -> "0,52 s"
export function secondes(ms) {
  if (ms == null) return '—';
  return `${(ms / 1000).toFixed(2).replace('.', ',')} s`;
}

// "2026-12-22T13:31:52" -> "22 déc., 13:31"
export function dateCourte(iso) {
  const date = new Date(iso);
  return date.toLocaleString('fr-FR', { day: 'numeric', month: 'short', hour: '2-digit', minute: '2-digit' });
}

export function dateLongue(iso) {
  const date = new Date(iso);
  return date.toLocaleString('fr-FR', { day: 'numeric', month: 'long', year: 'numeric', hour: '2-digit', minute: '2-digit' });
}

export const libellesNiveau = {
  vigilant: 'Vigilant',
  attention: 'Attention',
  pause: 'Pause conseillée',
};

export const libellesAlerte = {
  attention: 'Attention',
  pause: 'Pause',
  pause_prise: 'Pause prise',
  pause_ignoree: 'Pause ignorée',
};

// "2026-12-20T13:49:00" -> "20 décembre 2026 : 13 h 49"
export function dateTrajet(iso) {
  const date = new Date(iso);
  const jour = date.toLocaleDateString('fr-FR', { day: 'numeric', month: 'long', year: 'numeric' });
  const minutes = String(date.getMinutes()).padStart(2, '0');
  return `${jour} : ${date.getHours()}\u00a0h\u00a0${minutes}`;
}
