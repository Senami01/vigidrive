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
      <div class="contenu">
        <span class="etiquette" :class="alerte.niveau">{{ libellesAlerte[alerte.niveau] }}</span>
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
  grid-template-columns: 52px 1fr;
  gap: 14px;
  padding: 13px 0;
  border-top: 1px solid var(--trait);
}

li:first-child {
  border-top: 0;
  padding-top: 2px;
}

time {
  color: var(--discret);
  font-size: 13px;
  font-weight: 600;
  padding-top: 3px;
}

.etiquette {
  display: inline-block;
  padding: 2px 9px;
  border-radius: 999px;
  font-size: 11px;
  font-weight: 700;
  letter-spacing: 0.04em;
  text-transform: uppercase;
}

.attention { color: var(--attention); background: rgba(245, 158, 11, 0.16); }
.pause { color: var(--pause); background: rgba(239, 68, 68, 0.15); }
.pause_prise { color: var(--vigilant); background: rgba(16, 185, 129, 0.15); }
.pause_ignoree { color: var(--discret); background: var(--piste); }

p {
  margin: 5px 0 0;
  color: var(--encre);
  font-size: 14px;
}

.vide {
  margin: 0;
  color: var(--discret);
}
</style>
