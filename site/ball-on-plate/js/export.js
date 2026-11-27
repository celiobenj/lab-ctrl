// ============================================================
// export.js — exportação completa de dados CSV do Ball on Plate
// Coleta todos os sinais (x1, x1_hat, x2_hat, u) mesmo com gráficos ocultos
// ============================================================

function fmt(val, decimals = 2) {
  return (val !== null && val !== undefined && !Number.isNaN(Number(val)))
    ? Number(val).toFixed(decimals)
    : '';
}

export function exportCsv(samples, estimator, isVisibleOnly = false) {
  if (!samples || samples.length === 0) {
    alert('Nenhum dado acumulado para exportar.');
    return;
  }

  const lines = [
    'tempo_ms,ref_cm,x1_x_cm,x1_y_cm,x1_hat_x_cm,x1_hat_y_cm,x2_hat_x_cms,x2_hat_y_cms,ux_deg,uy_deg',
  ];

  for (const s of samples) {
    lines.push([
      s.t_ms,
      '0.0',
      fmt(s.x,  2),
      fmt(s.y,  2),
      fmt(s.xh, 2),
      fmt(s.yh, 2),
      fmt(s.vx, 2),
      fmt(s.vy, 2),
      fmt(s.ux, 2),
      fmt(s.uy, 2),
    ].join(','));
  }

  const csvContent = lines.join('\r\n') + '\r\n';
  const blob = new Blob([csvContent], { type: 'text/csv;charset=utf-8;' });
  const url  = URL.createObjectURL(blob);

  const now = new Date();
  const pad = (n) => String(n).padStart(2, '0');
  const dateStr = `${now.getFullYear()}-${pad(now.getMonth() + 1)}-${pad(now.getDate())}`
    + `T${pad(now.getHours())}-${pad(now.getMinutes())}-${pad(now.getSeconds())}`;
  const prefix  = isVisibleOnly ? 'ball-on-plate-visivel' : 'ball-on-plate';

  const link = document.createElement('a');
  link.setAttribute('href', url);
  link.setAttribute('download', `${prefix}-${estimator}-${dateStr}.csv`);
  document.body.appendChild(link);
  link.click();
  document.body.removeChild(link);
  URL.revokeObjectURL(url);
}
