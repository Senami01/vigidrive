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
          <th>N°</th>
          <th>Départ</th>
          <th class="nombre">Conduite</th>
          <th class="nombre">Distance</th>
          <th>Score moyen</th>
          <th class="nombre">Minimum</th>
        </tr>
      </thead>
      <tbody>
        <tr v-for="t in trajets" :key="t.numero">
          <td class="chiffre">{{ t.numero }}</td>
          <td>{{ dateCourte(t.date_debut) }}</td>
          <td class="nombre chiffre">{{ duree(t.minutes) }}</td>
          <td class="nombre chiffre">{{ Math.round(t.distance_km) }} km</td>
          <td>
            <div class="score">
              <span class="chiffre">{{ t.score_moyen }}</span>
              <span class="barre"><span :class="niveau(t.score_moyen)" :style="{ width: `${t.score_moyen}%` }"></span></span>
            </div>
          </td>
          <td class="nombre chiffre" :class="`texte-${niveau(t.score_min)}`">{{ t.score_min }}</td>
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
  font-size: 14px;
  min-width: 480px;
}

th {
  text-align: left;
  font-size: 12px;
  font-weight: 600;
  color: var(--discret);
  padding: 0 12px 10px 0;
}

td {
  padding: 11px 12px 11px 0;
  border-top: 1px solid var(--trait);
  color: var(--encre);
  white-space: nowrap;
}

.nombre {
  text-align: right;
}

.score {
  display: flex;
  align-items: center;
  gap: 10px;
}

.score .chiffre {
  width: 22px;
}

.barre {
  flex: 1;
  max-width: 120px;
  height: 6px;
  border-radius: 3px;
  background: var(--trait);
  overflow: hidden;
}

.barre span {
  display: block;
  height: 100%;
  border-radius: 3px;
}

.vigilant { background: var(--vigilant); }
.attention { background: var(--attention); }
.pause { background: var(--pause); }

.texte-vigilant { color: var(--vigilant); }
.texte-attention { color: var(--attention); }
.texte-pause { color: var(--pause); font-weight: 700; }
</style>
