#ifndef SERVOCONTROL_H
#define SERVOCONTROL_H

#include <Arduino.h>
#include <LobotServoController.h>

float deg2rad(float degreeValue);
float rad2deg(float radValue);

/**
 * @brief Driver de controle para dois servomotores Hiwonder LX-15D via placa LBSC (identico ao ball-on-plate-serial).
 */
class ServoControl {
public:
    ServoControl(uint8_t servo1Id, uint8_t servo2Id, int rxPin = 16, int txPin = 17, HardwareSerial& serialPort = Serial2);
    ~ServoControl();

    void init(uint32_t baudRate = 9600);
    void startPosition(uint16_t moveTimeMs = 500);
    void moveServos(float angle1, float angle2, uint16_t moveTimeMs = 50);

    static uint16_t angleToPosition(float angleDeg);

    float offset1         = 120.0f; // Eixo X
    float offset2         = 120.0f; // Eixo Y
    float lowerAngleLimit = 95.0f;
    float upperAngleLimit = 145.0f;

private:
    int _rxPin;
    int _txPin;
    HardwareSerial&      _serial;
    LobotServoController _controller;
    LobotServo           _servos[2];

    void checkAngleSafety(float* angle) const;
};

#endif
