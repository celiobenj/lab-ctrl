#pragma once

// ============================================================
/// @file serial_comm.h
/// @brief Interface da tarefa de comunicacao serial no Nucleo 0.
// ============================================================

#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "fsm.h"

void serial_comm_init(QueueHandle_t qEvents, QueueHandle_t qPlot);
void serial_comm_task(void* pvParameters);
