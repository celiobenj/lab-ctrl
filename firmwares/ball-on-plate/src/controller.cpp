// ============================================================
/// @file controller.cpp
/// @brief Implementacao da FSM e controle 2D em Espaco de Estados no Nucleo 1.
// ============================================================

#include "controller.h"
#include "storage.h"
#include "kalmanFilter.h"
#include "observer.h"
#include "stateSpaceMatrices.h"
#include <freertos/semphr.h>

static ServoControl*     _servos      = nullptr;
static TouchScreen*      _touch       = nullptr;
static QueueHandle_t     _qEvents     = nullptr;
static QueueHandle_t     _qPlot       = nullptr;
static SemaphoreHandle_t _semAck      = nullptr;

static volatile uint32_t _activeEpoch = 1;
static uint32_t          _core1Epoch  = 1;

static FsmState          _state       = STATE_IDLE;
static ControlParams     _params;

static KalmanFilter      _kalmanX;
static KalmanFilter      _kalmanY;
static Observer          _observerX;
static Observer          _observerY;

static float             _uX           = 0.0f;
static float             _uY           = 0.0f;
static float             _lastCleanXCm = 0.0f;
static float             _lastCleanYCm = 0.0f;
static unsigned long     _tInicio      = 0;

static inline void _saturate(float* input, float lowerLimit, float upperLimit) {
    if (*input < lowerLimit) *input = lowerLimit;
    if (*input > upperLimit) *input = upperLimit;
}

static void _apply_servo_trim() {
    if (_servos == nullptr) return;
    _servos->offset1 = SERVO_X_OFFSET_DEG + _params.trimDegX;
    _servos->offset2 = SERVO_Y_OFFSET_DEG - _params.trimDegY;
}

static void _apply_touch_calib() {
    if (_touch == nullptr) return;
    _touch->setCalibration(
        _params.calib.scaleX,
        _params.calib.biasX,
        _params.calib.scaleY,
        _params.calib.biasY
    );
}

static void _reconfigure_estimators(float initX_m, float initY_m) {
    _kalmanX.configure(sys.A, sys.B, sys.C, _params.q1, _params.q2, _params.r, initX_m);
    _kalmanY.configure(sys.A, sys.B, sys.C, _params.q1, _params.q2, _params.r, initY_m);

    Matrix<2, 1> L = {_params.l1, _params.l2};
    _observerX.configure(sys.A, sys.B, sys.C, L, initX_m);
    _observerY.configure(sys.A, sys.B, sys.C, L, initY_m);
}

uint32_t controller_bump_epoch() {
    return __atomic_add_fetch(&_activeEpoch, 1, __ATOMIC_SEQ_CST);
}

uint32_t controller_get_epoch() {
    return __atomic_load_n(&_activeEpoch, __ATOMIC_SEQ_CST);
}

void controller_prepare_ack() {
    if (_semAck != nullptr) {
        xSemaphoreTake(_semAck, 0);
    }
}

void controller_wait_ack(TickType_t timeoutTicks) {
    if (_semAck != nullptr) {
        xSemaphoreTake(_semAck, timeoutTicks);
    }
}

