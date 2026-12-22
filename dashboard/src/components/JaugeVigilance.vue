<script setup>
import { computed } from 'vue';
import { libellesNiveau } from '../format.js';

const props = defineProps({
  score: { type: Number, required: true },
  niveau: { type: String, required: true },
  seuilAttention: { type: Number, required: true },
  seuilPause: { type: Number, required: true },
});

// Compteur sur 270°, comme sur un tableau de bord de voiture
const CX = 150;
const CY = 150;
const DEBUT = 135;
const OUVERTURE = 270;

function angle(valeur) {
  return DEBUT + (OUVERTURE * valeur) / 100;
}

function point(valeur, rayon) {
  const a = (angle(valeur) * Math.PI) / 180;
  return { x: CX + rayon * Math.cos(a), y: CY + rayon * Math.sin(a) };
}

function arc(de, a, rayon) {
  const p1 = point(de, rayon);
  const p2 = point(a, rayon);
  const grand = (OUVERTURE * (a - de)) / 100 > 180 ? 1 : 0;
  return `M ${p1.x} ${p1.y} A ${rayon} ${rayon} 0 ${grand} 1 ${p2.x} ${p2.y}`;
}

const zones = computed(() => [
  { chemin: arc(0, props.seuilPause - 0.6, 118), classe: 'pause' },
  { chemin: arc(props.seuilPause + 0.6, props.seuilAttention - 0.6, 118), classe: 'attention' },
  { chemin: arc(props.seuilAttention + 0.6, 100, 118), classe: 'vigilant' },
]);

const graduations = computed(() =>
  Array.from({ length: 21 }, (_, i) => {
    const v = i * 5;
    const majeure = v % 20 === 0;
    const a = point(v, 104);
    const b = point(v, majeure ? 94 : 99);
    const texte = point(v, 80);
    return { v, majeure, a, b, texte };
  }),
);

const valeur = computed(() => arc(0, Math.max(props.score, 0.5), 118));
const aiguille = computed(() => point(props.score, 118));

const messages = {
  vigilant: 'Tout va bien',
  attention: 'Votre vigilance baisse',
  pause: 'Arrêtez-vous dès que possible',
};
</script>

<template>
  <figure class="jauge" :class="niveau">
    <svg viewBox="0 0 300 270" role="img" :aria-label="`Score de vigilance : ${score} sur 100, ${libellesNiveau[niveau]}`">
      <defs>
        <filter id="lueur" x="-50%" y="-50%" width="200%" height="200%">
          <feGaussianBlur stdDeviation="5" result="flou" />
          <feMerge>
            <feMergeNode in="flou" />
            <feMergeNode in="SourceGraphic" />
          </feMerge>
        </filter>
      </defs>

      <path v-for="zone in zones" :key="zone.classe" :d="zone.chemin" class="zone" :class="zone.classe" />
      <path :d="valeur" class="valeur" filter="url(#lueur)" />
      <circle :cx="aiguille.x" :cy="aiguille.y" r="7" class="bout" />

      <g class="graduations">
        <line v-for="g in graduations" :key="g.v" :x1="g.a.x" :y1="g.a.y" :x2="g.b.x" :y2="g.b.y"
          :class="{ majeure: g.majeure }" />
        <template v-for="g in graduations" :key="`t${g.v}`">
          <text v-if="g.majeure" :x="g.texte.x" :y="g.texte.y" dominant-baseline="middle" text-anchor="middle">
            {{ g.v }}
          </text>
        </template>
      </g>

      <text x="150" y="146" class="score chiffre" text-anchor="middle">{{ score }}</text>
      <text x="150" y="176" class="unite" text-anchor="middle">SCORE DE VIGILANCE</text>
    </svg>

    <figcaption>
      <strong>{{ libellesNiveau[niveau] }}</strong>
      <span>{{ messages[niveau] }}</span>
    </figcaption>
  </figure>
</template>

<style scoped>
.jauge {
  margin: 0;
  display: flex;
  flex-direction: column;
  align-items: center;
}

svg {
  width: 100%;
  max-width: 320px;
  display: block;
}

.vigilant { --niveau: var(--vigilant); }
.attention { --niveau: var(--attention); }
.pause { --niveau: var(--pause); }

.zone {
  fill: none;
  stroke-width: 16;
  stroke: var(--niveau);
  opacity: 0.16;
}

.valeur {
  fill: none;
  stroke-width: 16;
  stroke-linecap: round;
  stroke: var(--niveau);
}

.bout {
  fill: #ffffff;
  stroke: var(--niveau);
  stroke-width: 4;
}

.graduations line {
  stroke: var(--sourd);
  stroke-width: 1.5;
}

.graduations line.majeure {
  stroke: var(--discret);
  stroke-width: 2;
}

.graduations text {
  fill: var(--discret);
  font-size: 11px;
  font-weight: 600;
}

.score {
  fill: var(--encre);
  font-size: 68px;
  font-weight: 800;
  letter-spacing: -0.03em;
}

.unite {
  fill: var(--discret);
  font-size: 10px;
  font-weight: 700;
  letter-spacing: 0.14em;
}

figcaption {
  margin-top: -36px;
  display: flex;
  flex-direction: column;
  align-items: center;
  gap: 2px;
}

strong {
  color: var(--niveau);
  font-size: 18px;
  font-weight: 800;
}

figcaption span {
  color: var(--discret);
  font-size: 14px;
}
</style>
