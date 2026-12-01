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

// Sincronizacao deterministica de epoca/ACK entre Nucleo 0 e Nucleo 1
uint32_t controller_bump_epoch();
uint32_t controller_get_epoch();
void     controller_prepare_ack();
void     controller_wait_ack(TickType_t timeoutTicks);
