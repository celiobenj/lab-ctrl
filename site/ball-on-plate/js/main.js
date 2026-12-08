// ============================================================
// main.js — orquestração geral do módulo Ball on Plate
// ============================================================

import { SerialManager }             from './serial.js';
import { ConfigPanel, HELP_CONTENT } from './config.js';
import { ChartManager }              from './charts.js';
import { PlateVisualizer }           from './plate.js';
import { exportCsv }                 from './export.js';
import { initVersionFooter }         from './version.js';

// Calibração de 5 Pontos: Centro + 4 Cantos Extremos no diagrama SVG (220x164)
const CALIB_STEPS = [
  {
    key:   'center',
    cx:    110,
    cy:    82,
    title: 'Passo 1 de 5 — CENTRO (0.0, 0.0 cm)',
    desc:  'Apoie a esfera exatamente no centro da mesa.',
  },
  {
    key:   'topLeft',
    cx:    35,
    cy:    29,
    title: 'Passo 2 de 5 — CANTO SUPERIOR ESQUERDO (−15.8, +12.0 cm)',
    desc:  'Encoste a esfera no canto extremo do FUNDO ESQUERDO.',
  },
  {
    key:   'topRight',
    cx:    185,
    cy:    29,
    title: 'Passo 3 de 5 — CANTO SUPERIOR DIREITO (+15.8, +12.0 cm)',
    desc:  'Encoste a esfera no canto extremo do FUNDO DIREITO.',
  },
  {
    key:   'bottomRight',
    cx:    185,
    cy:    135,
    title: 'Passo 4 de 5 — CANTO INFERIOR DIREITO (+15.8, −12.0 cm)',
    desc:  'Encoste a esfera no canto extremo da FRENTE DIREITA.',
  },
  {
    key:   'bottomLeft',
    cx:    35,
    cy:    135,
    title: 'Passo 5 de 5 — CANTO INFERIOR ESQUERDO (−15.8, −12.0 cm)',
    desc:  'Encoste a esfera no canto extremo da FRENTE ESQUERDA.',
  },
];

const CHART_ORDER = ['pos', 'vel', 'ang'];

