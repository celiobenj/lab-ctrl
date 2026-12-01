// ============================================================
// config.js — painel de configuração, validação, KaTeX e calibração
// ============================================================

import { HALF_WIDTH_CM, HALF_HEIGHT_CM } from './plate.js';

export const DEFAULT_CALIB = {
  scale_x:  0.01629879,
  bias_x:  -29.6549685,
  scale_y: -0.01213335,
  bias_y:   23.8240311,
  custom:   false,
};

export const DEFAULTS = {
  estimator: 'kalman',
  kalmanQ:   '0.01, 200.0',
  kalmanR:   '150.0',
  observerL: '0.5, 2.5',
  ctrlK:     '-18.0, -10.0',
  useX1Hat:  true,
  trimX:     0.0,
  trimY:     0.0,
};

export const HELP_CONTENT = {
  mode: {
    title: 'Modo de Controle — Realimentação de Estados',
    html: `
      <p>A planta opera com período de amostragem fixo de <strong>35 ms</strong> como dois sistemas desacoplados de 2ª ordem nos eixos <strong>X</strong> e <strong>Y</strong> em torno da referência central <code>(0, 0)</code>.</p>
      <p>O vetor de estados é composto por posição (<code>x₁</code> em m) e velocidade (<code>x₂</code> em m/s):</p>
      <p><code>u = −(k₁ · x₁_ctrl + k₂ · x̂₂)</code></p>
      <p>O sinal de controle é convertido para graus e saturado em <strong>[−25°, +25°]</strong>.</p>
    `,
  },
  est: {
    title: 'Estimador de Estados — Filtro de Kalman vs. Observador',
    html: `
      <p>Como a tela resistiva mede apenas a <strong>posição</strong> (<code>x₁</code>), o estimador reconstrói a posição filtrada (<code>x̂₁</code>) e a <strong>velocidade estimada</strong> (<code>x̂₂</code>) a cada <code>35 ms</code>:</p>
      <p><strong>Filtro de Kalman:</strong> Calcula o ganho ótimo de Riccati a partir da covariância do processo <code>Q = diag(q₁, q₂)</code> e da variância do ruído do sensor <code>R</code>.</p>
      <p><strong>Observador de Luenberger:</strong> Corrige a predição do modelo usando um vetor de ganhos fixo <code>L = [l₁, l₂]ᵀ</code>.</p>
      <hr>
      <p><strong>Padrão Kalman:</strong> <code>diag(Q) = 0.01, 200.0</code> &nbsp;|&nbsp; <code>R = 150.0</code></p>
      <p><strong>Padrão Observador:</strong> <code>L = 0.5, 2.5</code></p>
    `,
  },
  k: {
    title: 'Ganhos de Realimentação (K) e Seleção x₁ vs. x̂₁',
    html: `
      <p>Informe os dois ganhos separados por vírgula: <code>k₁, k₂</code>.</p>
      <p><strong>k₁ (posição):</strong> Atua como mola virtual restauradora em direção ao centro <code>(0, 0)</code>.</p>
      <p><strong>k₂ (velocidade):</strong> Atua como amortecimento sobre <code>x̂₂</code> para frear a esfera.</p>
      <hr>
      <p><strong>Checkbox x̂₁ vs. x₁:</strong> Permite escolher se o termo proporcional de posição usa a saída estimada (<code>x̂₁</code>) ou diretamente a leitura da tela (<code>x₁</code>).</p>
      <p><strong>Padrão:</strong> <code>−18.0, −10.0</code></p>
    `,
  },
  offset: {
    title: 'Ajuste de Centro',
    html: `
      <p>Os ajustes salvos nesta seção ficam guardados na placa e são carregados automaticamente ao conectar.</p>
      <p><strong>Nivelamento (°):</strong> Ajusta finamente o ângulo neutro dos dois motores (<code>Trim X</code> e <code>Trim Y</code>) para compensar desníveis da bancada. Clique em <strong>Salvar Nivelamento</strong> para guardar a configuração.</p>
      <p><strong>Tela Touch:</strong> Executa a calibração guiada de 5 pontos (Centro + 4 Cantos Extremos) e salva automaticamente ao concluir.</p>
    `,
  },
};

function isStrictFloat(str, min = -Infinity, max = Infinity) {
  const s = String(str ?? '').trim();
  if (!s || s.includes(',')) return false;
  if (!/^-?\d+(\.\d+)?$/.test(s)) return false;
  const n = Number(s);
  return Number.isFinite(n) && n >= min && n <= max;
}

