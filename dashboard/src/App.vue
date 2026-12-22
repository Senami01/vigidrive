<script setup>
import { computed, onMounted, ref } from 'vue';
import JaugeVigilance from './components/JaugeVigilance.vue';
import CourbeScore from './components/CourbeScore.vue';
import TestsReaction from './components/TestsReaction.vue';
import ListeAlertes from './components/ListeAlertes.vue';
import TableTrajets from './components/TableTrajets.vue';
import { dateTrajet, duree, pluriel, secondes } from './format.js';

const base = import.meta.env.BASE_URL;
const donnees = ref(null);
const erreur = ref('');

// data.json est produit par sync/export.js (option 6 du boîtier)
onMounted(async () => {
  try {
    const reponse = await fetch(`${base}data.json`, { cache: 'no-store' });
    if (!reponse.ok) throw new Error(reponse.statusText);
    donnees.value = await reponse.json();
  } catch {
    erreur.value = 'Impossible de lire les données. Lancez la synchronisation depuis le boîtier (option 6).';
  }
});

const trajet = computed(() => donnees.value?.dernier_trajet);
const reglages = computed(() => donnees.value?.reglages);

const partConduite = computed(() =>
  Math.min(100, (trajet.value.minutes_sans_pause / reglages.value.pause_max_minutes) * 100),
);
const restantAvantPause = computed(() => reglages.value.pause_max_minutes - trajet.value.minutes_sans_pause);

const niveauConduite = computed(() => {
  if (restantAvantPause.value <= 0) return 'pause';
  if (restantAvantPause.value <= 15) return 'attention';
  return 'vigilant';
});

const niveauReaction = computed(() => {
  const ms = trajet.value.reaction_moyenne_ms;
  if (ms == null || ms < 400) return 'vigilant';
  return ms <= 600 ? 'attention' : 'pause';
});
</script>

<template>
  <div class="bandeau">
    <header class="entete page">
      <img :src="`${base}logo.svg`" alt="" class="logo" />
      <span class="nom">VigiDrive</span>
      <p v-if="trajet" class="date-trajet">Trajet du <strong>{{ dateTrajet(trajet.date_debut) }}</strong></p>
    </header>

    <section v-if="trajet" class="page">
      <div class="carte carte-resume resume">
        <JaugeVigilance
          :score="trajet.score_actuel"
          :niveau="trajet.niveau"
          :seuil-attention="reglages.seuil_attention"
          :seuil-pause="reglages.seuil_pause"
        />

        <div class="indicateurs">
          <div class="indicateur">
            <h3>Conduite sans pause</h3>
            <p class="valeur chiffre">{{ duree(trajet.minutes_sans_pause) }}</p>
            <div class="ligne"><span :class="niveauConduite" :style="{ width: `${partConduite}%` }"></span></div>
            <p class="detail">
              <template v-if="restantAvantPause > 0">Pause conseillée dans {{ duree(restantAvantPause) }}</template>
              <template v-else>Au-delà des {{ duree(reglages.pause_max_minutes) }} conseillées</template>
            </p>
          </div>

          <div class="indicateur">
            <h3>Réaction moyenne</h3>
            <p class="valeur chiffre" :class="`texte-${niveauReaction}`">{{ secondes(trajet.reaction_moyenne_ms) }}</p>
            <div class="ligne">
              <span :class="niveauReaction" :style="{ width: `${Math.min(100, (trajet.reaction_moyenne_ms ?? 0) / 10)}%` }"></span>
            </div>
            <p class="detail">{{ pluriel(trajet.nb_tests_reaction, 'test', 'tests') }} · normale autour de 0,45 s</p>
          </div>

          <div class="indicateur">
            <h3>Alertes du trajet</h3>
            <p class="valeur chiffre">{{ trajet.nb_alertes }}</p>
            <p class="detail">
              {{ pluriel(trajet.nb_pauses_conseillees, 'pause conseillée', 'pauses conseillées') }},
              {{ pluriel(trajet.nb_pauses_prises, 'prise', 'prises') }}
            </p>
          </div>

          <div class="indicateur">
            <h3>Distance parcourue</h3>
            <p class="valeur chiffre">{{ Math.round(trajet.distance_km) }} <small>km</small></p>
            <p class="detail">{{ duree(trajet.duree_conduite_minutes) }} de conduite</p>
          </div>
        </div>
      </div>
    </section>
  </div>

  <div class="page corps">
    <p v-if="erreur" class="etat">{{ erreur }}</p>
    <p v-else-if="!donnees" class="etat">Chargement…</p>
    <p v-else-if="!trajet" class="etat">
      Aucun trajet synchronisé pour l'instant. Faites un trajet sur le boîtier, puis lancez la synchronisation.
    </p>

    <main v-else>
      <section class="carte">
        <div class="titre">
          <h2>Évolution du score pendant le trajet</h2>
          <p>Le score baisse avec la fatigue et remonte à chaque pause.</p>
        </div>
        <CourbeScore :points="trajet.courbe" :pauses="trajet.pauses ?? []" :reglages="reglages" />
      </section>

      <section class="duo">
        <div class="carte">
          <div class="titre">
            <h2>Tests de réaction</h2>
            <p>Un test toutes les 30 minutes. Plus la barre est courte, meilleur est le réflexe.</p>
          </div>
          <TestsReaction :tests="trajet.tests ?? []" />
        </div>

        <div class="carte">
          <div class="titre">
            <h2>Dernières alertes</h2>
            <p>Les plus récentes en premier.</p>
          </div>
          <ListeAlertes :alertes="trajet.alertes" />
        </div>
      </section>

      <section class="carte">
        <div class="titre">
          <h2>Historique des trajets</h2>
          <p>Tous les trajets envoyés à la base centrale.</p>
        </div>
        <TableTrajets :trajets="donnees.trajets" :reglages="reglages" />
      </section>
    </main>

    <footer class="pied">
      <p>Score indicatif calculé avec une règle simplifiée, sans valeur médicale.</p>
      <a href="https://github.com/Senami01/vigidrive">github.com/Senami01/vigidrive</a>
    </footer>
  </div>
