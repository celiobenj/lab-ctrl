// ============================================================
// charts.js — três gráficos Chart.js sincronizados (até 2 visíveis)
// ============================================================

function formatSampleValue(val, decimals = 2) {
  if (val == null) return '—';
  const num = Number(val);
  if (isNaN(num)) return '—';
  return num.toFixed(decimals);
}

const syncCrosshairPlugin = {
  id: 'syncCrosshair',
  afterDatasetsDraw: (chart) => {
    const manager = chart._manager;
    if (!manager || !manager._cursorVisible || manager._hoveredTime == null) return;
    const xScale = chart.scales?.x;
    if (!xScale || !chart.chartArea) return;

    const xPixel = xScale.getPixelForValue(manager._hoveredTime);
    const { top, bottom, left, right } = chart.chartArea;
    if (xPixel < left || xPixel > right) return;

    const ctx = chart.ctx;
    ctx.save();
    ctx.beginPath();
    ctx.setLineDash([4, 3]);
    ctx.lineWidth = 1;
    ctx.strokeStyle = 'rgba(74, 85, 104, 0.75)';
    ctx.moveTo(xPixel, top);
    ctx.lineTo(xPixel, bottom);
    ctx.stroke();
    ctx.restore();
  },
};

function baseChartOptions(yLabel, yBounds, decimals = 2, unitSuffix = '') {
  return {
    responsive:          true,
    maintainAspectRatio: false,
    animation:           false,
    parsing:             false,
    normalized:          true,
    interaction: { mode: 'index', intersect: false },
    plugins: {
      legend: {
        display:  true,
        position: 'top',
        align:    'end',
        labels: {
          font: { family: "'Roboto', Arial, sans-serif", size: 11.5 },
          color: '#555555',
          boxWidth: 12,
          boxHeight: 8,
          padding: 9,
          usePointStyle: true,
        },
      },
      tooltip: {
        enabled: true,
        backgroundColor: 'rgba(26, 32, 44, 0.88)',
        borderColor:     'rgba(255, 255, 255, 0.18)',
        borderWidth:     1,
        cornerRadius:    6,
        boxPadding:      4,
        padding:         9,
        titleFont: { size: 12, family: "'Roboto', Arial, sans-serif" },
        bodyFont:  { size: 12, family: "'Roboto Mono', monospace" },
        callbacks: {
          title: items => `t = ${Number(items[0].parsed.x).toFixed(3)} s`,
          label: item  => ` ${item.dataset.label}: ${formatSampleValue(item.parsed.y, decimals)}${unitSuffix}`,
        },
      },
    },
    scales: {
      x: {
        type:   'linear',
        grid:   { color: '#E4E6EB' },
        border: { color: '#CCCCCC' },
        ticks: {
          font: { size: 12, family: "'Roboto', Arial, sans-serif" },
          color: '#777777',
          maxTicksLimit: 16,
          callback: v => `${Number(v).toFixed(0)}s`,
        },
      },
      y: {
        ...yBounds,
        grid:   { color: '#E4E6EB' },
        border: { color: '#CCCCCC' },
        title: {
          display: yLabel !== '',
          text:    yLabel,
          font:    { size: 12 },
          color:   '#777777',
        },
        ticks: {
          font:  { size: 12, family: "'Roboto', Arial, sans-serif" },
          color: '#777777',
          maxTicksLimit: 9,
        },
      },
    },
  };
}

function discreteDataset(label, color, radius = 1.6, hidden = false) {
  return {
    label,
    data:             [],
    hidden,
    borderColor:      color,
    backgroundColor:  color,
    borderWidth:      0,
    pointRadius:      radius,
    pointHoverRadius: 4.5,
    pointHitRadius:   10,
    showLine:         false,
    tension:          0,
  };
}

function refLineDataset(label = 'Referência') {
  return {
    label,
    data:             [],
    borderColor:      '#2E7D32',
    backgroundColor:  'transparent',
    borderWidth:      1.8,
    pointRadius:      0,
    pointHoverRadius: 0,
    showLine:         true,
    tension:          0,
  };
}