function parseExactVec(str, expectedLen, min = -Infinity, max = Infinity) {
  const s = String(str ?? '').trim();
  if (!s) return null;
  const parts = s.split(',');
  if (parts.length !== expectedLen) return null;
  const out = [];
  for (const p of parts) {
    const t = p.trim();
    if (!t || !/^-?\d+(\.\d+)?$/.test(t)) return null;
    const v = Number(t);
    if (!Number.isFinite(v) || v < min || v > max) return null;
    out.push(v);
  }
  return out;
}

function fmtNum(v) {
  return parseFloat(Number(v).toPrecision(6)).toString();
}

function buildStateFeedbackLatex(kArr, useX1Hat) {
  const negK1  = -kArr[0];
  const negK2  = -kArr[1];
  const posSym = useX1Hat ? '\\hat{x}_1' : 'x_1';
  const prefix = useX1Hat ? 'u = -K\\hat{x} = ' : 'u = ';
  const s1     = `${fmtNum(negK1)}\\,${posSym}`;
  const sign2  = negK2 >= 0 ? '+' : '-';
  const s2     = `${sign2} ${fmtNum(Math.abs(negK2))}\\,\\hat{x}_2`;
  return `${prefix}${s1} ${s2}`;
}

export class ConfigPanel {
  /**
   * @param {object} els
   * @param {object} callbacks { onValidChange, onX1ModeChange, onTrimPreview, onSaveTrim, onCalibChange, onResetCalib }
   */
  constructor(els, callbacks) {
    this._els = els;
    this._cb  = callbacks;

    this._estimator   = DEFAULTS.estimator;
    this._isValid     = false;
    this._calib       = { ...DEFAULT_CALIB };
    this._trimSaved   = false;
    this._trimDirty   = false;
    this._lastAdcX    = null;
    this._lastAdcY    = null;
    this._ballTouched = false;

    this._bind();
  }

  get estimator()   { return this._estimator; }
  get isValid()     { return this._isValid; }
  get useX1Hat()    { return Boolean(this._els.checkUseX1Hat?.checked ?? true); }
  get trimX()       { return parseFloat(this._els.trimX.value) || 0.0; }
  get trimY()       { return parseFloat(this._els.trimY.value) || 0.0; }
  get calib()       { return this._calib; }
  get ballTouched() { return this._ballTouched; }
  get lastAdc()     { return { x: this._lastAdcX, y: this._lastAdcY }; }

  updateLiveAdc(adcX, adcY, touched) {
    this._ballTouched = Boolean(touched);
    if (touched && adcX != null && adcY != null) {
      this._lastAdcX = adcX;
      this._lastAdcY = adcY;
    }
  }

  /** Sincroniza os valores confirmados pela placa (ao conectar, salvar ou restaurar) */
  loadFromDeviceState(data) {
    if (data.ack !== 'calib_saved' && typeof data.trim_x === 'number' && typeof data.trim_y === 'number') {
      this._trimSaved = Boolean(data.trim_saved);
      this._trimDirty = false;
      this.setTrim(data.trim_x, data.trim_y, false);
      this._updateTrimStatusLabel();
    }
    if (data.calib && typeof data.calib === 'object') {
      this.setCalibration({
        scale_x: Number(data.calib.scale_x) || DEFAULT_CALIB.scale_x,
        bias_x:  Number(data.calib.bias_x)  || DEFAULT_CALIB.bias_x,
        scale_y: Number(data.calib.scale_y) || DEFAULT_CALIB.scale_y,
        bias_y:  Number(data.calib.bias_y)  || DEFAULT_CALIB.bias_y,
        custom:  Boolean(data.calib.custom),
      }, false);
    }
  }

  setEstimator(type) {
    this._estimator = (type === 'observer') ? 'observer' : 'kalman';
    const isKalman  = this._estimator === 'kalman';

    this._els.btnEstKalman.classList.toggle('active', isKalman);
    this._els.btnEstObserver.classList.toggle('active', !isKalman);

    this._els.estKalmanGroup.hidden   = !isKalman;
    this._els.estObserverGroup.hidden = isKalman;

    this._validate();
  }

  setCalibTab(tab) {
    const isTrim = (tab !== 'touch');
    this._els.btnCalTabTrim.classList.toggle('active', isTrim);
    this._els.btnCalTabTouch.classList.toggle('active', !isTrim);
    this._els.calTrimGroup.hidden  = !isTrim;
    this._els.calTouchGroup.hidden = isTrim;
  }

