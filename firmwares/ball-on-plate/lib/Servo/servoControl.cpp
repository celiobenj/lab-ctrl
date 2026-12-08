#include "servoControl.h"

ServoControl::ServoControl(uint8_t servo1Id, uint8_t servo2Id, int rxPin, int txPin, HardwareSerial& serialPort)
    : _rxPin(rxPin), _txPin(txPin), _serial(serialPort), _controller(serialPort) {
    this->_servos[0].ID       = servo1Id;
    this->_servos[0].Position = 500;
    this->_servos[1].ID       = servo2Id;
    this->_servos[1].Position = 500;
}

ServoControl::~ServoControl() {}

void ServoControl::init(uint32_t baudRate) {
    this->_serial.begin(baudRate, SERIAL_8N1, this->_rxPin, this->_txPin);
}

void ServoControl::startPosition(uint16_t moveTimeMs) {
    this->moveServos(this->offset1, this->offset2, moveTimeMs);
}

void ServoControl::moveServos(float angle1, float angle2, uint16_t moveTimeMs) {
    this->checkAngleSafety(&angle1);
    this->checkAngleSafety(&angle2);

    if (moveTimeMs == 0) {
        moveTimeMs = 20;
    }

    this->_servos[0].Position = ServoControl::angleToPosition(angle1);
    this->_servos[1].Position = ServoControl::angleToPosition(angle2);

    this->_controller.moveServos(this->_servos, 2, moveTimeMs);
}

uint16_t ServoControl::angleToPosition(float angleDeg) {
    if (angleDeg < 0.0f) angleDeg = 0.0f;
    if (angleDeg > 240.0f) angleDeg = 240.0f;

    return static_cast<uint16_t>((angleDeg * (1000.0f / 240.0f)) + 0.5f);
}

void ServoControl::checkAngleSafety(float* angle) const {
    if (*angle < this->lowerAngleLimit) {
        *angle = this->lowerAngleLimit;
    } else if (*angle > this->upperAngleLimit) {
        *angle = this->upperAngleLimit;
    }
}

float deg2rad(float degreeValue) {
    return degreeValue * (PI / 180.0f);
}

float rad2deg(float radValue) {
    return radValue * (180.0f / PI);
}
