<script setup>
import { computed } from 'vue';
import { libellesNiveau } from '../format.js';

const props = defineProps({
  score: { type: Number, required: true },
  niveau: { type: String, required: true },
});

const messages = {
  vigilant: 'Tout va bien',
  attention: 'Votre vigilance baisse',
  pause: 'Arrêtez-vous dès que possible',
};

const remplissage = computed(() => `${props.score} 100`);
</script>

<template>
  <figure class="jauge" :class="niveau">
    <svg viewBox="0 0 220 124" role="img" :aria-label="`Score de vigilance : ${score} sur 100`">
      <path class="piste" d="M 20 112 A 90 90 0 0 1 200 112" pathLength="100" />
      <path class="valeur" d="M 20 112 A 90 90 0 0 1 200 112" pathLength="100" :stroke-dasharray="remplissage" />
    </svg>
    <figcaption>
      <span class="score chiffre">{{ score }}</span>
      <span class="sur">/ 100</span>
      <strong>{{ libellesNiveau[niveau] }}</strong>
      <span class="message">{{ messages[niveau] }}</span>
    </figcaption>
  </figure>
</template>

<style scoped>
.jauge {
  position: relative;
  margin: 0;
  width: 240px;
  padding-bottom: 44px;
  flex-shrink: 0;
}

svg {
  width: 100%;
  display: block;
}

path {
  fill: none;
  stroke-width: 14;
  stroke-linecap: round;
}

.piste {
  stroke: var(--trait);
}

.valeur {
  stroke: var(--couleur-niveau);
  transition: stroke-dasharray 0.8s ease;
}

.vigilant { --couleur-niveau: var(--vigilant); }
.attention { --couleur-niveau: var(--attention); }
.pause { --couleur-niveau: var(--pause); }

figcaption {
  position: absolute;
  inset: 34px 0 0;
  display: flex;
  flex-direction: column;
  align-items: center;
  text-align: center;
}

.score {
  font-size: 52px;
  font-weight: 800;
  line-height: 1;
  color: var(--encre);
  letter-spacing: -0.03em;
}

.sur {
  font-size: 13px;
  color: var(--discret);
  margin-top: 2px;
}

strong {
  margin-top: 26px;
  color: var(--couleur-niveau);
  font-size: 15px;
}

.message {
  font-size: 13px;
  color: var(--discret);
}
</style>