const els = {
  // Header
  badge:         document.getElementById('serial-badge'),
  portName:      document.getElementById('serial-port-name'),
  btnConnect:    document.getElementById('btn-connect'),
  btnDisconnect: document.getElementById('btn-disconnect'),
  btnApply:      document.getElementById('btn-apply'),
  btnStop:       document.getElementById('btn-stop'),

  // Config Panel
  btnEstKalman:     document.getElementById('btn-est-kalman'),
  btnEstObserver:   document.getElementById('btn-est-observer'),
  estKalmanGroup:   document.getElementById('est-kalman-group'),
  estObserverGroup: document.getElementById('est-observer-group'),
  kalmanQ:          document.getElementById('kalman-q'),
  kalmanR:          document.getElementById('kalman-r'),
  observerL:        document.getElementById('observer-l'),
  ctrlK:            document.getElementById('ctrl-k'),
  checkUseX1Hat:    document.getElementById('check-use-x1-hat'),
  katexDisplay:     document.getElementById('katex-display'),

  // Ajuste de Centro (Nivelamento + Calibração de 5 Pontos)
  btnCalTabTrim:  document.getElementById('btn-cal-tab-trim'),
  btnCalTabTouch: document.getElementById('btn-cal-tab-touch'),
  calTrimGroup:   document.getElementById('cal-trim-group'),
  calTouchGroup:  document.getElementById('cal-touch-group'),
  trimX:          document.getElementById('trim-x'),
  trimY:          document.getElementById('trim-y'),
  trimXVal:       document.getElementById('trim-x-val'),
  trimYVal:       document.getElementById('trim-y-val'),
  trimStatus:     document.getElementById('trim-status'),
  btnSaveTrim:    document.getElementById('btn-save-trim'),
  calibStatus:    document.getElementById('calib-status'),
  btnOpenCalib:   document.getElementById('btn-open-calib'),

  // Posição 2D
  plateCanvas:     document.getElementById('plate-canvas'),
  plateCoords:     document.getElementById('plate-coords'),
  checkPlateTrail: document.getElementById('check-plate-trail'),
  btnClearTrail:   document.getElementById('btn-clear-trail'),

  // Charts & Toolbar
  canvasPos:          document.getElementById('chart-pos'),
  canvasVel:          document.getElementById('chart-vel'),
  canvasAng:          document.getElementById('chart-ang'),
  chartPosContainer:  document.getElementById('chart-pos-container'),
  chartVelContainer:  document.getElementById('chart-vel-container'),
  chartAngContainer:  document.getElementById('chart-ang-container'),
  checkChartPos:      document.getElementById('check-chart-pos'),
  checkChartVel:      document.getElementById('check-chart-vel'),
  checkChartAng:      document.getElementById('check-chart-ang'),

  timeWindow:         document.getElementById('time-window'),
  checkCursorVisible: document.getElementById('check-cursor-visible'),
  btnPause:           document.getElementById('btn-pause'),
  iconPause:          document.getElementById('icon-pause'),
  iconResume:         document.getElementById('icon-resume'),
  btnClear:           document.getElementById('btn-clear'),
  btnExport:          document.getElementById('btn-export'),
  csvAll:             document.getElementById('csv-all'),
  csvVisible:         document.getElementById('csv-visible'),

  // Modais
  modalClear:           document.getElementById('modal-clear'),
  btnModalClearCancel:  document.getElementById('btn-modal-clear-cancel'),
  btnModalClearConfirm: document.getElementById('btn-modal-clear-confirm'),

  modalHelp:         document.getElementById('modal-help'),
  modalHelpTitle:    document.getElementById('modal-help-title'),
  modalHelpBody:     document.getElementById('modal-help-body'),
  btnModalHelpClose: document.getElementById('btn-modal-help-close'),

  modalReset:           document.getElementById('modal-reset'),
  btnModalResetCancel:  document.getElementById('btn-modal-reset-cancel'),
  btnModalResetConfirm: document.getElementById('btn-modal-reset-confirm'),

  modalCalib:         document.getElementById('modal-calib'),
  btnModalCalibClose: document.getElementById('btn-modal-calib-close'),
  btnCalibCancel:     document.getElementById('btn-calib-cancel'),
  btnCalibCapture:    document.getElementById('btn-calib-capture'),
  calibStepTitle:     document.getElementById('calib-step-title'),
  calibStepDesc:      document.getElementById('calib-step-desc'),
  calibAdcLive:       document.getElementById('calib-adc-live'),
  calibTargetDot:     document.getElementById('calib-target-dot'),

  compatWarning: document.getElementById('compat-warning'),

  // Resize handles
  resizeH:       document.getElementById('resize-h'),
  appContent:    document.getElementById('app-content'),
  resizeCharts1: document.getElementById('resize-charts-1'),
  resizeCharts2: document.getElementById('resize-charts-2'),
  chartsArea:    document.getElementById('charts-area'),
  toolbar:       document.getElementById('chart-toolbar'),
};

const CHART_CONTAINERS = {
  pos: els.chartPosContainer,
  vel: els.chartVelContainer,
  ang: els.chartAngContainer,
};

const CHART_CHECKS = {
  pos: els.checkChartPos,
  vel: els.checkChartVel,
  ang: els.checkChartAng,
};

const serial = new SerialManager();
const charts = new ChartManager();
const plate  = new PlateVisualizer(els.plateCanvas, els.plateCoords);

let _trimSendTimer = null;
/** Gráficos visíveis atualmente (1 a 3; padrão: Posição e Ângulos) */
let _activeCharts  = ['pos', 'ang'];

