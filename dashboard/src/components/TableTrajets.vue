<script setup>
import { dateCourte, duree } from '../format.js';

const props = defineProps({
  trajets: { type: Array, required: true },
  reglages: { type: Object, required: true },
});

function niveau(score) {
  if (score >= props.reglages.seuil_attention) return 'vigilant';
  if (score >= props.reglages.seuil_pause) return 'attention';
  return 'pause';
}
</script>

<template>
  <div class="defilement">
    <table>
      <thead>
        <tr>
          <th>Trajet</th>
          <th>Départ</th>
          <th class="nombre">Conduite</th>
          <th class="nombre">Distance</th>
          <th>Score moyen</th>
          <th class="nombre">Score le plus bas</th>
        </tr>
      </thead>
      <tbody>
        <tr v-for="t in trajets" :key="t.numero">
          <td class="numero chiffre">n°{{ t.numero }}</td>
          <td>{{ dateCourte(t.date_debut) }}</td>
          <td class="nombre chiffre">{{ duree(t.minutes) }}</td>
          <td class="nombre chiffre">{{ Math.round(t.distance_km) }} km</td>
          <td>
            <div class="score">
              <span class="barre"><span :class="niveau(t.score_moyen)" :style="{ width: `${t.score_moyen}%` }"></span></span>
              <span class="chiffre">{{ t.score_moyen }}</span>
            </div>
          </td>
          <td class="nombre chiffre">
            <span class="minimum" :class="niveau(t.score_min)">{{ t.score_min }}</span>
          </td>
        </tr>
      </tbody>
    </table>
  </div>
</template>

<style scoped>
.defilement {
  overflow-x: auto;
}

table {
  width: 100%;
  border-collapse: collapse;
  min-width: 560px;
  font-size: 14px;
}

th {
  text-align: left;
  font-size: 12px;
  font-weight: 600;
  color: var(--discret);
  padding: 0 16px 12px 0;
}

td {
  padding: 13px 16px 13px 0;
  border-top: 1px solid var(--trait);
  color: var(--texte);
  white-space: nowrap;
}

.numero {
  color: var(--encre);
  font-weight: 700;
}

.nombre {
  text-align: right;
}

.score {
  display: flex;
  align-items: center;
  gap: 12px;
  color: var(--encre);
  font-weight: 600;
}

.barre {
  width: 110px;
  height: 6px;
  border-radius: 3px;
  background: var(--piste);
  overflow: hidden;
}

.barre span {
  display: block;
  height: 100%;
  border-radius: 3px;
}

.barre .vigilant { background: var(--vigilant); }
.barre .attention { background: var(--attention); }
.barre .pause { background: var(--pause); }

.minimum {
  font-weight: 700;
}

.minimum.vigilant { color: var(--vigilant); }
.minimum.attention { color: var(--attention); }
.minimum.pause { color: var(--pause); }
</style>
