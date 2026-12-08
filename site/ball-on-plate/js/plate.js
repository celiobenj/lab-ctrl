// ============================================================
// plate.js — Visualizador em Tempo Real de Posição 2D (cm)
// ============================================================

const MAX_TRAIL_POINTS = 70;
export const HALF_WIDTH_CM  = 15.75; // +-15.8 cm
export const HALF_HEIGHT_CM = 12.00; // +-12.0 cm

export class PlateVisualizer {
  /**
   * @param {HTMLCanvasElement} canvas
   * @param {HTMLElement}       coordsLabel
   */
  constructor(canvas, coordsLabel) {
    this._canvas      = canvas;
    this._ctx         = canvas.getContext('2d');
    this._coordsLabel = coordsLabel;

    this._xCm       = 0.0;
    this._yCm       = 0.0;
    this._hasBall   = false;
    this._showTrail = true;
    /** @type {Array<{x: number, y: number}>} */
    this._trail     = [];

    this._resizeObserver = new ResizeObserver(() => this._syncCanvasSize());
    if (this._canvas.parentElement) {
      this._resizeObserver.observe(this._canvas.parentElement);
    }
    this._syncCanvasSize();
  }

  setShowTrail(show) {
    this._showTrail = Boolean(show);
    this.render();
  }

  clearTrail() {
    this._trail = [];
    this.render();
  }

  setBallAbsent() {
    if (!this._hasBall && this._coordsLabel?.textContent === 'Mesa livre') return;
    this._hasBall = false;
    if (this._coordsLabel) {
      this._coordsLabel.textContent = 'Mesa livre';
    }
    this.render();
  }

  reset() {
    this._trail   = [];
    this._xCm     = 0.0;
    this._yCm     = 0.0;
    this._hasBall = false;
    if (this._coordsLabel) {
      this._coordsLabel.textContent = 'Mesa livre';
    }
    this.render();
  }

  updatePosition(xCm, yCm) {
    const x = Math.max(-HALF_WIDTH_CM, Math.min(HALF_WIDTH_CM, Number(xCm) || 0));
    const y = Math.max(-HALF_HEIGHT_CM, Math.min(HALF_HEIGHT_CM, Number(yCm) || 0));

    this._xCm     = x;
    this._yCm     = y;
    this._hasBall = true;

    this._trail.push({ x, y });
    if (this._trail.length > MAX_TRAIL_POINTS) {
      this._trail.shift();
    }

    if (this._coordsLabel) {
      this._coordsLabel.textContent = `X: ${x.toFixed(1)} cm | Y: ${y.toFixed(1)} cm`;
    }

    this.render();
  }

  _syncCanvasSize() {
    const rect = this._canvas.getBoundingClientRect();
    const dpr  = window.devicePixelRatio || 1;
    const w    = Math.max(120, Math.floor(rect.width * dpr));
    const h    = Math.max(90, Math.floor(rect.height * dpr));

    if (this._canvas.width !== w || this._canvas.height !== h) {
      this._canvas.width  = w;
      this._canvas.height = h;
    }
    this.render();
  }

  _cmToPx(xCm, yCm, padLeft, padRight, padTop, padBottom, W, H) {
    const plotW = W - padLeft - padRight;
    const plotH = H - padTop - padBottom;
    const nx    = (xCm + HALF_WIDTH_CM) / (2 * HALF_WIDTH_CM);
    const ny    = (HALF_HEIGHT_CM - yCm) / (2 * HALF_HEIGHT_CM);
    return {
      px: padLeft + nx * plotW,
      py: padTop + ny * plotH,
    };
  }

