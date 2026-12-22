<script setup>
import { computed } from 'vue';
import { duree, secondes } from '../format.js';

const props = defineProps({
  tests: { type: Array, required: true },
});

const temps = computed(() => props.tests.map((t) => t.temps_ms));
const meilleur = computed(() => Math.min(...temps.value));
const pire = computed(() => Math.max(...temps.value));
const lents = computed(() => temps.value.filter((ms) => ms > LENT_MS).length);

// Échelle commune : de 0 à 1 seconde
const MAX_MS = 1000;
const NORMAL_MS = 450;
const LENT_MS = 600;

function position(ms) {
  return `${Math.min(ms, MAX_MS) / MAX_MS * 100}%`;
}

function etat(ms) {
  if (ms < 400) return { classe: 'vigilant', texte: 'Très bon' };
  if (ms <= LENT_MS) return { classe: 'attention', texte: 'Correct' };
  return { classe: 'pause', texte: 'Lent' };
}
</script>

<template>
  <div v-if="tests.length" class="tests">
    <div class="echelle">
      <span :style="{ left: position(NORMAL_MS) }">normal 0,45 s</span>
      <span :style="{ left: position(LENT_MS) }" class="lent">lent 0,60 s</span>
    </div>

    <ul>
      <li v-for="(test, i) in tests" :key="i">
        <div class="libelle">
          <strong>Test {{ i + 1 }}</strong>
          <span>après {{ duree(test.minute ?? 0) }}</span>
        </div>
        <div class="piste">
          <i class="repere" :style="{ left: position(NORMAL_MS) }"></i>
          <i class="repere lent" :style="{ left: position(LENT_MS) }"></i>
          <span class="barre" :class="etat(test.temps_ms).classe" :style="{ width: position(test.temps_ms) }"></span>
        </div>
        <div class="valeur">
          <strong class="chiffre">{{ secondes(test.temps_ms) }}</strong>
          <span :class="etat(test.temps_ms).classe">{{ etat(test.temps_ms).texte }}</span>
        </div>
      </li>
    </ul>
  </div>
  <p v-else class="vide">Aucun test de réaction sur ce trajet.</p>

  <dl v-if="tests.length" class="bilan">
    <div>
      <dt>Meilleur temps</dt>
      <dd class="chiffre">{{ secondes(meilleur) }}</dd>
    </div>
    <div>
      <dt>Moins bon temps</dt>
      <dd class="chiffre">{{ secondes(pire) }}</dd>
    </div>
    <div>
      <dt>Réflexes lents</dt>
      <dd class="chiffre">{{ lents }} sur {{ tests.length }}</dd>
    </div>
  </dl>
</template>

<style scoped>
.tests {
  --colonne-gauche: 96px;
  --colonne-droite: 76px;
}

.echelle {
  position: relative;
  height: 18px;
  margin: 0 var(--colonne-droite) 6px var(--colonne-gauche);
  font-size: 11px;
  color: var(--discret);
}

.echelle span {
  position: absolute;
  transform: translateX(-50%);
  white-space: nowrap;
}

.echelle .lent {
  color: var(--pause);
}

ul {
  list-style: none;
  margin: 0;
  padding: 0;
  display: grid;
  gap: 14px;
}

li {
  display: grid;
  grid-template-columns: var(--colonne-gauche) 1fr var(--colonne-droite);
  align-items: center;
}

.libelle,
.valeur {
  display: flex;
  flex-direction: column;
  line-height: 1.25;
}

.libelle strong {
  color: var(--encre);
  font-size: 14px;
}

.libelle span,
.valeur span {
  font-size: 12px;
  color: var(--discret);
}

.valeur {
  align-items: flex-end;
}

.valeur strong {
  color: var(--encre);
  font-size: 15px;
}

.piste {
  position: relative;
  height: 10px;
  border-radius: 5px;
  background: var(--piste);
}

.barre {
  position: absolute;
  inset: 0 auto 0 0;
  border-radius: 5px;
}

.repere {
  position: absolute;
  top: -5px;
  bottom: -5px;
  width: 1px;
  background: var(--discret);
  opacity: 0.6;
  z-index: 1;
}

.repere.lent {
  background: var(--pause);
}

.barre.vigilant { background: var(--vigilant); }
.barre.attention { background: var(--attention); }
.barre.pause { background: var(--pause); }

.valeur .vigilant { color: var(--vigilant); }
.valeur .attention { color: var(--attention); }
.valeur .pause { color: var(--pause); }

.vide {
  margin: 0;
  color: var(--discret);
}

.bilan {
  display: grid;
  grid-template-columns: repeat(3, 1fr);
  gap: 12px;
  margin: 28px 0 0;
  padding-top: 20px;
  border-top: 1px solid var(--trait);
}

.bilan dt {
  font-size: 12px;
  color: var(--discret);
}

@media (max-width: 600px) {
  .tests {
    --colonne-gauche: 78px;
    --colonne-droite: 62px;
  }

  .echelle {
    display: none;
  }
}

.bilan dd {
  margin: 4px 0 0;
  font-size: 20px;
  font-weight: 800;
  color: var(--encre);
}
</style>
