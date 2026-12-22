<script setup>
import { onBeforeUnmount, onMounted, ref } from 'vue';
import { Chart, couleur, stylesCommuns } from '../graphiques.js';
import { secondes } from '../format.js';

const props = defineProps({
  mesures: { type: Array, required: true },
});

const canvas = ref(null);
let graphique;

onMounted(() => {
  if (!props.mesures.length) return;
  stylesCommuns();

  const heures = props.mesures.map((m) => `${m.heure} h`);

  graphique = new Chart(canvas.value, {
    data: {
      labels: heures,
      datasets: [
        {
          type: 'bar',
          data: props.mesures.map((m) => m.reaction_ms),
          backgroundColor: props.mesures.map((m) => (m.reaction_ms > 600 ? couleur('pause') : couleur('encre'))),
          borderRadius: 4,
          maxBarThickness: 28,
        },
        {
          type: 'line',
          data: heures.map(() => 600),
          borderColor: couleur('pause'),
          borderWidth: 1.5,
          borderDash: [5, 5],
          pointRadius: 0,
        },
      ],
    },
    options: {
      maintainAspectRatio: false,
      scales: {
        x: { grid: { display: false }, border: { color: couleur('trait') } },
        y: {
          beginAtZero: true,
          suggestedMax: 800,
          grid: { color: couleur('trait') },
          border: { display: false },
          ticks: { callback: (v) => secondes(v) },
        },
      },
      plugins: {
        tooltip: {
          filter: (item) => item.datasetIndex === 0,
          displayColors: false,
          callbacks: { label: (item) => `Réaction moyenne ${secondes(item.parsed.y)}` },
        },
      },
    },
  });
});

onBeforeUnmount(() => graphique?.destroy());
</script>

<template>
  <div v-if="mesures.length" class="zone">
    <canvas ref="canvas" aria-label="Temps de réaction moyen selon l'heure" role="img"></canvas>
  </div>
  <p v-else class="vide">Pas encore de test de réaction.</p>
</template>

<style scoped>
.zone {
  position: relative;
  height: 220px;
}

.vide {
  color: var(--discret);
  margin: 0;
}
</style>