const config = new ConfigPanel(els, {
  onValidChange: (isValid) => _updateApplyBtn(isValid),

  onX1ModeChange: (useX1Hat) => {
    charts.setPositionMode(useX1Hat);
    if (!serial.connected) return;
    serial.sendJson({ cmd: 'set_x1_mode', use_x1_hat: useX1Hat }).catch(() => {});
  },

  onTrimPreview: (tx, ty) => {
    if (!serial.connected) return;
    if (_trimSendTimer) clearTimeout(_trimSendTimer);
    _trimSendTimer = setTimeout(() => {
      serial.sendJson({ cmd: 'set_trim', trim_x: tx, trim_y: ty, save: false }).catch(() => {});
    }, 55);
  },

  onSaveTrim: (tx, ty) => {
    if (!serial.connected) {
      alert('Conecte a placa primeiro para salvar o nivelamento.');
      return;
    }
    if (_trimSendTimer) clearTimeout(_trimSendTimer);
    serial.sendJson({ cmd: 'set_trim', trim_x: tx, trim_y: ty, save: true }).catch(() => {});
  },

  onCalibChange: (cal) => {
    if (!serial.connected) return;
    serial.sendJson({
      cmd:     'set_calib',
      scale_x: cal.scale_x,
      bias_x:  cal.bias_x,
      scale_y: cal.scale_y,
      bias_y:  cal.bias_y,
      custom:  cal.custom,
    }).catch(() => {});
  },

  onResetCalib: () => {
    if (!serial.connected) return;
    serial.sendJson({ cmd: 'reset_calib' }).catch(() => {});
  },
});

let _connState          = 'disconnected';
let _pendingResetGroup  = null;
let _stopTimer          = null;
let _stopRetryInterval  = null;
let _pendingStart       = false;
let _startFallbackTimer = null;

let _calibStepIdx = 0;
let _calibPoints  = {};

function _emptyCycleBuf() {
  return {
    t: null,
    touch: null,
    x: null, y: null,
    xh: null, yh: null,
    vx: null, vy: null,
    ux: null, uy: null,
  };
}

let _cycleBuf  = _emptyCycleBuf();
let _idleBuf   = { x: null, y: null };
let _adcBuf    = { x: null, y: null };
let _lastTouch = false;

function init() {
  if (!navigator.serial) {
    els.compatWarning.hidden = false;
    els.btnConnect.disabled  = true;
  }

  charts.init(els.canvasPos, els.canvasVel, els.canvasAng);
  charts.setWindow(parseFloat(els.timeWindow.value));
  config.init();
  charts.setPositionMode(config.useX1Hat);
  _syncChartVisibilityLayout();

  _bindEvents();
  _initResizeH();
  _initResizeCharts();
  _applyConnState('disconnected');
  initVersionFooter();
}