// Drena imediatamente eventos pendentes da fila e sinaliza o Nucleo 0 quando solicitado.
static void _drain_events() {
    FsmEventMessage msg;
    while (xQueueReceive(_qEvents, &msg, 0) == pdPASS) {
        if (msg.epoch != 0) {
            _core1Epoch = msg.epoch;
        }

        if (msg.type == EVT_APPLY) {
            _params = msg.params;
            _uX     = 0.0f;
            _uY     = 0.0f;
            _apply_servo_trim();
            _apply_touch_calib();
            _reconfigure_estimators(_lastCleanXCm * 0.01f, _lastCleanYCm * 0.01f);
            if (_qPlot != nullptr) {
                xQueueReset(_qPlot);
            }
            _tInicio = millis();
            _state   = STATE_RUNNING;
        } else if (msg.type == EVT_STOP) {
            _uX = 0.0f;
            _uY = 0.0f;
            if (_servos != nullptr) {
                _servos->startPosition(300);
            }
            if (_qPlot != nullptr) {
                xQueueReset(_qPlot);
            }
            _state = STATE_IDLE;
        } else if (msg.type == EVT_RESET_TIME) {
            if (_qPlot != nullptr) {
                xQueueReset(_qPlot);
            }
            _tInicio = millis();
        } else if (msg.type == EVT_SET_X1_MODE) {
            _params.useEstimatedPos = msg.params.useEstimatedPos;
        } else if (msg.type == EVT_SET_TRIM) {
            _params.trimDegX = msg.params.trimDegX;
            _params.trimDegY = msg.params.trimDegY;
            _apply_servo_trim();
            if (_state == STATE_IDLE && _servos != nullptr) {
                _servos->startPosition(80);
            }
        } else if (msg.type == EVT_SET_CALIB) {
            _params.calib = msg.params.calib;
            _apply_touch_calib();
        } else if (msg.type == EVT_RESET_CALIB) {
            _params.trimDegX = 0.0f;
            _params.trimDegY = 0.0f;
            _params.calib    = TouchCalibration{};
            _apply_servo_trim();
            _apply_touch_calib();
            if (_state == STATE_IDLE && _servos != nullptr) {
                _servos->startPosition(200);
            }
        }

        if (msg.notifyAck && _semAck != nullptr) {
            xSemaphoreGive(_semAck);
        }
    }
}

void controller_init(ServoControl* servos, TouchScreen* touch, QueueHandle_t qEvents, QueueHandle_t qPlot) {
    _servos  = servos;
    _touch   = touch;
    _qEvents = qEvents;
    _qPlot   = qPlot;
    _state   = STATE_IDLE;

    if (_semAck == nullptr) {
        _semAck = xSemaphoreCreateBinary();
    }

    // Carrega nivelamento e calibracao salvos na memoria NVS da ESP32
    PersistedCalibration persisted;
    storage_load(persisted);
    _params.trimDegX = persisted.trimDegX;
    _params.trimDegY = persisted.trimDegY;
    _params.calib    = persisted.calib;

    if (_touch != nullptr) {
        _touch->setSamplingTime(SAMPLE_TIME_MS);
        _touch->setFilterParams(
            TOUCH_DETECT_THRESHOLD,
            TOUCH_MAX_ADC_SPREAD,
            PLATE_HALF_WIDTH_CM + TOUCH_BOUNDS_MARGIN_CM,
            PLATE_HALF_HEIGHT_CM + TOUCH_BOUNDS_MARGIN_CM,
            TOUCH_MAX_INNOVATION_CM,
            TOUCH_MAX_STEP_CM,
            TOUCH_COAST_MAX_SAMPLES
        );
    }
    _apply_touch_calib();
    _apply_servo_trim();

    if (_servos != nullptr) {
        _servos->startPosition(500);
    }

    _reconfigure_estimators(0.0f, 0.0f);
}

FsmState controller_get_state() {
    return _state;
}

