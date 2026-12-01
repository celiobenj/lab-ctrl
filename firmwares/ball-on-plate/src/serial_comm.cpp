// ============================================================
/// @file serial_comm.cpp
/// @brief Implementacao da comunicacao serial USB (460.800 baud) no Nucleo 0.
// ============================================================

#include "serial_comm.h"
#include "controller.h"
#include "storage.h"
#include <ArduinoJson.h>

static QueueHandle_t _qEvents = nullptr;
static QueueHandle_t _qPlot   = nullptr;

#define RX_BUFFER_SIZE 1024
static char   _rxBuffer[RX_BUFFER_SIZE];
static size_t _rxIndex = 0;

static void _send_state_response(const char* ackType, bool ok = true) {
    PersistedCalibration persisted;
    storage_load(persisted);

    StaticJsonDocument<384> res;
    res["status"]     = ok ? "ok" : "error";
    res["ack"]        = ackType;
    res["nvs"]        = true;
    res["trim_saved"] = persisted.trimSaved;
    res["trim_x"]     = persisted.trimDegX;
    res["trim_y"]     = persisted.trimDegY;
    JsonObject cal = res.createNestedObject("calib");
    cal["scale_x"] = persisted.calib.scaleX;
    cal["bias_x"]  = persisted.calib.biasX;
    cal["scale_y"] = persisted.calib.scaleY;
    cal["bias_y"]  = persisted.calib.biasY;
    cal["custom"]  = persisted.calib.custom;

    serializeJson(res, Serial);
    Serial.println();
}

static void _send_sync_event_and_ack(FsmEventMessage& msg, const char* ackType) {
    uint32_t ep = controller_bump_epoch();
    if (_qPlot != nullptr) {
        xQueueReset(_qPlot);
    }
    controller_prepare_ack();
    msg.epoch     = ep;
    msg.notifyAck = true;
    xQueueSend(_qEvents, &msg, portMAX_DELAY);

    // Aguarda o Nucleo 1 concluir eventual leitura de 34 ms em andamento, aplicar o evento
    // e limpar _qPlot, garantindo que {"status":"ok"} seja uma barreira exata no fluxo serial!
    controller_wait_ack(pdMS_TO_TICKS(60));
    if (_qPlot != nullptr) {
        xQueueReset(_qPlot);
    }

    Serial.print("{\"status\":\"ok\",\"ack\":\"");
    Serial.print(ackType);
    Serial.println("\"}");
}

