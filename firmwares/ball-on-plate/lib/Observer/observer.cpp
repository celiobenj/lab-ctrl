#include "observer.h"

Observer::Observer() {}

Observer::Observer(Matrix<systemOrder, systemOrder> A,
                   Matrix<systemOrder, 1> B,
                   Matrix<1, systemOrder> C,
                   Matrix<systemOrder, 1> L) {
    this->configure(A, B, C, L, 0.0f);
}

Observer::~Observer() {}

void Observer::configure(Matrix<systemOrder, systemOrder> A,
                         Matrix<systemOrder, 1> B,
                         Matrix<1, systemOrder> C,
                         Matrix<systemOrder, 1> L,
                         float initialPos) {
    this->A     = A;
    this->B     = B;
    this->C     = C;
    this->L     = L;
    this->x_hat = {initialPos, 0.0f};
}

Matrix<Observer::systemOrder, 1> Observer::update(float input, float output) {
    this->x_hat = this->A * this->x_hat + this->B * input + this->L * (output - (this->C * this->x_hat)(0, 0));
    return this->x_hat;
}
