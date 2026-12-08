#include "kalmanFilter.h"

KalmanFilter::KalmanFilter() {}

KalmanFilter::KalmanFilter(Matrix<systemOrder, systemOrder> A,
                           Matrix<systemOrder, 1> B,
                           Matrix<1, systemOrder> C,
                           float qValue1,
                           float qValue2,
                           float rValue) {
    this->configure(A, B, C, qValue1, qValue2, rValue, 0.0f);
}

KalmanFilter::~KalmanFilter() {}

void KalmanFilter::configure(Matrix<systemOrder, systemOrder> A,
                             Matrix<systemOrder, 1> B,
                             Matrix<1, systemOrder> C,
                             float qValue1,
                             float qValue2,
                             float rValue,
                             float initialPos) {
    this->A = A;
    this->B = B;
    this->C = C;
    this->Q = {
        qValue1, 0.0f,
        0.0f, qValue2
    };
    this->R = {rValue};

    this->x_hat    = {initialPos, 0.0f};
    this->x_priori = {initialPos, 0.0f};
    this->P_hat    = {0.0f, 0.0f, 0.0f, 0.0f};

    // Pre-converge a matriz de covariancia P_hat para o regime estacionario de Riccati (~60 iteracoes = <0.1 ms),
    // reproduzindo exatamente o estado do filtro ja aquecido na versao standalone ball-on-plate-serial.
    for (int i = 0; i < 80; i++) {
        this->P_priori = this->A * this->P_hat * ~this->A + this->U * this->Q * ~this->U;
        this->K_kalman = this->P_priori * ~this->C * Inverse(this->C * this->P_priori * ~this->C + this->R);
        this->P_hat    = this->P_priori - this->K_kalman * this->C * this->P_priori;
    }
}

Matrix<KalmanFilter::systemOrder, 1> KalmanFilter::update(float input, float output) {
    this->x_priori = this->A * this->x_hat + this->B * input;
    this->P_priori = this->A * this->P_hat * ~this->A + this->U * this->Q * ~this->U;

    this->K_kalman = this->P_priori * ~this->C * Inverse(this->C * this->P_priori * ~this->C + this->R);

    this->x_hat = this->x_priori + this->K_kalman * (output - (this->C * this->x_priori)(0, 0));
    this->P_hat = this->P_priori - this->K_kalman * this->C * this->P_priori;

    return this->x_hat;
}