static void _process_json_line(const char* jsonStr) {
    if (strstr(jsonStr, "\"stop\"") != nullptr || strstr(jsonStr, "\"STOP\"") != nullptr) {
        FsmEventMessage msg;
        msg.type = EVT_STOP;
        _send_sync_event_and_ack(msg, "stop");
        return;
    }

    StaticJsonDocument<1024> doc;
    DeserializationError err = deserializeJson(doc, jsonStr);
    if (err) {
        Serial.println("{\"status\":\"error\",\"msg\":\"json_invalido\"}");
        return;
    }

    const char* cmd = doc["cmd"] | "";

    if (strcmp(cmd, "ping") == 0) {
        _send_state_response("ping", true);
        return;
    }

    if (strcmp(cmd, "stop") == 0) {
        FsmEventMessage msg;
        msg.type = EVT_STOP;
        _send_sync_event_and_ack(msg, "stop");
        return;
    }

    if (strcmp(cmd, "reset_time") == 0) {
        FsmEventMessage msg;
        msg.type = EVT_RESET_TIME;
        _send_sync_event_and_ack(msg, "reset_time");
        return;
    }

    // Alternancia ao vivo entre usar x1_hat ou x1 na lei de controle
    if (strcmp(cmd, "set_x1_mode") == 0) {
        FsmEventMessage msg;
        msg.type = EVT_SET_X1_MODE;
        msg.params.useEstimatedPos = doc["use_x1_hat"] | true;
        xQueueSend(_qEvents, &msg, portMAX_DELAY);
        return;
    }

    // Nivelamento fino dos servos (ao vivo ao arrastar slider, e persistido quando save=true)
    if (strcmp(cmd, "set_trim") == 0) {
        FsmEventMessage msg;
        msg.type = EVT_SET_TRIM;
        msg.params.trimDegX = constrain((float)(doc["trim_x"] | 0.0f), -SERVO_MAX_TRIM_DEG, SERVO_MAX_TRIM_DEG);
        msg.params.trimDegY = constrain((float)(doc["trim_y"] | 0.0f), -SERVO_MAX_TRIM_DEG, SERVO_MAX_TRIM_DEG);
        bool shouldSave     = doc["save"] | false;
        xQueueSend(_qEvents, &msg, portMAX_DELAY);

        if (shouldSave) {
            bool saved = storage_save_trim(msg.params.trimDegX, msg.params.trimDegY);
            _send_state_response("trim_saved", saved);
        }
        return;
    }

    // Calibracao de 5 pontos da tela touch + gravacao garantida na memoria da ESP32
    if (strcmp(cmd, "set_calib") == 0) {
        FsmEventMessage msg;
        msg.type = EVT_SET_CALIB;
        msg.params.calib.scaleX = doc["scale_x"] | DEFAULT_TOUCH_SCALE_X;
        msg.params.calib.biasX  = doc["bias_x"]  | DEFAULT_TOUCH_BIAS_X;
        msg.params.calib.scaleY = doc["scale_y"] | DEFAULT_TOUCH_SCALE_Y;
        msg.params.calib.biasY  = doc["bias_y"]  | DEFAULT_TOUCH_BIAS_Y;
        msg.params.calib.custom = doc["custom"]  | true;
        bool saved              = storage_save_calib(msg.params.calib);
        xQueueSend(_qEvents, &msg, portMAX_DELAY);
        _send_state_response("calib_saved", saved);
        return;
    }

    // Resetar trim e calibracao padrao na memoria da ESP32
    if (strcmp(cmd, "reset_calib") == 0) {
        PersistedCalibration defaults;
        bool ok = storage_reset_defaults(defaults);
        FsmEventMessage msg;
        msg.type = EVT_RESET_CALIB;
        xQueueSend(_qEvents, &msg, portMAX_DELAY);
        _send_state_response("reset_calib", ok);
        return;
    }

    // Aplicar parametros e iniciar controle por Realimentacao de Estados (Ts = 35 ms)
    PersistedCalibration persisted;
    storage_load(persisted);

    FsmEventMessage msg;
    msg.type            = EVT_APPLY;
    msg.params.trimDegX = persisted.trimDegX;
    msg.params.trimDegY = persisted.trimDegY;
    msg.params.calib    = persisted.calib;

    const char* estStr = doc["estimator"] | "kalman";
    msg.params.estimator = (strcmp(estStr, "observer") == 0) ? ESTIMATOR_OBSERVER : ESTIMATOR_KALMAN;

    msg.params.useEstimatedPos = doc.containsKey("use_x1_hat") ? doc["use_x1_hat"].as<bool>() : true;

    JsonArray arrK = doc["k"].as<JsonArray>();
    if (!arrK.isNull() && arrK.size() >= 2) {
        msg.params.k1 = arrK[0].as<float>();
        msg.params.k2 = arrK[1].as<float>();
    }

    JsonArray arrQ = doc["q"].as<JsonArray>();
    if (!arrQ.isNull() && arrQ.size() >= 2) {
        msg.params.q1 = max(0.0f, arrQ[0].as<float>());
        msg.params.q2 = max(0.0f, arrQ[1].as<float>());
    }
    if (doc.containsKey("r")) {
        msg.params.r = max(1e-6f, doc["r"].as<float>());
    }

    JsonArray arrL = doc["l"].as<JsonArray>();
    if (!arrL.isNull() && arrL.size() >= 2) {
        msg.params.l1 = arrL[0].as<float>();
        msg.params.l2 = arrL[1].as<float>();
    }

    if (doc.containsKey("trim_x") || doc.containsKey("trim_y")) {
        msg.params.trimDegX = constrain((float)(doc["trim_x"] | msg.params.trimDegX), -SERVO_MAX_TRIM_DEG, SERVO_MAX_TRIM_DEG);
        msg.params.trimDegY = constrain((float)(doc["trim_y"] | msg.params.trimDegY), -SERVO_MAX_TRIM_DEG, SERVO_MAX_TRIM_DEG);
    }

    _send_sync_event_and_ack(msg, "apply");
}