function _bindEvents() {
  els.btnConnect.addEventListener('click', _onConnectClick);
  els.btnDisconnect.addEventListener('click', () => serial.disconnect());
  serial.addEventListener('line',         (e) => _onSerialLine(e.detail));
  serial.addEventListener('disconnected', ()  => _applyConnState('disconnected'));

  els.btnApply.addEventListener('click', _onApplyClick);
  els.btnStop.addEventListener('click',  _onStopClick);

  els.timeWindow.addEventListener('change', () => {
    charts.setWindow(parseFloat(els.timeWindow.value));
  });

  els.checkCursorVisible?.addEventListener('change', () => {
    charts.setCursorVisible(els.checkCursorVisible.checked);
  });

  // Seleção de gráficos visíveis (mínimo 1, até todos os 3)
  for (const key of CHART_ORDER) {
    CHART_CHECKS[key]?.addEventListener('change', () => _onToggleChartKey(key));
  }

  els.checkPlateTrail?.addEventListener('change', () => {
    plate.setShowTrail(els.checkPlateTrail.checked);
  });
  els.btnClearTrail?.addEventListener('click', () => plate.clearTrail());

  els.btnPause.addEventListener('click', _onPauseClick);

  els.btnClear.addEventListener('click', () => { els.modalClear.hidden = false; });
  els.btnModalClearCancel.addEventListener('click', () => { els.modalClear.hidden = true; });
  els.btnModalClearConfirm.addEventListener('click', async () => {
    charts.clear();
    plate.clearTrail();
    _cycleBuf = _emptyCycleBuf();
    if (serial.connected) {
      try { await serial.sendJson({ cmd: 'reset_time' }); } catch (_) {}
    }
    els.modalClear.hidden = true;
  });

  els.btnExport.addEventListener('click', _onExportClick);

  // Assistente de Calibração de 5 Pontos (Centro + 4 Cantos Extremos)
  els.btnOpenCalib?.addEventListener('click', _openCalibWizard);
  els.btnModalCalibClose?.addEventListener('click', () => { els.modalCalib.hidden = true; });
  els.btnCalibCancel?.addEventListener('click', () => { els.modalCalib.hidden = true; });
  els.btnCalibCapture?.addEventListener('click', _onCalibCaptureStep);

  // Botões de Ajuda
  document.getElementById('btn-help-mode')?.addEventListener('click',   () => _openHelp('mode'));
  document.getElementById('btn-help-est')?.addEventListener('click',    () => _openHelp('est'));
  document.getElementById('btn-help-k')?.addEventListener('click',      () => _openHelp('k'));
  document.getElementById('btn-help-offset')?.addEventListener('click', () => _openHelp('offset'));

  els.btnModalHelpClose.addEventListener('click', () => { els.modalHelp.hidden = true; });

  // Botões de Reset
  document.getElementById('btn-reset-est')?.addEventListener('click',    () => _openReset('est'));
  document.getElementById('btn-reset-k')?.addEventListener('click',      () => _openReset('k'));
  document.getElementById('btn-reset-offset')?.addEventListener('click', () => _openReset('offset'));

  els.btnModalResetCancel.addEventListener('click', () => { els.modalReset.hidden = true; });
  els.btnModalResetConfirm.addEventListener('click', () => {
    if (_pendingResetGroup) config.resetGroup(_pendingResetGroup);
    els.modalReset.hidden = true;
  });

  document.addEventListener('keydown', (e) => {
    if (e.key === 'Escape') _closeAllModals();
  });
  els.modalClear?.addEventListener('click', (e) => { if (e.target === els.modalClear) _closeAllModals(); });
  els.modalReset?.addEventListener('click', (e) => { if (e.target === els.modalReset) _closeAllModals(); });
  els.modalHelp?.addEventListener('click',  (e) => { if (e.target === els.modalHelp)  _closeAllModals(); });
  els.modalCalib?.addEventListener('click', (e) => { if (e.target === els.modalCalib) _closeAllModals(); });
}

function _closeAllModals() {
  if (els.modalClear) els.modalClear.hidden = true;
  if (els.modalReset) els.modalReset.hidden = true;
  if (els.modalHelp)  els.modalHelp.hidden  = true;
  if (els.modalCalib) els.modalCalib.hidden = true;
}

// ---- Seleção de 1 a 3 gráficos visíveis ----------------------------

function _onToggleChartKey(key) {
  const isChecked = Boolean(CHART_CHECKS[key]?.checked);

  if (isChecked) {
    if (!_activeCharts.includes(key)) {
      _activeCharts.push(key);
    }
  } else {
    if (_activeCharts.length <= 1) {
      // Mantém pelo menos 1 gráfico visível
      CHART_CHECKS[key].checked = true;
      return;
    }
    _activeCharts = _activeCharts.filter(k => k !== key);
  }

  _syncChartVisibilityLayout();
}

function _syncChartVisibilityLayout() {
  const orderedVisible = CHART_ORDER.filter(k => _activeCharts.includes(k));

  for (const key of CHART_ORDER) {
    const active = orderedVisible.includes(key);
    if (CHART_CHECKS[key]) CHART_CHECKS[key].checked = active;

    const container = CHART_CONTAINERS[key];
    if (container) {
      container.hidden       = !active;
      container.style.flex   = '1';
      container.style.height = '';
    }
  }

  if (els.resizeCharts1) {
    if (orderedVisible.length >= 2) {
      const secondEl = CHART_CONTAINERS[orderedVisible[1]];
      if (secondEl) els.chartsArea.insertBefore(els.resizeCharts1, secondEl);
      els.resizeCharts1.hidden = false;
    } else {
      els.resizeCharts1.hidden = true;
    }
  }

  if (els.resizeCharts2) {
    if (orderedVisible.length >= 3) {
      const thirdEl = CHART_CONTAINERS[orderedVisible[2]];
      if (thirdEl) els.chartsArea.insertBefore(els.resizeCharts2, thirdEl);
      els.resizeCharts2.hidden = false;
    } else {
      els.resizeCharts2.hidden = true;
    }
  }

  charts.setVisibleCharts(orderedVisible);
}

