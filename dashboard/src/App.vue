<script setup>
import { computed, onMounted, ref } from 'vue';
import JaugeVigilance from './components/JaugeVigilance.vue';
import CourbeScore from './components/CourbeScore.vue';
import ListeAlertes from './components/ListeAlertes.vue';
import TableTrajets from './components/TableTrajets.vue';
import ReactionHeures from './components/ReactionHeures.vue';
import { dateCourte, dateLongue, duree, pluriel, secondes } from './format.js';

const donnees = ref(null);
const erreur = ref('');

// data.json est produit par sync/export.js (option 6 du boîtier)
onMounted(async () => {
  try {
    const reponse = await fetch(`${import.meta.env.BASE_URL}data.json`, { cache: 'no-store' });
    if (!reponse.ok) throw new Error(reponse.statusText);
    donnees.value = await reponse.json();
  } catch {
    erreur.value = 'Impossible de lire les données. Lancez la synchronisation depuis le boîtier (option 6).';
  }
});

const trajet = computed(() => donnees.value?.dernier_trajet);
const reglages = computed(() => donnees.value?.reglages);
const restantAvantPause = computed(() => reglages.value.pause_max_minutes - trajet.value.minutes_sans_pause);
</script>

<template>
  <div class="page">
    <header class="entete">
      <div class="marque">
        <svg class="logo" viewBox="0 0 32 32" aria-hidden="true">
          <rect width="32" height="32" rx="8" />
          <path d="M8 21a8 8 0 0 1 16 0" />
          <path class="aiguille" d="M16 21l4-6" />
        </svg>
        <div>
          <h1>VigiDrive</h1>
          <p>Suivi de la vigilance<template v-if="trajet"> · {{ trajet.conducteur }}</template></p>
        </div>
      </div>
      <p v-if="donnees" class="maj">Mis à jour le {{ dateLongue(donnees.genere_le) }}</p>
    </header>

    <p v-if="erreur" class="etat">{{ erreur }}</p>
    <p v-else-if="!donnees" class="etat">Chargement des données…</p>
    <p v-else-if="!trajet" class="etat">
      Aucun trajet synchronisé pour l'instant. Faites un trajet sur le boîtier, puis lancez la synchronisation.
    </p>

    <main v-else>
      <section class="resume">
        <JaugeVigilance :score="trajet.score_actuel" :niveau="trajet.niveau" />

        <dl class="indicateurs">
          <div>
            <dt>Conduite sans pause</dt>
            <dd class="chiffre">{{ duree(trajet.minutes_sans_pause) }}</dd>
            <p :class="{ alerte: restantAvantPause <= 15 }">
              <template v-if="restantAvantPause > 0">pause conseillée dans {{ duree(restantAvantPause) }}</template>
              <template v-else>au-delà des {{ duree(reglages.pause_max_minutes) }} conseillées</template>
            </p>
          </div>
          <div>
            <dt>Alertes du trajet</dt>
            <dd class="chiffre">{{ trajet.nb_alertes }}</dd>
            <p>
              {{ pluriel(trajet.nb_pauses_conseillees, 'pause conseillée', 'pauses conseillées') }},
              {{ pluriel(trajet.nb_pauses_prises, 'prise', 'prises') }}
            </p>
          </div>
          <div>
            <dt>Réaction moyenne</dt>
            <dd class="chiffre">{{ secondes(trajet.reaction_moyenne_ms) }}</dd>
            <p>{{ pluriel(trajet.nb_tests_reaction, 'test', 'tests') }} · normal autour de 0,45 s</p>
          </div>
        </dl>
      </section>

      <section class="grille">
        <article class="bloc">
          <header class="titre-bloc">
            <h2>Score pendant le trajet n°{{ trajet.numero }}</h2>
            <p>
              {{ dateCourte(trajet.date_debut) }} · {{ Math.round(trajet.distance_km) }} km ·
              {{ duree(trajet.duree_conduite_minutes) }} de conduite
            </p>
          </header>
          <CourbeScore :points="trajet.courbe" :reglages="reglages" />
        </article>

        <article class="bloc">
          <header class="titre-bloc">
            <h2>Dernières alertes</h2>
          </header>
          <ListeAlertes :alertes="trajet.alertes" />
        </article>
      </section>

      <section class="grille grille-bas">
        <article class="bloc">
          <header class="titre-bloc">
            <h2>Trajets synchronisés</h2>
          </header>
          <TableTrajets :trajets="donnees.trajets" :reglages="reglages" />
        </article>

        <article class="bloc">
          <header class="titre-bloc">
            <h2>Réaction selon l'heure</h2>
            <p>Moyenne de tous les tests · en rouge au-delà de 0,60 s</p>
          </header>
          <ReactionHeures :mesures="donnees.reaction_par_heure" />
        </article>
      </section>
    </main>

    <footer class="pied">
      <p>Le score de vigilance suit une règle simplifiée de démonstration, ce n'est pas une mesure médicale.</p>
      <p>
        Boîtier {{ donnees?.boitier ?? 'VD-001' }} ·
        <a href="https://github.com/Senami01/vigidrive">Code source</a>
      </p>
    </footer>
  </div>
