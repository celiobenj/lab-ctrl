#include "touchScreen.h"
#include <math.h>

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
    delayMicroseconds(450);
    int val = analogRead(this->_sensorPin);

    // Restaura alta impedancia e polarizacao do eixo X para o proximo ciclo (sem residuo de 0V)
    pinMode(this->_sensorPin, INPUT);
    digitalWrite(this->_upperLeftPin, HIGH);
    digitalWrite(this->_lowerLeftPin, HIGH);
    digitalWrite(this->_upperRightPin, LOW);
    digitalWrite(this->_lowerRightPin, LOW);
    delayMicroseconds(350);

    return (val > threshold);
}

bool TouchScreen::readAxisBurst(char axis, int& medianOut) {
    if (axis == 'x') {
        digitalWrite(this->_upperLeftPin, HIGH);
        digitalWrite(this->_lowerLeftPin, HIGH);
        digitalWrite(this->_upperRightPin, LOW);
        digitalWrite(this->_lowerRightPin, LOW);
    } else {
        digitalWrite(this->_upperLeftPin, HIGH);
        digitalWrite(this->_lowerLeftPin, LOW);
        digitalWrite(this->_upperRightPin, HIGH);
        digitalWrite(this->_lowerRightPin, LOW);
    }

    delay(this->_interval);

    // Descarta 2 conversoes iniciais para estabilizar o capacitor sample-and-hold do SAR ADC
    (void)analogRead(this->_sensorPin);
    (void)analogRead(this->_sensorPin);

    // Coleta rajada rapida de 5 amostras (~0.45 ms)
    int s[5];
    for (int i = 0; i < 5; i++) {
        if (i > 0) delayMicroseconds(90);
        s[i] = analogRead(this->_sensorPin);
    }

    // Ordena as 5 amostras (insertion sort)
    for (int i = 1; i < 5; i++) {
        int key = s[i];
        int j   = i - 1;
        while (j >= 0 && s[j] > key) {
            s[j + 1] = s[j];
            j--;
        }
        s[j + 1] = key;
    }

    medianOut = s[2];

    // Camada 1: verifica faixa eletrica valida e dispersao interquartil (s[3] - s[1]).
    // Quando a esfera perde pressao (alta impedancia), cada chaveamento do ADC descarrega
    // a pelicula ITO e as leituras divergem rapidamente entre si.
    bool inRange = (medianOut >= 200 && medianOut <= 3900);
    bool stable  = ((s[3] - s[1]) <= this->_maxAdSpread);

    return (inRange && stable);
}