// ---- Assistente Visual de Calibração de 5 Pontos ------------------

function _openCalibWizard() {
  if (!serial.connected) {
    alert('Conecte a placa primeiro para calibrar a tela.');
    return;
  }
  _calibStepIdx = 0;
  _calibPoints  = {};
  _renderCalibStep();
  els.modalCalib.hidden = false;
}

function _renderCalibStep() {
  const step = CALIB_STEPS[_calibStepIdx];
  if (!step) return;
  els.calibStepTitle.textContent = step.title;
  els.calibStepDesc.textContent  = step.desc;
  if (els.calibTargetDot) {
    els.calibTargetDot.setAttribute('cx', String(step.cx));
    els.calibTargetDot.setAttribute('cy', String(step.cy));
  }
  _refreshCalibLiveAdc();
}

function _refreshCalibLiveAdc() {
  if (els.modalCalib?.hidden) return;
  const { x, y } = config.lastAdc;
  if (config.ballTouched && x != null && y != null) {
    els.calibAdcLive.textContent = `Contato OK — ADC: rawX = ${Math.round(x)} | rawY = ${Math.round(y)}`;
    els.calibAdcLive.style.color = '#2E7D32';
    els.btnCalibCapture.disabled = false;
  } else {
    els.calibAdcLive.textContent = 'Aguardando esfera tocar a tela...';
    els.calibAdcLive.style.color = '#777777';
    els.btnCalibCapture.disabled = true;
  }
}

function _onCalibCaptureStep() {
  const { x, y } = config.lastAdc;
  if (!config.ballTouched || x == null || y == null) return;

  const step = CALIB_STEPS[_calibStepIdx];
  _calibPoints[step.key] = { x, y };
  _calibStepIdx++;

  if (_calibStepIdx < CALIB_STEPS.length) {
    _renderCalibStep();
  } else {
    if (config.applyFivePointCalibration(_calibPoints)) {
      els.modalCalib.hidden = true;
      plate.clearTrail();
    } else {
      _calibStepIdx = 0;
      _calibPoints  = {};
      _renderCalibStep();
    }
  }
}

// ---- Conexão e Controle -------------------------------------------

async function _onConnectClick() {
  try {
    _applyConnState('waiting');
    await serial.connect();
    setTimeout(() => {
      if (serial.connected && _connState === 'waiting') {
        serial.sendJson({ cmd: 'ping' }).catch(() => {});
      }
    }, 900);
    setTimeout(() => {
      if (_connState === 'waiting') {
        _applyConnState('connected');
      }
    }, 3000);
  } catch (err) {
    _applyConnState('disconnected');
    console.warn('Conexão cancelada:', err.message);
  }
}

async function _onApplyClick() {
  const payload = config.getPayload();
  if (!payload) return;
  try {
    // Bloqueia amostras em trânsito até o ACK sincronizado dos dois núcleos da ESP32
    _pendingStart = true;
    _cycleBuf     = _emptyCycleBuf();
    await serial.sendJson(payload);

    if (_startFallbackTimer) clearTimeout(_startFallbackTimer);
    _startFallbackTimer = setTimeout(() => {
      if (_pendingStart) {
        _pendingStart = false;
        charts.clear();
        plate.clearTrail();
        _cycleBuf = _emptyCycleBuf();
        _applyConnState('running');
      }
    }, 500);
  } catch (err) {
    _pendingStart = false;
    console.error('Falha ao enviar:', err);
  }
}

