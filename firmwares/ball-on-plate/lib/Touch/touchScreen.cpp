#include "touchScreen.h"

TouchScreen::TouchScreen(int upperLeft, int upperRight, int lowerLeft, int lowerRight, int sensorPin)
    : _upperLeftPin(upperLeft),
      _upperRightPin(upperRight),
      _lowerLeftPin(lowerLeft),
      _lowerRightPin(lowerRight),
      _sensorPin(sensorPin) {
    this->setPins();
}

TouchScreen::~TouchScreen() {}

bool TouchScreen::detectTouch(int threshold) {
    digitalWrite(this->_upperLeftPin, HIGH);
    digitalWrite(this->_upperRightPin, HIGH);
    digitalWrite(this->_lowerLeftPin, HIGH);
    digitalWrite(this->_lowerRightPin, HIGH);

    pinMode(this->_sensorPin, INPUT_PULLDOWN);
    delayMicroseconds(500);
    int val = analogRead(this->_sensorPin);

    // Restaura pino sensor para alta impedancia e polarizacao do eixo X,
    // evitando que carga residual de 0V do pulldown afete a proxima leitura de X.
    pinMode(this->_sensorPin, INPUT);
    digitalWrite(this->_upperLeftPin, HIGH);
    digitalWrite(this->_lowerLeftPin, HIGH);
    digitalWrite(this->_upperRightPin, LOW);
    digitalWrite(this->_lowerRightPin, LOW);
    delayMicroseconds(400);

    return (val > threshold);
}

screenCoordinates TouchScreen::getCoordinates() {
    // Leitura bruta dos eixos X e Y primeiro (com gradiente ja estabilizado),
    // seguida do teste de presenca no final do ciclo.
    int  rawX    = this->readCoordinate('x');
    int  rawY    = this->readCoordinate('y');
    bool touched = this->detectTouch(this->_detectThreshold);

    bool validAdcRange = (rawX >= 150 && rawX <= 3950 && rawY >= 150 && rawY <= 3950);

    this->_currentScreenCoordinates.x       = (float)rawX;
    this->_currentScreenCoordinates.y       = (float)rawY;
    this->_currentScreenCoordinates.touched = (touched && validAdcRange);
    this->_newReading                       = true;

    return this->_currentScreenCoordinates;
}

int TouchScreen::readCoordinate(char axis) {
    if (axis == 'x') {
        digitalWrite(this->_upperLeftPin, HIGH);
        digitalWrite(this->_lowerLeftPin, HIGH);
        digitalWrite(this->_upperRightPin, LOW);
        digitalWrite(this->_lowerRightPin, LOW);
    } else if (axis == 'y') {
        digitalWrite(this->_upperLeftPin, HIGH);
        digitalWrite(this->_lowerLeftPin, LOW);
        digitalWrite(this->_upperRightPin, HIGH);
        digitalWrite(this->_lowerRightPin, LOW);
    }

    delay(this->_interval);

    // Descarta primeira conversao do mux SAR ADC e retorna a leitura bruta real da tela
    (void)analogRead(this->_sensorPin);
    return analogRead(this->_sensorPin);
}

screenCoordinatesCm TouchScreen::getCoordinatesCm(float xValue, float yValue) {
    this->_currentScreenCoordinatesCm.xCm = this->_scaleX * xValue + this->_biasX;
    this->_currentScreenCoordinatesCm.yCm = this->_scaleY * yValue + this->_biasY;
    return this->_currentScreenCoordinatesCm;
}

void TouchScreen::setCalibration(float scaleX, float biasX, float scaleY, float biasY) {
    this->_scaleX = scaleX;
    this->_biasX  = biasX;
    this->_scaleY = scaleY;
    this->_biasY  = biasY;
}

bool TouchScreen::screenUpdated() {
    if (this->_newReading) {
        this->_newReading = false;
        return true;
    }
    return false;
}

void TouchScreen::setSamplingTime(int milliseconds) {
    this->_interval = (milliseconds >> 1) - 1; // 16 ms X + 16 ms Y + ~1 ms detectTouch = ~35 ms
    if (this->_interval < 1) this->_interval = 1;
}

void TouchScreen::setPins() {
    pinMode(this->_upperLeftPin, OUTPUT);
    pinMode(this->_upperRightPin, OUTPUT);
    pinMode(this->_lowerLeftPin, OUTPUT);
    pinMode(this->_lowerRightPin, OUTPUT);
    pinMode(this->_sensorPin, INPUT);

    digitalWrite(this->_upperLeftPin, HIGH);
    digitalWrite(this->_lowerLeftPin, HIGH);
    digitalWrite(this->_upperRightPin, LOW);
    digitalWrite(this->_lowerRightPin, LOW);
}
