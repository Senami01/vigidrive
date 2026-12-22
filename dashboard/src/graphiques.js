import { Chart, Filler, LinearScale, LineController, LineElement, PointElement, Tooltip } from 'chart.js';

Chart.register(Filler, LinearScale, LineController, LineElement, PointElement, Tooltip);

// Lit une variable définie dans style.css
export function css(nom) {
  return getComputedStyle(document.documentElement).getPropertyValue(`--${nom}`).trim();
}

export function stylesCommuns() {
  Chart.defaults.font.family = css('police');
  Chart.defaults.font.size = 12;
  Chart.defaults.color = css('discret');
}

export function transparent(hex, opacite) {
  const n = parseInt(hex.slice(1), 16);
  return `rgba(${(n >> 16) & 255}, ${(n >> 8) & 255}, ${n & 255}, ${opacite})`;
}

// Bandes de couleur derrière la courbe : Vigilant / Attention / Pause conseillée
export const zonesVigilance = {
  id: 'zonesVigilance',
  beforeDatasetsDraw(chart, _args, options) {
    const { ctx, chartArea, scales } = chart;
    const bandes = [
      { de: options.seuilAttention, a: 100, couleur: css('vigilant'), nom: 'Vigilant' },
      { de: options.seuilPause, a: options.seuilAttention, couleur: css('attention'), nom: 'Attention' },
      { de: 0, a: options.seuilPause, couleur: css('pause'), nom: 'Pause conseillée' },
    ];

    ctx.save();
    for (const bande of bandes) {
      const haut = scales.y.getPixelForValue(bande.a);
      const bas = scales.y.getPixelForValue(bande.de);
      ctx.fillStyle = transparent(bande.couleur, 0.06);
      ctx.fillRect(chartArea.left, haut, chartArea.width, bas - haut);

      // Libellé à gauche : le trajet commence toujours à 100, la zone y est libre
      ctx.fillStyle = transparent(bande.couleur, 0.95);
      ctx.font = `700 11px ${css('police')}`;
      ctx.textAlign = 'left';
      ctx.fillText(bande.nom.toUpperCase(), chartArea.left + 12, bas - 10);
    }
    ctx.restore();
  },
};

// Trait vertical à chaque pause prise
export const reperesPauses = {
  id: 'reperesPauses',
  afterDatasetsDraw(chart, _args, options) {
    const { ctx, chartArea, scales } = chart;
    ctx.save();
    for (const minute of options.minutes ?? []) {
      const x = scales.x.getPixelForValue(minute);
      ctx.strokeStyle = css('encre');
      ctx.globalAlpha = 0.55;
      ctx.setLineDash([4, 4]);
      ctx.beginPath();
      ctx.moveTo(x, chartArea.top);
      ctx.lineTo(x, chartArea.bottom);
      ctx.stroke();

      ctx.globalAlpha = 1;
      ctx.setLineDash([]);
      ctx.fillStyle = css('encre');
      ctx.font = `700 11px ${css('police')}`;
      ctx.textAlign = 'left';
      ctx.fillText('PAUSE 15 MIN', x + 6, chartArea.top + 14);
    }
    ctx.restore();
  },
};

export { Chart };
