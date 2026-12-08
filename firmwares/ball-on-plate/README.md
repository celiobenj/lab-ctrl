# Firmware — Planta Ball on Plate (`lab-ctrl`)

Firmware FreeRTOS Dual-Core para controle em Espaço de Estados da planta **Ball on Plate** (Mesa de 2 Graus de Liberdade com tela resistiva de 5 fios de $315 \times 240\text{ mm}$ e servomotores de barramento serial **Hiwonder LX-15D** via placa controladora **LBSC**).

## Arquitetura Dual-Core

- **Núcleo 0 (`serial_comm_task`)**: Comunicação Web Serial a **460.800 baud**, recepção de comandos JSON, persistência em memória não volátil (**NVS** via `<Preferences.h>`), parada de emergência prioritária (`'s'`) e envio não-bloqueante de telemetria (`>t`, `>touch`, `>x`, `>y`, `>xh`, `>yh`, `>vx`, `>vy`, `>ux`, `>uy`).
- **Núcleo 1 (`controller_task`)**: Máquina de estados (`STATE_IDLE`, `STATE_RUNNING`, `STATE_STOPPING`) com período de amostragem fixo $T_s = 35\text{ ms}$, leitura da tela touch resistiva, estimação de estados configurável (**Filtro de Kalman** $Q/R$ ou **Observador de Luenberger** $L$), seleção entre posição medida ($x_1$) ou estimada ($\hat{x}_1$) na realimentação de estados ($u = -Kx$) e ajuste em tempo real de nivelamento e calibração.