void serial_comm_init(QueueHandle_t qEvents, QueueHandle_t qPlot) {
    _qEvents = qEvents;
    _qPlot   = qPlot;
    _rxIndex = 0;
}

void serial_comm_task(void* pvParameters) {
    (void)pvParameters;
    static unsigned long _lastAdcSend = 0;

    for (;;) {
        while (Serial.available() > 0) {
            char c = (char)Serial.read();
            if (c == '\r') continue;

            if (_rxIndex == 0 && c != '{' && c != 's' && c != 'S' && c != '\n') {
                continue;
            }

            if (_rxIndex == 0 && (c == 's' || c == 'S')) {
                FsmEventMessage msg;
                msg.type = EVT_STOP;
                _send_sync_event_and_ack(msg, "stop");
                continue;
            }

            if (c == '\n') {
                if (_rxIndex > 0) {
                    _rxBuffer[_rxIndex] = '\0';
                    _process_json_line(_rxBuffer);
                    _rxIndex = 0;
                }
            } else {
                if (_rxIndex < RX_BUFFER_SIZE - 1) {
                    _rxBuffer[_rxIndex++] = c;
                } else {
                    _rxIndex = 0;
                }
            }
        }

        PlotSample sample;
        if (xQueueReceive(_qPlot, &sample, 0) == pdPASS) {
            // Descarta qualquer amostra pertencente a uma epoca anterior
            if (sample.epoch != controller_get_epoch()) {
                continue;
            }

            if (sample.isIdleSample) {
                Serial.print(">touch:");
                Serial.println(sample.ballPresent ? 1 : 0);
                if (sample.ballPresent) {
                    Serial.print(">idle_x:");
                    Serial.println(sample.posXCm, 2);
                    Serial.print(">idle_y:");
                    Serial.println(sample.posYCm, 2);
                    Serial.print(">adc_x:");
                    Serial.println(sample.rawAdcX, 0);
                    Serial.print(">adc_y:");
                    Serial.println(sample.rawAdcY, 0);
                }
            } else {
                Serial.print(">t:");
                Serial.println(sample.t_ms);

                Serial.print(">touch:");
                Serial.println(sample.ballPresent ? 1 : 0);

                Serial.print(">x:");
                Serial.println(sample.posXCm, 2);

                Serial.print(">y:");
                Serial.println(sample.posYCm, 2);

                Serial.print(">xh:");
                Serial.println(sample.posHatXCm, 2);

                Serial.print(">yh:");
                Serial.println(sample.posHatYCm, 2);

                Serial.print(">vx:");
                Serial.println(sample.velHatXCms, 2);

                Serial.print(">vy:");
                Serial.println(sample.velHatYCms, 2);

                Serial.print(">ux:");
                Serial.println(sample.uDegX, 2);

                Serial.print(">uy:");
                Serial.println(sample.uDegY, 2);

                if (sample.ballPresent) {
                    unsigned long now = millis();
                    if (now - _lastAdcSend >= 100) {
                        _lastAdcSend = now;
                        Serial.print(">adc_x:");
                        Serial.println(sample.rawAdcX, 0);
                        Serial.print(">adc_y:");
                        Serial.println(sample.rawAdcY, 0);
                    }
                }
            }
        } else {
            vTaskDelay(pdMS_TO_TICKS(1));
        }
    }
}