async function _onStopClick() {
  try {
    _applyConnState('stopping');

    const trySendStop = async () => {
      try {
        await serial.sendJson({ cmd: 'stop' });
        await serial.sendRaw('s');
      } catch (_) {}
    };

    await trySendStop();

    if (_stopRetryInterval) clearInterval(_stopRetryInterval);
    if (_stopTimer) clearTimeout(_stopTimer);

    let retries = 0;
    _stopRetryInterval = setInterval(async () => {
      if (_connState !== 'stopping' || ++retries > 8) {
        clearInterval(_stopRetryInterval);
        _stopRetryInterval = null;
        return;
      }
      await trySendStop();
    }, 60);

    _stopTimer = setTimeout(() => {
      if (_stopRetryInterval) clearInterval(_stopRetryInterval);
      _stopRetryInterval = null;
      if (_connState === 'stopping') {
        _applyConnState('connected');
      }
    }, 1500);
  } catch (err) {
    console.error('Falha ao parar:', err);
    _applyConnState('connected');
  }
}

function _onPauseClick() {
  if (charts.isPaused) {
    charts.resume();
    els.iconPause.hidden  = false;
    els.iconResume.hidden = true;
    els.btnPause.title    = 'Pausar gráfico';
  } else {
    charts.pause();
    els.iconPause.hidden  = true;
    els.iconResume.hidden = false;
    els.btnPause.title    = 'Retomar gráfico';
  }
}

function _onExportClick() {
  const isVisible = els.csvVisible.checked;
  const samples   = isVisible ? charts.getVisibleSamples() : charts.getAllSamples();
  exportCsv(samples, config.estimator, isVisible);
}

function _openHelp(group) {
  const content = HELP_CONTENT[group];
  if (!content) return;
  els.modalHelpTitle.textContent = content.title;
  els.modalHelpBody.innerHTML    = content.html;
  els.modalHelp.hidden = false;
}

function _openReset(group) {
  _pendingResetGroup = group;
  const labels = {
    est:    'do estimador de estados',
    k:      'dos ganhos K e modo de realimentação',
    offset: 'do nivelamento e da calibração',
  };
  document.getElementById('modal-reset-text').textContent =
    `Restaurar os valores padrão ${labels[group] ?? ''}?`;
  els.modalReset.hidden = false;
}