  setTrim(tx, ty, isLiveDrag = true) {
    const clampedX = Math.max(-10.0, Math.min(10.0, Number(tx) || 0));
    const clampedY = Math.max(-10.0, Math.min(10.0, Number(ty) || 0));

    this._els.trimX.value          = clampedX.toFixed(1);
    this._els.trimY.value          = clampedY.toFixed(1);
    this._els.trimXVal.textContent = `${clampedX.toFixed(1)}°`;
    this._els.trimYVal.textContent = `${clampedY.toFixed(1)}°`;

    if (isLiveDrag) {
      this._trimDirty = true;
      this._updateTrimStatusLabel();
      if (this._cb.onTrimPreview) {
        this._cb.onTrimPreview(clampedX, clampedY);
      }
    }
  }

  setCalibration(newCalib, notify = true) {
    this._calib = { ...newCalib };
    this._updateCalibStatusLabel();

    if (notify && this._cb.onCalibChange) {
      this._cb.onCalibChange(this._calib);
    }
  }

  /**
   * Calcula a calibração linear usando Centro + 4 Cantos Extremos:
   * pts = { center, topLeft, topRight, bottomRight, bottomLeft }
   */
  applyFivePointCalibration(pts) {
    const avgLeftX   = 0.5 * (pts.topLeft.x + pts.bottomLeft.x);
    const avgRightX  = 0.5 * (pts.topRight.x + pts.bottomRight.x);
    const avgTopY    = 0.5 * (pts.topLeft.y + pts.topRight.y);
    const avgBottomY = 0.5 * (pts.bottomLeft.y + pts.bottomRight.y);

    const dx = avgRightX - avgLeftX;
    const dy = avgTopY - avgBottomY;

    if (Math.abs(dx) < 200 || Math.abs(dy) < 200) {
      alert('Leituras muito próximas entre os cantos. Repita a calibração tocando nos 4 cantos extremos indicados.');
      return false;
    }

    const scaleX = (2 * HALF_WIDTH_CM) / dx;
    const biasX  = -scaleX * pts.center.x;
    const scaleY = (2 * HALF_HEIGHT_CM) / dy;
    const biasY  = -scaleY * pts.center.y;

    this.setCalibration({
      scale_x: scaleX,
      bias_x:  biasX,
      scale_y: scaleY,
      bias_y:  biasY,
      custom:  true,
    }, true);
    return true;
  }

  resetGroup(group) {
    if (group === 'est') {
      this._els.kalmanQ.value   = DEFAULTS.kalmanQ;
      this._els.kalmanR.value   = DEFAULTS.kalmanR;
      this._els.observerL.value = DEFAULTS.observerL;
      this.setEstimator('kalman');
    } else if (group === 'k') {
      this._els.ctrlK.value = DEFAULTS.ctrlK;
      if (this._els.checkUseX1Hat) {
        this._els.checkUseX1Hat.checked = DEFAULTS.useX1Hat;
        if (this._cb.onX1ModeChange) this._cb.onX1ModeChange(this.useX1Hat);
      }
    } else if (group === 'offset') {
      this._trimSaved = false;
      this._trimDirty = false;
      this.setTrim(0.0, 0.0, false);
      this._updateTrimStatusLabel();
      this.setCalibration({ ...DEFAULT_CALIB }, false);
      if (this._cb.onResetCalib) this._cb.onResetCalib();
    }
    this._validate();
  }

  getPayload() {
    if (!this._isValid) return null;

    const kArr = parseExactVec(this._els.ctrlK.value, 2) ?? [-18.0, -10.0];
    const qArr = parseExactVec(this._els.kalmanQ.value, 2, 0) ?? [0.01, 200.0];
    const rVal = parseFloat(this._els.kalmanR.value);
    const lArr = parseExactVec(this._els.observerL.value, 2) ?? [0.5, 2.5];

    return {
      mode:       'state_feedback',
      estimator:  this._estimator,
      use_x1_hat: this.useX1Hat,
      k:          kArr,
      q:          qArr,
      r:          isNaN(rVal) ? 150.0 : rVal,
      l:          lArr,
      trim_x:     this.trimX,
      trim_y:     this.trimY,
    };
  }

