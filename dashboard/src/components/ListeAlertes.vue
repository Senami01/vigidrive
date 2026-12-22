<script setup>
import { libellesAlerte } from '../format.js';

defineProps({
  alertes: { type: Array, required: true },
});
</script>

<template>
  <ol v-if="alertes.length" class="alertes">
    <li v-for="(alerte, i) in alertes" :key="i">
      <time class="chiffre">{{ alerte.heure }}</time>
      <div>
        <span class="niveau" :class="alerte.niveau">{{ libellesAlerte[alerte.niveau] }}</span>
        <p>{{ alerte.message }}</p>
      </div>
    </li>
  </ol>
  <p v-else class="vide">Aucune alerte sur ce trajet.</p>
</template>

<style scoped>
.alertes {
  list-style: none;
  margin: 0;
  padding: 0;
}

li {
  display: grid;
  grid-template-columns: 48px 1fr;
  gap: 12px;
  padding: 12px 0;
  border-top: 1px solid var(--trait);
}

li:first-child {
  border-top: 0;
  padding-top: 0;
}

time {
  color: var(--discret);
  font-size: 13px;
  padding-top: 1px;
}

.niveau {
  font-size: 12px;
  font-weight: 700;
  text-transform: uppercase;
  letter-spacing: 0.04em;
}

.attention { color: var(--attention); }
.pause { color: var(--pause); }
.pause_prise { color: var(--vigilant); }
.pause_ignoree { color: var(--ignore); }

p {
  margin: 2px 0 0;
  color: var(--encre);
  font-size: 14px;
}

.vide {
  color: var(--discret);
  margin: 0;
}
</style>