screenCoordinates TouchScreen::getCoordinates() {
    int  rawX   = 0;
    int  rawY   = 0;
    bool okX    = this->readAxisBurst('x', rawX);
    bool okY    = this->readAxisBurst('y', rawY);
    bool press  = this->detectTouch(this->_detectThreshold);

    // Contato eletrico bruto (usado tambem pelo assistente de calibracao independente de escala)
    bool rawTouchOk = (press && okX && okY);

    float candXCm = this->_scaleX * (float)rawX + this->_biasX;
    float candYCm = this->_scaleY * (float)rawY + this->_biasY;

    // Camada 2: verifica se a coordenada calibrada esta dentro da area fisica util da mesa
    bool inPhysicalBounds = rawTouchOk
        && (fabsf(candXCm) <= this->_maxAbsXCm)
        && (fabsf(candYCm) <= this->_maxAbsYCm);

    bool reacquired = false;

    // Camada 3: Despiker cinematico sem atraso de fase + coasting suave
    if (inPhysicalBounds) {
        if (!this->_tracking || this->_justRecalibrated) {
            // Pouso inicial da esfera ou mudanca de calibracao ao vivo
            this->_tracking         = true;
            this->_justRecalibrated = false;
            this->_cleanXCm         = candXCm;
            this->_cleanYCm         = candYCm;
            this->_velXStep         = 0.0f;
            this->_velYStep         = 0.0f;
            this->_missingCount     = 0;
            this->_relocCount       = 0;
            reacquired              = true;
        } else {
            // Predicao linear de 1 passo com base na velocidade recente
            float predX = this->_cleanXCm + this->_velXStep;
            float predY = this->_cleanYCm + this->_velYStep;

            float innovX = fabsf(candXCm - predX);
            float innovY = fabsf(candYCm - predY);
            float stepX  = fabsf(candXCm - this->_cleanXCm);
            float stepY  = fabsf(candYCm - this->_cleanYCm);

            bool isKinematicSpike = (innovX > this->_maxInnovCm || innovY > this->_maxInnovCm ||
                                     stepX  > this->_maxStepCm  || stepY  > this->_maxStepCm);

            if (!isKinematicSpike) {
                // Amostra fisica legitima -> atraso ZERO (entrega diretamente a leitura atual!)
                float instVx = candXCm - this->_cleanXCm;
                float instVy = candYCm - this->_cleanYCm;
                this->_velXStep     = 0.5f * this->_velXStep + 0.5f * instVx;
                this->_velYStep     = 0.5f * this->_velYStep + 0.5f * instVy;
                this->_cleanXCm     = candXCm;
                this->_cleanYCm     = candYCm;
                this->_missingCount = 0;
                this->_relocCount   = 0;
            } else {
                // Salto fisicamente impossivel em 35 ms!
                // Testa se a esfera foi reposicionada ou empurrada manualmente (3 amostras consistentes)
                float relocDx = candXCm - this->_relocRefXCm;
                float relocDy = candYCm - this->_relocRefYCm;

                if (this->_relocCount == 0) {
                    this->_relocCount  = 1;
                    this->_relocRefXCm = candXCm;
                    this->_relocRefYCm = candYCm;
                } else if (fabsf(relocDx) <= this->_maxStepCm &&
                           fabsf(relocDy) <= this->_maxStepCm) {
                    this->_relocCount++;
                    this->_relocRefXCm = candXCm;
                    this->_relocRefYCm = candYCm;
                } else {
                    this->_relocCount  = 1;
                    this->_relocRefXCm = candXCm;
                    this->_relocRefYCm = candYCm;
                }

                if (this->_relocCount >= 3) {
                    // Reposicionamento ou empurrao manual confirmado!
                    this->_cleanXCm     = candXCm;
                    this->_cleanYCm     = candYCm;
                    this->_velXStep     = constrain(relocDx, -this->_maxStepCm, this->_maxStepCm);
                    this->_velYStep     = constrain(relocDy, -this->_maxStepCm, this->_maxStepCm);
                    this->_missingCount = 0;
                    this->_relocCount   = 0;
                    reacquired          = true;
                } else {
                    // Spike isolado de mau contato: descarta o spike e faz coasting suave!
                    this->_velXStep *= 0.65f;
                    this->_velYStep *= 0.65f;
                    this->_cleanXCm  = constrain(this->_cleanXCm + this->_velXStep, -this->_maxAbsXCm, this->_maxAbsXCm);
                    this->_cleanYCm  = constrain(this->_cleanYCm + this->_velYStep, -this->_maxAbsYCm, this->_maxAbsYCm);
                }
            }
        }
    } else {
        // Sem contato valido neste ciclo (micro-quique no ar ou esfera retirada da mesa)
        this->_relocCount = 0;
        if (this->_tracking) {
            this->_missingCount++;
            if (this->_missingCount <= this->_maxCoast) {
                // Coasting suave durante micro-perda de contato (< 175 ms)
                this->_velXStep *= 0.65f;
                this->_velYStep *= 0.65f;
                this->_cleanXCm  = constrain(this->_cleanXCm + this->_velXStep, -this->_maxAbsXCm, this->_maxAbsXCm);
                this->_cleanYCm  = constrain(this->_cleanYCm + this->_velYStep, -this->_maxAbsYCm, this->_maxAbsYCm);
            } else {
                // Esfera realmente saiu da mesa
                this->_tracking     = false;
                this->_velXStep     = 0.0f;
                this->_velYStep     = 0.0f;
                this->_missingCount = 0;
            }
        }
    }

    this->_currentScreenCoordinates.x           = (float)rawX;
    this->_currentScreenCoordinates.y           = (float)rawY;
    this->_currentScreenCoordinates.rawTouched  = rawTouchOk;
    this->_currentScreenCoordinates.xCm         = this->_cleanXCm;
    this->_currentScreenCoordinates.yCm         = this->_cleanYCm;
    this->_currentScreenCoordinates.ballPresent = this->_tracking;
    this->_currentScreenCoordinates.reacquired  = reacquired;
    this->_newReading                           = true;

    return this->_currentScreenCoordinates;
}

screenCoordinatesCm TouchScreen::getCoordinatesCm(float xValue, float yValue) {
    this->_currentScreenCoordinatesCm.xCm = this->_scaleX * xValue + this->_biasX;
    this->_currentScreenCoordinatesCm.yCm = this->_scaleY * yValue + this->_biasY;
    return this->_currentScreenCoordinatesCm;
}

void TouchScreen::setCalibration(float scaleX, float biasX, float scaleY, float biasY) {
    this->_scaleX           = scaleX;
    this->_biasX            = biasX;
    this->_scaleY           = scaleY;
    this->_biasY            = biasY;
    this->_justRecalibrated = true;
}

void TouchScreen::setFilterParams(int detectThreshold, int maxAdcSpread, float maxAbsXCm, float maxAbsYCm,
                                  float maxInnovCm, float maxStepCm, uint8_t maxCoastSamples) {
    this->_detectThreshold = detectThreshold;
    this->_maxAdSpread     = maxAdcSpread;
    this->_maxAbsXCm       = maxAbsXCm;
    this->_maxAbsYCm       = maxAbsYCm;
    this->_maxInnovCm      = maxInnovCm;
    this->_maxStepCm       = maxStepCm;
    this->_maxCoast        = maxCoastSamples;
}

void TouchScreen::resetTracking() {
    this->_tracking     = false;
    this->_velXStep     = 0.0f;
    this->_velYStep     = 0.0f;
    this->_missingCount = 0;
    this->_relocCount   = 0;
}

bool TouchScreen::screenUpdated() {
    if (this->_newReading) {
        this->_newReading = false;
        return true;
    }
    return false;
}

void TouchScreen::setSamplingTime(int milliseconds) {
    this->_interval = (milliseconds >> 1) - 1;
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