void controller_task(void* pvParameters) {
    (void)pvParameters;
    uint8_t idleDecimator = 0;

    for (;;) {
        _drain_events();

        // Leitura da tela (~34 ms). Ao retornar, drena imediatamente eventos que tenham
        // chegado durante os 34 ms para impedir que uma amostra do ensaio antigo seja
        // gerada com o _tInicio antigo apos um clique em Enviar/Parar!
        screenCoordinates coords = _touch->getCoordinates();
        _drain_events();

        if (_touch->screenUpdated()) {
            bool  ballPresent = coords.ballPresent;
            float posXCm      = coords.xCm;
            float posYCm      = coords.yCm;

            if (ballPresent) {
                _lastCleanXCm = posXCm;
                _lastCleanYCm = posYCm;

                if (coords.reacquired) {
                    _uX = 0.0f;
                    _uY = 0.0f;
                    _reconfigure_estimators(posXCm * 0.01f, posYCm * 0.01f);
                }
            }

            float posX_m = posXCm * 0.01f;
            float posY_m = posYCm * 0.01f;

            if (_state == STATE_IDLE) {
                if (ballPresent) {
                    _kalmanX.update(0.0f, posX_m);
                    _kalmanY.update(0.0f, posY_m);
                    _observerX.update(0.0f, posX_m);
                    _observerY.update(0.0f, posY_m);
                }

                idleDecimator++;
                if (idleDecimator >= 3) {
                    idleDecimator = 0;
                    if (_qPlot != nullptr && _core1Epoch == controller_get_epoch()) {
                        PlotSample sample = {};
                        sample.epoch        = _core1Epoch;
                        sample.rawAdcX      = coords.x;
                        sample.rawAdcY      = coords.y;
                        sample.posXCm       = posXCm;
                        sample.posYCm       = posYCm;
                        sample.ballPresent  = ballPresent || coords.rawTouched;
                        sample.isIdleSample = true;
                        xQueueSend(_qPlot, &sample, 0);
                    }
                }
            } else if (_state == STATE_RUNNING) {
                float uDegreeX   = 0.0f;
                float uDegreeY   = 0.0f;
                float posHatXCm  = 0.0f;
                float posHatYCm  = 0.0f;
                float velHatXCms = 0.0f;
                float velHatYCms = 0.0f;

                if (ballPresent) {
                    Matrix<2, 1> statesX;
                    Matrix<2, 1> statesY;

                    if (_params.estimator == ESTIMATOR_KALMAN) {
                        statesX = _kalmanX.update(_uX, posX_m);
                        statesY = _kalmanY.update(_uY, posY_m);
                    } else {
                        statesX = _observerX.update(_uX, posX_m);
                        statesY = _observerY.update(_uY, posY_m);
                    }

                    posHatXCm  = statesX(0, 0) * 100.0f;
                    posHatYCm  = statesY(0, 0) * 100.0f;
                    velHatXCms = statesX(1, 0) * 100.0f;
                    velHatYCms = statesY(1, 0) * 100.0f;

                    float fbPosX_m = _params.useEstimatedPos ? statesX(0, 0) : posX_m;
                    float fbPosY_m = _params.useEstimatedPos ? statesY(0, 0) : posY_m;

                    Matrix<2, 1> ctrlStateX = {fbPosX_m, statesX(1, 0)};
                    Matrix<2, 1> ctrlStateY = {fbPosY_m, statesY(1, 0)};
                    Matrix<1, 2> K          = {_params.k1, _params.k2};

                    _uX = (-K * ctrlStateX)(0, 0);
                    uDegreeX = rad2deg(_uX);
                    _saturate(&uDegreeX, -SERVO_MAX_DEFLECTION_DEG, SERVO_MAX_DEFLECTION_DEG);
                    _uX = deg2rad(uDegreeX);

                    _uY = (-K * ctrlStateY)(0, 0);
                    uDegreeY = rad2deg(_uY);
                    _saturate(&uDegreeY, -SERVO_MAX_DEFLECTION_DEG, SERVO_MAX_DEFLECTION_DEG);
                    _uY = deg2rad(uDegreeY);
                } else {
                    _uX      = 0.0f;
                    _uY      = 0.0f;
                    uDegreeX = 0.0f;
                    uDegreeY = 0.0f;
                }

                float angleX = uDegreeX + _servos->offset1;
                float angleY = -uDegreeY + _servos->offset2;
                _servos->moveServos(angleX, angleY, SERVO_MOVE_TIME_MS);

                // So enfileira se nenhum novo EVT_APPLY/EVT_STOP tiver invalidado a epoca atual
                if (_qPlot != nullptr && _core1Epoch == controller_get_epoch()) {
                    PlotSample sample;
                    sample.epoch        = _core1Epoch;
                    sample.t_ms         = millis() - _tInicio;
                    sample.rawAdcX      = coords.x;
                    sample.rawAdcY      = coords.y;
                    sample.posXCm       = posXCm;
                    sample.posYCm       = posYCm;
                    sample.posHatXCm    = posHatXCm;
                    sample.posHatYCm    = posHatYCm;
                    sample.velHatXCms   = velHatXCms;
                    sample.velHatYCms   = velHatYCms;
                    sample.uDegX        = uDegreeX;
                    sample.uDegY        = uDegreeY;
                    sample.ballPresent  = ballPresent;
                    sample.isIdleSample = false;
                    xQueueSend(_qPlot, &sample, 0);
                }
            } else if (_state == STATE_STOPPING) {
                if (_servos != nullptr) {
                    _servos->startPosition(300);
                }
                _state = STATE_IDLE;
            }
        }
    }
}
