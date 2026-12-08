#pragma once

#include <BasicLinearAlgebra.h>
using namespace BLA;

// ============================================================
/// @file stateSpaceMatrices.h
/// @brief Modelo matematico em Espaco de Estados discreto fixo (Ts = 35 ms).
// ============================================================

static const int SYSTEM_ORDER = 2;

struct StateSpaceModel {
    Matrix<SYSTEM_ORDER, SYSTEM_ORDER> A;
    Matrix<SYSTEM_ORDER, 1> B;
    Matrix<1, SYSTEM_ORDER> C;
    Matrix<1, 1> D;
};

// Modelo identico ao ball-on-plate-serial para Ts = 35 ms
inline StateSpaceModel sys = {
    {
        1.0f, 0.0349f,
        0.0f, 1.0f
    },
    {
        -0.0019f,
        -0.1078f
    },
    {1.0f, 0.0f},
    {0.0f}
};