function _onSerialLine(line) {
  if (line.startsWith('{')) {
    try {
      const data = JSON.parse(line);
      if (data.nvs) {
        config.loadFromDeviceState(data);
      }
      if (data.status === 'ok') {
        const ack = data.ack || '';
        if (_pendingStart && (ack === 'apply' || ack === '')) {
          if (_startFallbackTimer) {
            clearTimeout(_startFallbackTimer);
            _startFallbackTimer = null;
          }
          _pendingStart = false;
          charts.clear();
          plate.clearTrail();
          _cycleBuf = _emptyCycleBuf();
          _applyConnState('running');
        } else if (_connState === 'waiting' && (ack === 'ping' || ack === '')) {
          _applyConnState('connected');
        } else if (_connState === 'stopping' && (ack === 'stop' || ack === '')) {
          if (_stopRetryInterval) clearInterval(_stopRetryInterval);
          if (_stopTimer) clearTimeout(_stopTimer);
          _stopRetryInterval = null;
          _stopTimer         = null;
          _cycleBuf          = _emptyCycleBuf();
          _applyConnState('connected');
        }
      }
    } catch (_) {}
    return;
  }

  if (line === '>status:pronto' && serial.connected) {
    serial.sendJson({ cmd: 'ping' }).catch(() => {});
    return;
  }

  if (line.startsWith('>')) {
    if (_pendingStart || _connState === 'stopping') return;

    const colon = line.indexOf(':');
    if (colon < 2) return;
    const name = line.substring(1, colon);
    const val  = parseFloat(line.substring(colon + 1));
    if (isNaN(val)) return;

    if (name === 'touch') {
      _lastTouch = (val >= 0.5);
      _cycleBuf.touch = _lastTouch;
      if (!_lastTouch) {
        config.updateLiveAdc(null, null, false);
        _refreshCalibLiveAdc();
        if (_connState !== 'running' && !charts.isPaused) {
          plate.setBallAbsent();
        }
      }
      return;
    }

    if (name === 'adc_x') {
      _adcBuf.x = val;
      config.updateLiveAdc(_adcBuf.x, _adcBuf.y, _lastTouch);
      _refreshCalibLiveAdc();
      return;
    }
    if (name === 'adc_y') {
      _adcBuf.y = val;
      config.updateLiveAdc(_adcBuf.x, _adcBuf.y, _lastTouch);
      _refreshCalibLiveAdc();
      return;
    }

    if (name === 'idle_x') {
      _idleBuf.x = val;
      return;
    }
    if (name === 'idle_y') {
      _idleBuf.y = val;
      if (_idleBuf.x !== null && _lastTouch && !charts.isPaused) {
        plate.updatePosition(_idleBuf.x, _idleBuf.y);
      }
      _idleBuf = { x: null, y: null };
      return;
    }

    if (name === 't')       _cycleBuf.t  = val;
    else if (name === 'x')  _cycleBuf.x  = val;
    else if (name === 'y')  _cycleBuf.y  = val;
    else if (name === 'xh') _cycleBuf.xh = val;
    else if (name === 'yh') _cycleBuf.yh = val;
    else if (name === 'vx') _cycleBuf.vx = val;
    else if (name === 'vy') _cycleBuf.vy = val;
    else if (name === 'ux') _cycleBuf.ux = val;
    else if (name === 'uy') _cycleBuf.uy = val;

    if (
      _cycleBuf.x  !== null &&
      _cycleBuf.y  !== null &&
      _cycleBuf.xh !== null &&
      _cycleBuf.yh !== null &&
      _cycleBuf.vx !== null &&
      _cycleBuf.vy !== null &&
      _cycleBuf.ux !== null &&
      _cycleBuf.uy !== null
    ) {
      if (_connState === 'running') {
        const t_ms        = (_cycleBuf.t !== null) ? _cycleBuf.t : 0;
        const ballPresent = (_cycleBuf.touch !== null) ? _cycleBuf.touch : true;

        charts.pushSample({
          t_ms,
          x:  _cycleBuf.x,
          y:  _cycleBuf.y,
          xh: _cycleBuf.xh,
          yh: _cycleBuf.yh,
          vx: _cycleBuf.vx,
          vy: _cycleBuf.vy,
          ux: _cycleBuf.ux,
          uy: _cycleBuf.uy,
          ballPresent,
        });

        if (!charts.isPaused) {
          if (ballPresent) {
            plate.updatePosition(_cycleBuf.x, _cycleBuf.y);
          } else {
            plate.setBallAbsent();
          }
        }
      }
      _cycleBuf = _emptyCycleBuf();
    }
  }
}

const BADGE_CFG = {
  disconnected: { text: 'Desconectado', cls: 'badge--disconnected', showConn: true,  showDisc: false },
  waiting:      { text: 'Aguardando',   cls: 'badge--waiting',      showConn: false, showDisc: true  },
  connected:    { text: 'Conectado',    cls: 'badge--connected',    showConn: false, showDisc: true  },
  running:      { text: 'Rodando',      cls: 'badge--running',      showConn: false, showDisc: true  },
  stopping:     { text: 'Parando',      cls: 'badge--stopping',     showConn: false, showDisc: true  },
};

function _applyConnState(state) {
  _connState = state;
  const cfg  = BADGE_CFG[state];
  if (!cfg) return;

  els.badge.textContent   = cfg.text;
  els.badge.className     = `badge ${cfg.cls}`;
  els.badge.dataset.state = state;

  els.btnConnect.hidden    = !cfg.showConn;
  els.btnDisconnect.hidden = !cfg.showDisc;

  const isConn = state === 'connected' || state === 'running' || state === 'stopping';
  els.portName.textContent = isConn ? _portLabel() : '';
  els.btnApply.disabled    = !isConn || !config.isValid;
  els.btnStop.disabled     = !isConn;

  if (!isConn) {
    plate.reset();
  }
}