export class ChartManager {
  constructor() {
    this._all           = [];
    this._isPaused      = false;
    this._windowSec     = 15;
    this._rafPending    = false;
    this._cursorVisible = true;
    this._hoveredTime   = null;
    this._mouseState    = null;
    this._pauseSnapshot = null;

    this._charts      = { pos: null, vel: null, ang: null };
    this._visibleKeys = new Set(['pos', 'ang']);
  }

  init(canvasPos, canvasVel, canvasAng) {
    // 1. Gráfico de POSIÇÃO: compara leitura bruta x1 com estimativa x1_hat em cm
    this._charts.pos = new Chart(canvasPos, {
      type: 'line',
      data: {
        datasets: [
          refLineDataset('Referência'),
          discreteDataset('x₁_X (bruta)', '#42A5F5', 1.6, true),
          discreteDataset('x̂₁_X (est.)',  '#1565C0', 1.8, false),
          discreteDataset('x₁_Y (bruta)', '#FF9800', 1.6, true),
          discreteDataset('x̂₁_Y (est.)',  '#E65100', 1.8, false),
        ],
      },
      options: baseChartOptions('[-15.8 a +15.8 cm]', { min: -16.0, max: 16.0 }, 2, ' cm'),
      plugins: [syncCrosshairPlugin],
    });

    // 2. Gráfico de VELOCIDADE ESTIMADA: x2_hat em cm/s [-25 a +25 cm/s]
    this._charts.vel = new Chart(canvasVel, {
      type: 'line',
      data: {
        datasets: [
          refLineDataset('Referência'),
          discreteDataset('x̂₂_X', '#1565C0', 1.7),
          discreteDataset('x̂₂_Y', '#E65100', 1.7),
        ],
      },
      options: baseChartOptions('[-25 a +25 cm/s]', { min: -25.0, max: 25.0 }, 2, ' cm/s'),
      plugins: [syncCrosshairPlugin],
    });

    // 3. Gráfico de ÂNGULOS: u_X e u_Y em graus [-25° a +25°]
    this._charts.ang = new Chart(canvasAng, {
      type: 'line',
      data: {
        datasets: [
          refLineDataset('Referência'),
          discreteDataset('u_X', '#1565C0', 1.6),
          discreteDataset('u_Y', '#E65100', 1.6),
        ],
      },
      options: baseChartOptions('[-25° a +25°]', { min: -25.0, max: 25.0 }, 2, '°'),
      plugins: [syncCrosshairPlugin],
    });

    for (const key of ['pos', 'vel', 'ang']) {
      this._charts[key]._manager = this;
      this._charts[key]._key     = key;
    }

    this._setupSync([canvasPos, canvasVel, canvasAng]);
  }

  /**
   * Atualiza quais gráficos estão visíveis na tela (todos continuam coletando no buffer e CSV).
   * @param {string[]} keys Ex: ['pos', 'ang']
   */
  setVisibleCharts(keys) {
    this._visibleKeys = new Set(keys);
    this._clearSync();
    this._render();
    this.resize();
  }

  /**
   * Alterna automaticamente as curvas visíveis no gráfico de Posição conforme o modo do controlador:
   * - useX1Hat = true  -> mostra x̂₁ (estimada) e oculta x₁ (bruta)
   * - useX1Hat = false -> mostra x₁ (bruta) e oculta x̂₁ (estimada)
   * (O usuário continua podendo clicar na legenda para sobrepor ambas quando quiser.)
   */
  setPositionMode(useX1Hat) {
    const c = this._charts.pos;
    if (!c) return;
    const showEst = Boolean(useX1Hat);
    c.setDatasetVisibility(1, !showEst);
    c.setDatasetVisibility(2, showEst);
    c.setDatasetVisibility(3, !showEst);
    c.setDatasetVisibility(4, showEst);
    if (this._visibleKeys.has('pos')) {
      c.update('none');
    }
  }

  /**
   * Armazena amostra completa (mesmo para gráficos ocultos na tela).
   */
  pushSample(sample) {
    const {
      t_ms,
      x, y,
      xh, yh,
      vx, vy,
      ux, uy,
      ballPresent = true,
    } = sample;

    this._all.push({
      t_ms,
      t_s: t_ms / 1000,
      x:   ballPresent ? x  : null,
      y:   ballPresent ? y  : null,
      xh:  ballPresent ? xh : null,
      yh:  ballPresent ? yh : null,
      vx:  ballPresent ? vx : null,
      vy:  ballPresent ? vy : null,
      ux,
      uy,
      ballPresent,
    });

    if (!this._isPaused) this._scheduleRender();
  }