  render() {
    const ctx = this._ctx;
    if (!ctx) return;

    const dpr       = window.devicePixelRatio || 1;
    const W         = this._canvas.width;
    const H         = this._canvas.height;
    const padLeft   = 34 * dpr;
    const padRight  = 14 * dpr;
    const padTop    = 12 * dpr;
    const padBottom = 18 * dpr;
    const plotW     = W - padLeft - padRight;
    const plotH     = H - padTop - padBottom;

    ctx.clearRect(0, 0, W, H);

    ctx.fillStyle = '#F8FAFC';
    ctx.fillRect(0, 0, W, H);

    ctx.fillStyle = '#FFFFFF';
    ctx.fillRect(padLeft, padTop, plotW, plotH);

    // Linhas de grade internas a cada 5 cm (-10, -5, 0, +5, +10)
    ctx.lineWidth = 1 * dpr;
    for (const xTick of [-10, -5, 0, 5, 10]) {
      const { px } = this._cmToPx(xTick, 0, padLeft, padRight, padTop, padBottom, W, H);
      ctx.strokeStyle = xTick === 0 ? '#CBD5E1' : '#EDF2F7';
      ctx.beginPath();
      ctx.moveTo(px, padTop);
      ctx.lineTo(px, padTop + plotH);
      ctx.stroke();
    }

    for (const yTick of [-10, -5, 0, 5, 10]) {
      const { py } = this._cmToPx(0, yTick, padLeft, padRight, padTop, padBottom, W, H);
      ctx.strokeStyle = yTick === 0 ? '#CBD5E1' : '#EDF2F7';
      ctx.beginPath();
      ctx.moveTo(padLeft, py);
      ctx.lineTo(padLeft + plotW, py);
      ctx.stroke();
    }

    // Borda da mesa
    ctx.strokeStyle = '#94A3B8';
    ctx.lineWidth   = 1.5 * dpr;
    ctx.strokeRect(padLeft, padTop, plotW, plotH);

    // Rótulos de limites em cm (Horizontal: -15.8, 0, +15.8 | Vertical: +12, 0, -12)
    ctx.fillStyle = '#64748B';
    ctx.font      = `${9.5 * dpr}px 'Roboto Mono', monospace`;

    ctx.textAlign    = 'center';
    ctx.textBaseline = 'alphabetic';
    ctx.fillText('-15.8', padLeft + 8 * dpr, H - 4 * dpr);
    ctx.fillText('0', padLeft + plotW * 0.5, H - 4 * dpr);
    ctx.fillText('+15.8', padLeft + plotW - 8 * dpr, H - 4 * dpr);

    ctx.textAlign    = 'right';
    ctx.textBaseline = 'middle';
    ctx.fillText('+12', padLeft - 5 * dpr, padTop + 5 * dpr);
    ctx.fillText('0', padLeft - 5 * dpr, padTop + plotH * 0.5);
    ctx.fillText('-12', padLeft - 5 * dpr, padTop + plotH - 5 * dpr);

    // Alvo de Referência fixo em (0, 0)
    const refPt = this._cmToPx(0, 0, padLeft, padRight, padTop, padBottom, W, H);
    const refR  = 5.5 * dpr;
    ctx.strokeStyle = '#2E7D32';
    ctx.lineWidth   = 1.8 * dpr;
    ctx.beginPath();
    ctx.arc(refPt.px, refPt.py, refR, 0, Math.PI * 2);
    ctx.stroke();

    ctx.beginPath();
    ctx.moveTo(refPt.px - refR - 3.5 * dpr, refPt.py);
    ctx.lineTo(refPt.px + refR + 3.5 * dpr, refPt.py);
    ctx.moveTo(refPt.px, refPt.py - refR - 3.5 * dpr);
    ctx.lineTo(refPt.px, refPt.py + refR + 3.5 * dpr);
    ctx.stroke();

    // Trajetória (rastro da bola)
    if (this._showTrail && this._trail.length > 1) {
      for (let i = 1; i < this._trail.length; i++) {
        const p0 = this._cmToPx(this._trail[i - 1].x, this._trail[i - 1].y, padLeft, padRight, padTop, padBottom, W, H);
        const p1 = this._cmToPx(this._trail[i].x, this._trail[i].y, padLeft, padRight, padTop, padBottom, W, H);
        const alpha = 0.15 + 0.7 * (i / this._trail.length);
        ctx.strokeStyle = `rgba(21, 101, 192, ${alpha.toFixed(2)})`;
        ctx.lineWidth   = 2 * dpr;
        ctx.beginPath();
        ctx.moveTo(p0.px, p0.py);
        ctx.lineTo(p1.px, p1.py);
        ctx.stroke();
      }
    }

    // Esfera na posição instantânea
    if (this._hasBall) {
      const ballPt = this._cmToPx(this._xCm, this._yCm, padLeft, padRight, padTop, padBottom, W, H);
      const ballR  = 7 * dpr;

      ctx.fillStyle = 'rgba(0, 0, 0, 0.14)';
      ctx.beginPath();
      ctx.arc(ballPt.px + 1.5 * dpr, ballPt.py + 2 * dpr, ballR, 0, Math.PI * 2);
      ctx.fill();

      ctx.fillStyle   = '#EA580C';
      ctx.strokeStyle = '#9A3412';
      ctx.lineWidth   = 1.5 * dpr;
      ctx.beginPath();
      ctx.arc(ballPt.px, ballPt.py, ballR, 0, Math.PI * 2);
      ctx.fill();
      ctx.stroke();

      ctx.fillStyle = '#FFEDD5';
      ctx.beginPath();
      ctx.arc(ballPt.px - 2 * dpr, ballPt.py - 2 * dpr, 2 * dpr, 0, Math.PI * 2);
      ctx.fill();
    }
  }
}
