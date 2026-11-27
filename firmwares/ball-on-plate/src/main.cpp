// ============================================================
/// @file main.cpp
/// @brief Ponto de entrada Dual-Core FreeRTOS da planta Ball on Plate.
// ============================================================

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

#include "config.h"
#include "fsm.h"
#include "controller.h"
#include "serial_comm.h"
#include "servoControl.h"
#include "touchScreen.h"

static ServoControl servos(SERVO_X_ID, SERVO_Y_ID, SERVO_RX_PIN, SERVO_TX_PIN, Serial2);
static TouchScreen  touch(
    TOUCH_UPPER_LEFT_PIN,
    TOUCH_UPPER_RIGHT_PIN,
    TOUCH_LOWER_LEFT_PIN,
    TOUCH_LOWER_RIGHT_PIN,
    TOUCH_SENSOR_ADC_PIN
);

static QueueHandle_t qControlEvents = nullptr;
static QueueHandle_t qPlotData      = nullptr;

void setup() {
    delay(500);
    Serial.begin(SERIAL_BAUD);
    delay(500);

    servos.offset1         = SERVO_X_OFFSET_DEG;
    servos.offset2         = SERVO_Y_OFFSET_DEG;
    servos.lowerAngleLimit = SERVO_MIN_SAFE_ANGLE_DEG;
    servos.upperAngleLimit = SERVO_MAX_SAFE_ANGLE_DEG;

    servos.init(SERVO_SERIAL_BAUD);

    qControlEvents = xQueueCreate(8, sizeof(FsmEventMessage));
    qPlotData      = xQueueCreate(64, sizeof(PlotSample));

    // controller_init ja carrega a calibracao e o trim da NVS e move os servos para o nivel salvo
    controller_init(&servos, &touch, qControlEvents, qPlotData);
    serial_comm_init(qControlEvents, qPlotData);
    delay(400);

    xTaskCreatePinnedToCore(
        serial_comm_task,
        "SerialCommTask",
        6144,
        NULL,
        1,
        NULL,
        0
    );

    xTaskCreatePinnedToCore(
        controller_task,
        "ControlTask",
        8192,
        NULL,
        2,
        NULL,
        1
    );

    Serial.println(">status:pronto");
}

void loop() {
    vTaskDelay(pdMS_TO_TICKS(1000));
}