function _updateApplyBtn(isValid) {
  const isConn = _connState === 'connected' || _connState === 'running' || _connState === 'stopping';
  els.btnApply.disabled = !isConn || !isValid;
}

function _portLabel() {
  const info = serial.getPortInfo();
  if (info.usbVendorId) {
    const vid = info.usbVendorId.toString(16).padStart(4, '0').toUpperCase();
    const pid = (info.usbProductId ?? 0).toString(16).padStart(4, '0').toUpperCase();
    return `USB ${vid}:${pid}`;
  }
  return 'Porta Serial';
}

function _initResizeH() {
  const handle  = els.resizeH;
  const content = els.appContent;
  let dragging  = false;

  handle.addEventListener('mousedown', (e) => {
    dragging = true;
    handle.classList.add('dragging');
    document.body.style.cursor     = 'col-resize';
    document.body.style.userSelect = 'none';
    e.preventDefault();
  });

  document.addEventListener('mousemove', (e) => {
    if (!dragging) return;
    const rect  = content.getBoundingClientRect();
    const minPx = 280;
    const maxPx = Math.max(minPx, rect.width - 340);
    const px    = Math.max(minPx, Math.min(maxPx, e.clientX - rect.left));
    const pct   = (px / rect.width) * 100;
    content.style.gridTemplateColumns = `${pct.toFixed(1)}% 5px 1fr`;
  });

  document.addEventListener('mouseup', () => {
    if (!dragging) return;
    dragging = false;
    handle.classList.remove('dragging');
    document.body.style.cursor     = '';
    document.body.style.userSelect = '';
    charts.resize();
  });
}

function _bindChartSplitter(handle, pairIndex) {
  if (!handle) return;
  let dragging  = false;
  let startY    = 0;
  let startTopH = 0;
  let totalPair = 0;
  let topEl     = null;
  let botEl     = null;

  handle.addEventListener('mousedown', (e) => {
    const orderedVisible = CHART_ORDER.filter(k => _activeCharts.includes(k));
    if (orderedVisible.length < pairIndex + 2) return;

    // Congela as alturas atuais dos gráficos visíveis para redimensionar apenas o par adjacente
    for (const k of orderedVisible) {
      const el = CHART_CONTAINERS[k];
      if (el) {
        const h = el.offsetHeight;
        el.style.flex   = 'none';
        el.style.height = `${h}px`;
      }
    }

    topEl = CHART_CONTAINERS[orderedVisible[pairIndex]];
    botEl = CHART_CONTAINERS[orderedVisible[pairIndex + 1]];
    if (!topEl || !botEl) return;

    dragging  = true;
    startY    = e.clientY;
    startTopH = topEl.offsetHeight;
    totalPair = startTopH + botEl.offsetHeight;
    handle.classList.add('dragging');
    document.body.style.cursor     = 'row-resize';
    document.body.style.userSelect = 'none';
    e.preventDefault();
  });

  document.addEventListener('mousemove', (e) => {
    if (!dragging || !topEl || !botEl) return;
    const minH    = 80;
    const newTopH = Math.max(minH, Math.min(totalPair - minH, startTopH + (e.clientY - startY)));
    const newBotH = totalPair - newTopH;
    topEl.style.height = `${newTopH}px`;
    botEl.style.height = `${newBotH}px`;
  });

  document.addEventListener('mouseup', () => {
    if (!dragging) return;
    dragging = false;
    topEl    = null;
    botEl    = null;
    handle.classList.remove('dragging');
    document.body.style.cursor     = '';
    document.body.style.userSelect = '';
    charts.resize();
  });
}

function _initResizeCharts() {
  _bindChartSplitter(els.resizeCharts1, 0);
  _bindChartSplitter(els.resizeCharts2, 1);
}

init();
