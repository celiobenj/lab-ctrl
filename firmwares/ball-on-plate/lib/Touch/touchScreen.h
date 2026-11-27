#pragma once

#include <Arduino.h>

struct screenCoordinates {
    float x;
    float y;
    bool  touched;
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
    int _interval = 16;
    int _detectThreshold = 1200;

    float _scaleX =  0.01629879f;
    float _biasX  = -29.6549685f;
    float _scaleY = -0.01213335f;
    float _biasY  =  23.8240311f;

    bool _newReading = false;

    screenCoordinates   _currentScreenCoordinates   = {0.0f, 0.0f, false};
    screenCoordinatesCm _currentScreenCoordinatesCm = {0.0f, 0.0f};

    void setPins();
    int  readCoordinate(char coordinate);

public:
    TouchScreen(int upperLeft, int upperRight, int lowerLeft, int lowerRight, int sensorPin);
    ~TouchScreen();

    bool detectTouch(int threshold = 1200);
    screenCoordinates getCoordinates();
    screenCoordinatesCm getCoordinatesCm(float xValue, float yValue);
    void setCalibration(float scaleX, float biasX, float scaleY, float biasY);
    bool screenUpdated();
    void setSamplingTime(int milliseconds);
};
