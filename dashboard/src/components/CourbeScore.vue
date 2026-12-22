<script setup>
import { onBeforeUnmount, onMounted, ref } from 'vue';
import { Chart, couleur, libelleSeuils, stylesCommuns } from '../graphiques.js';
import { duree } from '../format.js';

const props = defineProps({
  points: { type: Array, required: true },
  reglages: { type: Object, required: true },
});

const canvas = ref(null);
let graphique;

function seuil(valeur, nom, libelle) {
  const fin = props.points.at(-1)?.minute ?? 0;
  return {
    data: [{ x: 0, y: valeur }, { x: fin, y: valeur }],
    borderColor: couleur(nom),
    borderWidth: 1.5,
    borderDash: [5, 5],
    pointRadius: 0,
    libelle,
  };
}

onMounted(() => {
  stylesCommuns();
  const ctx = canvas.value.getContext('2d');

  // Dégradé discret sous la courbe
  const degrade = ctx.createLinearGradient(0, 0, 0, 280);
  degrade.addColorStop(0, 'rgba(22, 24, 29, 0.14)');
  degrade.addColorStop(1, 'rgba(22, 24, 29, 0)');

  graphique = new Chart(ctx, {
    type: 'line',
    data: {
      datasets: [
        {
          data: props.points.map((p) => ({ x: p.minute, y: p.score })),
          borderColor: couleur('encre'),
          borderWidth: 2,
          backgroundColor: degrade,
          fill: 'origin',
          pointRadius: 0,
          pointHoverRadius: 4,
          tension: 0.25,
        },
        seuil(props.reglages.seuil_attention, 'attention', 'attention'),
        seuil(props.reglages.seuil_pause, 'pause', 'pause conseillée'),
      ],
    },
    options: {
      maintainAspectRatio: false,
      interaction: { mode: 'nearest', axis: 'x', intersect: false },
      scales: {
        x: {
          type: 'linear',
          grid: { display: false },
          border: { color: couleur('trait') },
          ticks: { stepSize: 30, callback: (v) => duree(v) },
        },
        y: {
          min: 0,
          max: 100,
          grid: { color: couleur('trait') },
          border: { display: false },
          ticks: { stepSize: 25 },
        },
      },
      plugins: {
        tooltip: {
          filter: (item) => item.datasetIndex === 0,
          displayColors: false,
          callbacks: {
            title: (items) => `${duree(items[0].parsed.x)} de conduite`,
            label: (item) => `Score ${item.parsed.y} / 100`,
          },
        },
      },
    },
    plugins: [libelleSeuils],
  });
});

onBeforeUnmount(() => graphique?.destroy());
</script>

<template>
  <div class="zone">
    <canvas ref="canvas" aria-label="Évolution du score de vigilance pendant le trajet" role="img"></canvas>
  </div>
</template>

<style scoped>
.zone {
  position: relative;
  height: 280px;
}
</style>
