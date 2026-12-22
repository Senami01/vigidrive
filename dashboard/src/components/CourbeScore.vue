<script setup>
import { onBeforeUnmount, onMounted, ref } from 'vue';
import { Chart, css, reperesPauses, stylesCommuns, transparent, zonesVigilance } from '../graphiques.js';
import { duree } from '../format.js';

const props = defineProps({
  points: { type: Array, required: true },
  pauses: { type: Array, default: () => [] },
  reglages: { type: Object, required: true },
});

const canvas = ref(null);
let graphique;

onMounted(() => {
  stylesCommuns();
  const ctx = canvas.value.getContext('2d');

  const degrade = ctx.createLinearGradient(0, 0, 0, 320);
  degrade.addColorStop(0, transparent(css('accent'), 0.18));
  degrade.addColorStop(1, transparent(css('accent'), 0));

  graphique = new Chart(ctx, {
    type: 'line',
    data: {
      datasets: [
        {
          data: props.points.map((p) => ({ x: p.minute, y: p.score })),
          borderColor: css('accent'),
          borderWidth: 2.5,
          backgroundColor: degrade,
          fill: 'origin',
          pointRadius: 0,
          pointHoverRadius: 5,
          pointHoverBackgroundColor: css('accent'),
          tension: 0.3,
        },
      ],
    },
    options: {
      maintainAspectRatio: false,
      interaction: { mode: 'nearest', axis: 'x', intersect: false },
      layout: { padding: { top: 4 } },
      scales: {
        x: {
          type: 'linear',
          min: 0,
          max: props.points.at(-1)?.minute ?? 0,
          grid: { display: false },
          border: { color: css('trait') },
          ticks: { stepSize: 30, callback: (v) => duree(v) },
          title: { display: true, text: 'Temps de conduite', color: css('discret'), font: { weight: 600 } },
        },
        y: {
          min: 0,
          max: 100,
          grid: { color: css('trait') },
          border: { display: false },
          ticks: { stepSize: 20 },
          title: { display: true, text: 'Score', color: css('discret'), font: { weight: 600 } },
        },
      },
      plugins: {
        zonesVigilance: { seuilAttention: props.reglages.seuil_attention, seuilPause: props.reglages.seuil_pause },
        reperesPauses: { minutes: props.pauses },
        tooltip: {
          backgroundColor: '#0f172a',
          titleColor: '#ffffff',
          bodyColor: '#e2e8f0',
          padding: 10,
          displayColors: false,
          callbacks: {
            title: (items) => `Après ${duree(items[0].parsed.x)} de conduite`,
            label: (item) => `Score : ${item.parsed.y} / 100`,
          },
        },
      },
    },
    plugins: [zonesVigilance, reperesPauses],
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
  height: 320px;
}
</style>