  setWindow(seconds) {
    this._windowSec = seconds;
    if (!this._isPaused) this._scheduleRender();
  }

  setCursorVisible(visible) {
    this._cursorVisible = visible;
    for (const chart of Object.values(this._charts)) {
      if (!chart) continue;
      chart.options.plugins.tooltip.enabled = visible;
      if (this._visibleKeys.has(chart._key)) chart.update('none');
    }
    if (!visible) this._clearSync();
  }

  pause() {
    this._isPaused = true;
    const { slice } = this._computeSlice();
    this._pauseSnapshot = {
      all:     [...this._all],
      visible: [...slice],
    };
  }

  resume() {
    this._isPaused      = false;
    this._pauseSnapshot = null;
    this._scheduleRender();
  }

  get isPaused() { return this._isPaused; }

  clear() {
    this._all           = [];
    this._pauseSnapshot = null;
    this._clearSync();
    this._renderEmpty();
  }

  getAllSamples() {
    return this._pauseSnapshot?.all ?? this._all;
  }

  getVisibleSamples() {
    return this._pauseSnapshot?.visible ?? this._computeSlice().slice;
  }

  resize() {
    for (const key of this._visibleKeys) {
      this._charts[key]?.resize();
    }
  }

  _scheduleRender() {
    if (this._rafPending) return;
    this._rafPending = true;
    requestAnimationFrame(() => {
      this._rafPending = false;
      this._render();
    });
  }

  _computeSlice() {
    if (this._all.length === 0) {
      return { slice: [], minT: 0, maxT: this._windowSec || 1 };
    }

    const maxT = this._all[this._all.length - 1].t_s;

    if (this._windowSec === 0) {
      return { slice: this._all, minT: 0, maxT };
    }

    if (maxT < this._windowSec) {
      return { slice: this._all, minT: 0, maxT: this._windowSec };
    }

    const minT = maxT - this._windowSec;
    let lo = 0, hi = this._all.length - 1;
    while (lo <= hi) {
      const mid = (lo + hi) >> 1;
      if (this._all[mid].t_s < minT) lo = mid + 1; else hi = mid - 1;
    }

    return { slice: this._all.slice(lo), minT, maxT };
  }

  _renderEmpty() {
    const maxT = this._windowSec || 1;
    for (const chart of Object.values(this._charts)) {
      if (!chart) continue;
      for (const ds of chart.data.datasets) ds.data = [];
      this._setXRange(chart, 0, maxT);
      chart.update('none');
    }
  }

  _render() {
    const { slice, minT, maxT } = this._computeSlice();
    const refZero = slice.map(s => ({ x: s.t_s, y: 0.0 }));

    if (this._visibleKeys.has('pos') && this._charts.pos) {
      const c = this._charts.pos;
      c.data.datasets[0].data = refZero;
      c.data.datasets[1].data = slice.filter(s => s.x  !== null).map(s => ({ x: s.t_s, y: s.x  }));
      c.data.datasets[2].data = slice.filter(s => s.xh !== null).map(s => ({ x: s.t_s, y: s.xh }));
      c.data.datasets[3].data = slice.filter(s => s.y  !== null).map(s => ({ x: s.t_s, y: s.y  }));
      c.data.datasets[4].data = slice.filter(s => s.yh !== null).map(s => ({ x: s.t_s, y: s.yh }));
      this._setXRange(c, minT, maxT);
      c.update('none');
    }

    if (this._visibleKeys.has('vel') && this._charts.vel) {
      const c = this._charts.vel;
      c.data.datasets[0].data = refZero;
      c.data.datasets[1].data = slice.filter(s => s.vx !== null).map(s => ({ x: s.t_s, y: s.vx }));
      c.data.datasets[2].data = slice.filter(s => s.vy !== null).map(s => ({ x: s.t_s, y: s.vy }));
      this._setXRange(c, minT, maxT);
      c.update('none');
    }

    if (this._visibleKeys.has('ang') && this._charts.ang) {
      const c = this._charts.ang;
      c.data.datasets[0].data = refZero;
      c.data.datasets[1].data = slice.map(s => ({ x: s.t_s, y: s.ux }));
      c.data.datasets[2].data = slice.map(s => ({ x: s.t_s, y: s.uy }));
      this._setXRange(c, minT, maxT);
      c.update('none');
    }

    if (this._mouseState) {
      this._syncFromMouse();
    }
  }

