import {
  BarController,
  BarElement,
  CategoryScale,
  Chart,
  Filler,
  LinearScale,
  LineController,
  LineElement,
  PointElement,
  Tooltip,
} from 'chart.js';

Chart.register(BarController, BarElement, CategoryScale, Filler, LinearScale, LineController, LineElement, PointElement, Tooltip);

// Lit une couleur définie dans style.css
export function couleur(nom) {
  return getComputedStyle(document.documentElement).getPropertyValue(`--${nom}`).trim();
}

export function stylesCommuns() {
  Chart.defaults.font.family = couleur('police');
  Chart.defaults.font.size = 12;
  Chart.defaults.color = couleur('discret');
}

// Écrit un libellé au bout d'une ligne de seuil
export const libelleSeuils = {
  id: 'libelleSeuils',
  afterDatasetsDraw(chart) {
    const { ctx, chartArea } = chart;
    chart.data.datasets.forEach((dataset, i) => {
      if (!dataset.libelle || !chart.isDatasetVisible(i)) return;
      const y = chart.scales.y.getPixelForValue(dataset.data[0]?.y ?? dataset.data[0]);
      ctx.save();
      ctx.font = `600 11px ${couleur('police')}`;
      ctx.fillStyle = dataset.borderColor;
      ctx.textAlign = 'right';
      ctx.fillText(dataset.libelle, chartArea.right - 4, y - 6);
      ctx.restore();
    });
  },
};

export { Chart };
