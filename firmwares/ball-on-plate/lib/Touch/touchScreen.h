#pragma once

// ============================================================
/// @file touchScreen.h
/// @brief Driver da tela resistiva de 5 fios com filtragem intra-amostra
///        (mediana + teste de consistencia ADC) e despiker cinematico sem atraso de fase.
// ============================================================

#include <Arduino.h>

struct screenCoordinates {
    float x;            ///< Mediana ADC bruta do eixo X (0-4095) para calibracao
    float y;            ///< Mediana ADC bruta do eixo Y (0-4095) para calibracao
    bool  rawTouched;   ///< True quando o toque eletrico bruto (pressao + consistencia ADC) eh valido
    float xCm;          ///< Posicao X calibrada e limpa de spikes (cm)
    float yCm;          ///< Posicao Y calibrada e limpa de spikes (cm)
    bool  ballPresent;  ///< True quando a esfera esta presente na mesa (inclui coasting curto)
    bool  reacquired;   ///< True no instante em que a esfera pousa ou eh reposicionada na mesa
};

struct screenCoordinatesCm {
    float xCm;
    float yCm;
};

class TouchScreen {
private:
    int _upperLeftPin;
    int _upperRightPin;
    int _lowerLeftPin;
    int _lowerRightPin;
    int _sensorPin;
    int _interval        = 16;
    int _detectThreshold = 2000;

    float _scaleX =  0.01629879f;
    float _biasX  = -29.6549685f;
    float _scaleY = -0.01213335f;
    float _biasY  =  23.8240311f;

    float _maxAbsXCm      = 16.60f;
    float _maxAbsYCm      = 12.85f;
    float _maxInnovCm     = 1.55f;
    float _maxStepCm      = 2.50f;
    int   _maxAdSpread    = 40;
    uint8_t _maxCoast     = 5;

    // Estado interno do despiker cinematico (zero atraso de fase)
    bool    _tracking         = false;
    bool    _justRecalibrated = false;
    float   _cleanXCm         = 0.0f;
    float   _cleanYCm         = 0.0f;
    float   _velXStep         = 0.0f;
    float   _velYStep         = 0.0f;
    uint8_t _missingCount     = 0;
    uint8_t _relocCount       = 0;
    float   _relocRefXCm      = 0.0f;
    float   _relocRefYCm      = 0.0f;

    bool _newReading = false;

    screenCoordinates   _currentScreenCoordinates   = {0.0f, 0.0f, false, 0.0f, 0.0f, false, false};
    screenCoordinatesCm _currentScreenCoordinatesCm = {0.0f, 0.0f};

    void setPins();
    bool readAxisBurst(char axis, int& medianOut);

public:
    TouchScreen(int upperLeft, int upperRight, int lowerLeft, int lowerRight, int sensorPin);
    ~TouchScreen();

    bool detectTouch(int threshold = 2000);
    screenCoordinates getCoordinates();
    screenCoordinatesCm getCoordinatesCm(float xValue, float yValue);
    void setCalibration(float scaleX, float biasX, float scaleY, float biasY);
    void setFilterParams(int detectThreshold, int maxAdcSpread, float maxAbsXCm, float maxAbsYCm,
                         float maxInnovCm, float maxStepCm, uint8_t maxCoastSamples);
    void resetTracking();
    bool screenUpdated();
    void setSamplingTime(int milliseconds);
};
