#pragma once

// ============================================================
/// @file config.h
/// @brief Constantes de hardware, pinagem, servos LX-15D e parametros padrao.
// ============================================================

// --- Comunicacao Serial USB de Alta Velocidade (Web Serial API) ---
#define SERIAL_BAUD                 460800

// --- Barramento Serial Servos Hiwonder LX-15D via Controladora LBSC (UART2) ---
#define SERVO_SERIAL_BAUD           9600
#define SERVO_RX_PIN                16
#define SERVO_TX_PIN                17

// --- Identificadores (IDs) dos Servos Validados em Bancada ---
#define SERVO_X_ID                  2       ///< ID do servo responsavel pelo eixo X
#define SERVO_Y_ID                  1       ///< ID do servo responsavel pelo eixo Y (sentido invertido)

// --- Parametros Fisicos e Limites dos Servos LX-15D ---
#define SERVO_X_OFFSET_DEG          120.0f  ///< Posicao central nominal do servo X em graus (pos 500)
#define SERVO_Y_OFFSET_DEG          120.0f  ///< Posicao central nominal do servo Y em graus (pos 500)
#define SERVO_MAX_TRIM_DEG          12.0f   ///< Limite maximo de ajuste fino de nivelamento (+-12 graus)
#define SERVO_MAX_DEFLECTION_DEG    25.0f   ///< Saturacao da acao de controle (+-25 graus)
#define SERVO_MIN_SAFE_ANGLE_DEG    85.0f   ///< Limite fisico inferior absoluto de seguranca em graus
#define SERVO_MAX_SAFE_ANGLE_DEG    155.0f  ///< Limite fisico superior absoluto de seguranca em graus
#define SERVO_MOVE_TIME_MS          50      ///< Tempo do comando moveServos em ms validado com a fonte

// --- Pinos e Parametros de Filtragem da Tela Touch Resistiva de 5 Fios ---
#define TOUCH_UPPER_LEFT_PIN        27
#define TOUCH_UPPER_RIGHT_PIN       26
#define TOUCH_LOWER_LEFT_PIN        32
#define TOUCH_LOWER_RIGHT_PIN       33
#define TOUCH_SENSOR_ADC_PIN        25
#define TOUCH_DETECT_THRESHOLD      2000    ///< Limiar ADC (0-4095) com INPUT_PULLDOWN (~45k) para rejeitar contatos frouxos
#define TOUCH_ADC_MIN_VALID         200     ///< Limite inferior de sanidade do ADC (rejeita curto em 0V)
#define TOUCH_ADC_MAX_VALID         3900    ///< Limite superior de sanidade do ADC (rejeita aberto em 3.3V)
#define TOUCH_MAX_ADC_SPREAD        40      ///< Dispersao maxima entre sub-amostras rapidas para validar contato firme

// --- Dimensoes Fisicas da Mesa e Despiker Cinematico (31.5 x 24.0 cm) ---
#define PLATE_HALF_WIDTH_CM         15.75f  ///< Semi-eixo X em cm (+-15.75 cm)
#define PLATE_HALF_HEIGHT_CM        12.00f  ///< Semi-eixo Y em cm (+-12.00 cm)
#define TOUCH_BOUNDS_MARGIN_CM      0.85f   ///< Margem fisica nas bordas (aceita cantos em +-16.6 / +-12.85 cm)
#define TOUCH_MAX_INNOVATION_CM     1.55f   ///< Desvio maximo em relacao a predicao linear em 35 ms (limite fisico ~0.36 cm)
#define TOUCH_MAX_STEP_CM           2.50f   ///< Deslocamento maximo absoluto aceito em 35 ms (~0.71 m/s)
#define TOUCH_COAST_MAX_SAMPLES     5       ///< Amostras de coasting suave durante micro-perda de contato (~175 ms)

// --- Calibracao Linear Padrao da Tela Touch (xCm = scaleX * rawX + biasX) ---
#define DEFAULT_TOUCH_SCALE_X       0.01629879f
#define DEFAULT_TOUCH_BIAS_X       -29.6549685f
#define DEFAULT_TOUCH_SCALE_Y      -0.01213335f
#define DEFAULT_TOUCH_BIAS_Y        23.8240311f

// --- Parametros Padrao de Amostragem e Controle ---
#define SAMPLE_TIME_MS              35      ///< Periodo de amostragem fixo em milissegundos
#define DEFAULT_K1                 -17.8954f
#define DEFAULT_K2                 -10.0515f
#define DEFAULT_Q1                  0.01f
#define DEFAULT_Q2                  200.0f
#define DEFAULT_R                   150.0f
#define DEFAULT_L1                  0.53825860f
#define DEFAULT_L2                  3.18480427f
