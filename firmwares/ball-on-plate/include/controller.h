#pragma once

// ============================================================
/// @file controller.h
/// @brief Interface da tarefa de controle em tempo real no Nucleo 1.
// ============================================================

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "fsm.h"
#include "servoControl.h"
#include "touchScreen.h"

void     controller_init(ServoControl* servos, TouchScreen* touch, QueueHandle_t qEvents, QueueHandle_t qPlot);
void     controller_task(void* pvParameters);
FsmState controller_get_state();