</template>

<style scoped>
.page {
  max-width: 1200px;
  margin: 0 auto;
  padding-left: 32px;
  padding-right: 32px;
}

.entete {
  display: flex;
  align-items: center;
  gap: 12px;
  padding-top: 28px;
  padding-bottom: 28px;
}

.date-trajet {
  margin: 0 0 0 auto;
  font-size: 14px;
  color: var(--discret);
}

.date-trajet strong {
  color: var(--encre);
  font-weight: 700;
}

.logo {
  width: 46px;
  height: auto;
  display: block;
}

.nom {
  font-size: 26px;
  font-weight: 800;
  color: var(--encre);
  letter-spacing: -0.01em;
}

.etat {
  padding: 64px 0;
  text-align: center;
  font-size: 16px;
}

.corps {
  padding-top: 20px;
  padding-bottom: 40px;
}

main {
  display: grid;
  grid-template-columns: minmax(0, 1fr);
  gap: 20px;
}

.resume {
  display: grid;
  grid-template-columns: 320px minmax(0, 1fr);
  gap: 48px;
  align-items: center;
}

.indicateurs {
  display: grid;
  grid-template-columns: repeat(2, minmax(0, 1fr));
}

.indicateur {
  display: flex;
  flex-direction: column;
  padding: 24px 30px;
}

/* Traits fins entre les quatre indicateurs */
.indicateur:nth-child(odd) {
  border-right: 1px solid var(--trait);
  padding-left: 0;
}

.indicateur:nth-child(-n + 2) {
  border-bottom: 1px solid var(--trait);
  padding-top: 0;
}

.indicateur:nth-child(n + 3) {
  padding-bottom: 0;
}

.indicateur h3 {
  font-size: 13px;
  font-weight: 600;
  color: var(--discret);
}

.valeur {
  margin: 10px 0 14px;
  font-size: 40px;
  font-weight: 800;
  line-height: 1;
  color: var(--encre);
  letter-spacing: -0.03em;
}

.valeur small {
  font-size: 18px;
  font-weight: 700;
  color: var(--discret);
  letter-spacing: 0;
}

.ligne {
  height: 6px;
  border-radius: 3px;
  background: var(--piste);
  overflow: hidden;
  margin-bottom: 12px;
}

.ligne span {
  display: block;
  height: 100%;
  border-radius: 3px;
}

.ligne .vigilant { background: var(--vigilant); }
.ligne .attention { background: var(--attention); }
.ligne .pause { background: var(--pause); }

.texte-vigilant { color: var(--vigilant); }
.texte-attention { color: var(--attention); }
.texte-pause { color: var(--pause); }

.detail {
  margin: auto 0 0;
  font-size: 13px;
  color: var(--discret);
}

.titre {
  margin-bottom: 24px;
}

.titre h2 {
  font-size: 18px;
}

.titre p {
  margin: 4px 0 0;
  font-size: 14px;
  color: var(--discret);
}

.duo {
  display: grid;
  grid-template-columns: minmax(0, 3fr) minmax(0, 2fr);
  gap: 20px;
}

.pied {
  display: flex;
  justify-content: space-between;
  flex-wrap: wrap;
  gap: 12px;
  margin-top: 32px;
  font-size: 13px;
  color: var(--sourd);
}

.pied p {
  margin: 0;
}

.pied a {
  color: var(--discret);
  text-decoration: none;
}

.pied a:hover {
  color: var(--encre);
}

@media (max-width: 1000px) {
  .resume,
  .duo {
    grid-template-columns: minmax(0, 1fr);
    gap: 28px;
  }
}

@media (max-width: 600px) {
  .page {
    padding-left: 16px;
    padding-right: 16px;
  }

  .indicateur {
    padding: 18px 14px;
  }

  .valeur {
    font-size: 30px;
  }
}
</style>