  _setXRange(chart, minT, maxT) {
    chart.options.scales.x.min = minT ?? undefined;
    chart.options.scales.x.max = (maxT != null && maxT > (minT ?? 0)) ? maxT : (minT ?? 0) + 1;
  }

  _setupSync(canvases) {
    for (const canvas of canvases) {
      canvas.addEventListener('mousemove', e => {
        this._mouseState = { canvas, clientX: e.clientX, clientY: e.clientY };
        this._syncFromMouse();
      });
      canvas.addEventListener('mouseleave', () => this._clearSync());
    }
  }

  _findNearestIndex(data, tVal) {
    if (!data || data.length === 0) return -1;
    let lo = 0, hi = data.length - 1;
    while (lo <= hi) {
      const mid = (lo + hi) >> 1;
      if (data[mid].x < tVal) lo = mid + 1;
      else hi = mid - 1;
    }
    if (lo >= data.length) return data.length - 1;
    if (lo <= 0) return 0;
    const diffPrev = Math.abs(data[lo - 1].x - tVal);
    const diffCurr = Math.abs(data[lo].x - tVal);
    return diffPrev <= diffCurr ? lo - 1 : lo;
  }

  _syncFromMouse() {
    if (!this._cursorVisible || !this._mouseState) return;

    const { canvas, clientX, clientY } = this._mouseState;
    const visibleCharts = Array.from(this._visibleKeys)
      .map(k => this._charts[k])
      .filter(Boolean);

    const sourceChart = visibleCharts.find(c => c.canvas === canvas);
    if (!sourceChart || !sourceChart.chartArea) return;

    const rect = canvas.getBoundingClientRect();
    const x    = clientX - rect.left;
    const y    = clientY - rect.top;
    const { chartArea } = sourceChart;

    if (x < chartArea.left || x > chartArea.right || y < chartArea.top || y > chartArea.bottom) {
      this._clearSync();
      return;
    }

    const xScale     = sourceChart.scales?.x;
    const sourceData = sourceChart.data.datasets[0]?.data;
    if (!xScale || !sourceData || sourceData.length === 0) {
      this._clearSync();
      return;
    }

    const tVal   = xScale.getValueForPixel(x);
    const refIdx = this._findNearestIndex(sourceData, tVal);
    if (refIdx < 0 || refIdx >= sourceData.length) {
      this._clearSync();
      return;
    }

    const hoveredT    = sourceData[refIdx].x;
    this._hoveredTime = hoveredT;

    for (const chart of visibleCharts) {
      const active = [];
      let anchor   = null;
      for (let d = 0; d < chart.data.datasets.length; d++) {
        if (!chart.isDatasetVisible(d)) continue;
        const dsData = chart.data.datasets[d].data;
        const idx    = this._findNearestIndex(dsData, hoveredT);
        if (idx >= 0 && Math.abs(dsData[idx].x - hoveredT) < 0.03) {
          const meta = chart.getDatasetMeta(d);
          if (meta?.data?.[idx]) {
            active.push({ datasetIndex: d, index: idx });
            if (!anchor || d >= 1) anchor = meta.data[idx];
          }
        }
      }
      chart.setActiveElements(active);
      if (anchor) {
        chart.tooltip.setActiveElements(active, { x: anchor.x, y: anchor.y });
      }
      chart.update('none');
    }
  }

  _clearSync() {
    this._mouseState = null;
    if (this._hoveredTime == null) return;
    this._hoveredTime = null;
    for (const key of this._visibleKeys) {
      const chart = this._charts[key];
      if (!chart) continue;
      chart.setActiveElements([]);
      chart.tooltip.setActiveElements([], {});
      chart.update('none');
    }
  }
}