</template>

<style scoped>
.page {
  max-width: 1180px;
  margin: 0 auto;
  padding: 32px 24px 40px;
}

.entete {
  display: flex;
  justify-content: space-between;
  align-items: center;
  gap: 16px;
  flex-wrap: wrap;
  margin-bottom: 36px;
}

.marque {
  display: flex;
  align-items: center;
  gap: 14px;
}

.logo {
  width: 40px;
  height: 40px;
}

.logo rect { fill: var(--encre); }
.logo path { fill: none; stroke: var(--fond); stroke-width: 3; stroke-linecap: round; }
.logo .aiguille { stroke: #e0a526; }

h1 {
  font-size: 22px;
  line-height: 1.1;
}

.marque p,
.maj {
  margin: 2px 0 0;
  color: var(--discret);
  font-size: 14px;
}

.etat {
  padding: 48px 0;
  color: var(--texte);
  font-size: 16px;
  text-align: center;
}

.resume {
  display: flex;
  align-items: center;
  gap: 48px;
  padding: 8px 0 36px;
  border-bottom: 1px solid var(--trait);
  margin-bottom: 28px;
}

.indicateurs {
  flex: 1;
  display: grid;
  grid-template-columns: repeat(3, 1fr);
  margin: 0;
}

.indicateurs > div {
  padding: 0 28px;
  border-left: 1px solid var(--trait);
}

dt {
  font-size: 13px;
  font-weight: 600;
  color: var(--discret);
}

dd {
  margin: 6px 0 4px;
  font-size: 34px;
  font-weight: 800;
  color: var(--encre);
  letter-spacing: -0.02em;
  line-height: 1.1;
}

.indicateurs p {
  margin: 0;
  font-size: 13px;
  color: var(--discret);
}

.indicateurs p.alerte {
  color: var(--pause);
  font-weight: 600;
}

.grille {
  display: grid;
  grid-template-columns: minmax(0, 2fr) minmax(0, 1fr);
  gap: 20px;
  margin-bottom: 20px;
}

.grille-bas {
  grid-template-columns: minmax(0, 3fr) minmax(0, 2fr);
}

.bloc {
  background: var(--surface);
  border: 1px solid var(--trait);
  border-radius: 14px;
  padding: 22px 24px;
}

.titre-bloc {
  margin-bottom: 18px;
}

.titre-bloc h2 {
  font-size: 16px;
}

.titre-bloc p {
  margin: 2px 0 0;
  font-size: 13px;
  color: var(--discret);
}

.pied {
  display: flex;
  justify-content: space-between;
  gap: 16px;
  flex-wrap: wrap;
  margin-top: 32px;
  font-size: 13px;
  color: var(--discret);
}

.pied p {
  margin: 0;
}

@media (max-width: 900px) {
  .resume {
    flex-direction: column;
    gap: 28px;
  }

  .indicateurs {
    width: 100%;
  }

  .grille,
  .grille-bas {
    grid-template-columns: minmax(0, 1fr);
  }
}

@media (max-width: 600px) {
  .page {
    padding: 24px 16px 32px;
  }

  .indicateurs {
    grid-template-columns: 1fr;
    gap: 20px;
  }

  .indicateurs > div {
    padding: 0 0 0 16px;
  }

  dd {
    font-size: 28px;
  }
}
</style>
