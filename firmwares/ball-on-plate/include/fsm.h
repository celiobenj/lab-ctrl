#pragma once

// ============================================================
/// @file fsm.h
/// @brief Definicoes de estados, eventos da FSM e estruturas FreeRTOS.
// ============================================================

#include <Arduino.h>
#include "config.h"

enum EstimatorType {
    ESTIMATOR_KALMAN,
    ESTIMATOR_OBSERVER
};

enum FsmState {
    STATE_IDLE,      ///< Mesa nivelada em repouso, enviando posicao 2D em cm
    STATE_RUNNING,   ///< Controle em malha fechada ativo (Ts = 35 ms)
    STATE_STOPPING   ///< Nivelando a mesa e retornando para IDLE
};

enum FsmEventType {
    EVT_APPLY,       ///< Aplicar parametros e iniciar controle
    EVT_STOP,        ///< Parar controle, nivelar mesa e voltar para IDLE
    EVT_RESET_TIME,  ///< Reiniciar base temporal (t = 0)
    EVT_SET_X1_MODE, ///< Alternar entre x1 (medida) e x1_hat (estimada) no controlador
    EVT_SET_TRIM,    ///< Atualizar nivelamento angular dos servos
    EVT_SET_CALIB,   ///< Atualizar calibracao linear da tela touch
    EVT_RESET_CALIB  ///< Restaurar trim e calibracao padrao
};

struct TouchCalibration {
    float scaleX = DEFAULT_TOUCH_SCALE_X;
    float biasX  = DEFAULT_TOUCH_BIAS_X;
    float scaleY = DEFAULT_TOUCH_SCALE_Y;
    float biasY  = DEFAULT_TOUCH_BIAS_Y;
    bool  custom = false;
};

struct ControlParams {
    EstimatorType estimator = ESTIMATOR_KALMAN;

    // Define se a realimentacao de posicao usa x1_hat (true) ou x1 da tela (false)
    bool useEstimatedPos = true;

    // Ganhos da Realimentacao de Estados: u = -K * x_ctrl
    float k1 = DEFAULT_K1;
    float k2 = DEFAULT_K2;

    // Parametros do Filtro de Kalman: Q = diag(q1, q2), R = [r]
    float q1 = DEFAULT_Q1;
    float q2 = DEFAULT_Q2;
    float r  = DEFAULT_R;

    // Ganhos do Observador de Luenberger: L = [l1, l2]^T
    float l1 = DEFAULT_L1;
    float l2 = DEFAULT_L2;

    // Ajuste fino de nivelamento angular da mesa (graus somados ao centro dos servos)
    float trimDegX = 0.0f;
    float trimDegY = 0.0f;

    // Coeficientes de calibracao da tela resistiva (cm)
    TouchCalibration calib;
};

struct FsmEventMessage {
    FsmEventType  type;
    ControlParams params;
    uint32_t      epoch     = 0;     ///< Epoca da sessao para descarte deterministico de amostras antigas
    bool          notifyAck = false; ///< Sinaliza semaforo para o Nucleo 0 apos aplicar o evento
};

struct PlotSample {
    uint32_t      epoch;        ///< Epoca em que a amostra foi gerada no Nucleo 1
    unsigned long t_ms;
    float         rawAdcX;      ///< Leitura ADC bruta X (0-4095) para assistente de calibracao
    float         rawAdcY;      ///< Leitura ADC bruta Y (0-4095) para assistente de calibracao
    float         posXCm;       ///< x1 (X): Posicao X entregue pela biblioteca da tela em cm
    float         posYCm;       ///< x1 (Y): Posicao Y entregue pela biblioteca da tela em cm
    float         posHatXCm;    ///< x1_hat (X): Posicao X estimada pelo filtro/observador em cm
    float         posHatYCm;    ///< x1_hat (Y): Posicao Y estimada pelo filtro/observador em cm
    float         velHatXCms;   ///< x2_hat (X): Velocidade X estimada pelo filtro/observador em cm/s
    float         velHatYCms;   ///< x2_hat (Y): Velocidade Y estimada pelo filtro/observador em cm/s
    float         uDegX;        ///< Angulo de controle enviado ao servo X [-25° a +25°]
    float         uDegY;        ///< Angulo de controle enviado ao servo Y [-25° a +25°]
    bool          ballPresent;  ///< True quando a esfera esta presente na mesa
    bool          isIdleSample; ///< True quando em STATE_IDLE
};