  init() {
    this.setEstimator(DEFAULTS.estimator);
    this.setCalibTab('trim');
    this.setTrim(DEFAULTS.trimX, DEFAULTS.trimY, false);
    this._updateTrimStatusLabel();
    this._updateCalibStatusLabel();
    this._validate();
  }

  _updateTrimStatusLabel() {
    const el = this._els.trimStatus;
    if (!el) return;
    if (this._trimDirty) {
      el.textContent = 'Ajuste alterado (clique em Salvar Nivelamento para guardar).';
      el.classList.remove('calib-status-text--saved');
    } else if (this._trimSaved) {
      el.textContent = 'Nivelamento salvo.';
      el.classList.add('calib-status-text--saved');
    } else {
      el.textContent = 'Usando nivelamento padrão.';
      el.classList.remove('calib-status-text--saved');
    }
  }

  _updateCalibStatusLabel() {
    const el = this._els.calibStatus;
    if (!el) return;
    if (this._calib.custom) {
      el.textContent = 'Calibração salva.';
      el.classList.add('calib-status-text--saved');
    } else {
      el.textContent = 'Usando calibração padrão.';
      el.classList.remove('calib-status-text--saved');
    }
  }

  _bind() {
    const {
      btnEstKalman, btnEstObserver,
      btnCalTabTrim, btnCalTabTouch,
      kalmanQ, kalmanR, observerL, ctrlK, checkUseX1Hat,
      trimX, trimY, btnSaveTrim,
    } = this._els;

    btnEstKalman.addEventListener('click',   () => this.setEstimator('kalman'));
    btnEstObserver.addEventListener('click', () => this.setEstimator('observer'));

    btnCalTabTrim?.addEventListener('click',  () => this.setCalibTab('trim'));
    btnCalTabTouch?.addEventListener('click', () => this.setCalibTab('touch'));

    [kalmanQ, kalmanR, observerL, ctrlK].forEach(el => {
      el?.addEventListener('input', () => this._validate());
    });

    checkUseX1Hat?.addEventListener('change', () => {
      this._validate();
      if (this._cb.onX1ModeChange) {
        this._cb.onX1ModeChange(this.useX1Hat);
      }
    });

    const onTrimSlider = () => {
      const tx = parseFloat(trimX.value) || 0;
      const ty = parseFloat(trimY.value) || 0;
      this.setTrim(tx, ty, true);
    };

    trimX?.addEventListener('input', onTrimSlider);
    trimY?.addEventListener('input', onTrimSlider);

    btnSaveTrim?.addEventListener('click', () => {
      if (this._cb.onSaveTrim) {
        this._cb.onSaveTrim(this.trimX, this.trimY);
      }
    });
  }

  _validate() {
    const kArr     = parseExactVec(this._els.ctrlK.value, 2);
    const isKValid = kArr !== null;
    this._setErr(this._els.ctrlK, !isKValid);

    let isEstValid = false;
    if (this._estimator === 'kalman') {
      const qArr     = parseExactVec(this._els.kalmanQ.value, 2, 0, Infinity);
      const isQValid = qArr !== null;
      const isRValid = isStrictFloat(this._els.kalmanR.value, 1e-6, Infinity);
      this._setErr(this._els.kalmanQ, !isQValid);
      this._setErr(this._els.kalmanR, !isRValid);
      this._setErr(this._els.observerL, false);
      isEstValid = isQValid && isRValid;
    } else {
      const lArr     = parseExactVec(this._els.observerL.value, 2);
      const isLValid = lArr !== null;
      this._setErr(this._els.observerL, !isLValid);
      this._setErr(this._els.kalmanQ, false);
      this._setErr(this._els.kalmanR, false);
      isEstValid = isLValid;
    }

    this._isValid = isKValid && isEstValid;
    this._renderKatex(kArr);
    if (this._cb.onValidChange) this._cb.onValidChange(this._isValid);
  }

  _setErr(el, isErr) {
    el?.classList.toggle('is-invalid', isErr);
  }

  _renderKatex(kArr) {
    const container = this._els.katexDisplay;
    if (!container) return;
    if (!kArr) {
      container.innerHTML = '<span class="katex-placeholder">Informe 2 ganhos: k₁, k₂</span>';
      return;
    }
    const latex = buildStateFeedbackLatex(kArr, this.useX1Hat);
    if (window.katex) {
      try {
        window.katex.render(latex, container, { displayMode: true, throwOnError: false });
        return;
      } catch (_) {}
    }
    container.textContent = latex;
  }
}
