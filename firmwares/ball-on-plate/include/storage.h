#pragma once

// ============================================================
/// @file storage.h
/// @brief Persistencia de calibracao da tela e nivelamento na NVS da ESP32.
// ============================================================

#include "fsm.h"

struct PersistedCalibration {
    float            trimDegX = 0.0f;
    float            trimDegY = 0.0f;
    TouchCalibration calib;
};

void storage_load(PersistedCalibration& out);
void storage_save_trim(float trimDegX, float trimDegY);
void storage_save_calib(const TouchCalibration& calib);
void storage_reset_defaults(PersistedCalibration& out);
