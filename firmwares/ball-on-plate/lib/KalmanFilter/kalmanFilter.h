#ifndef KALMANFILTER_H
#define KALMANFILTER_H

#include <BasicLinearAlgebra.h>
using namespace BLA;

class KalmanFilter {
private:
    static const int systemOrder = 2;

    Matrix<systemOrder, systemOrder> A;
    Matrix<systemOrder, 1>           B;
    Matrix<1, systemOrder>           C;

    Matrix<systemOrder, systemOrder> P_priori = {0.0f, 0.0f, 0.0f, 0.0f};
    Matrix<systemOrder, systemOrder> P_hat    = {0.0f, 0.0f, 0.0f, 0.0f};

    Matrix<systemOrder, 1> x_hat    = {0.0f, 0.0f};
    Matrix<systemOrder, 1> x_priori = {0.0f, 0.0f};
    Matrix<systemOrder, 1> K_kalman = {0.0f, 0.0f};

    const Matrix<systemOrder, systemOrder> U = {
        1.0f, 0.0f,
        0.0f, 1.0f
    };

    Matrix<systemOrder, systemOrder> Q;
    Matrix<1, 1>                     R;

public:
    KalmanFilter();
    KalmanFilter(Matrix<systemOrder, systemOrder> A,
                 Matrix<systemOrder, 1> B,
                 Matrix<1, systemOrder> C,
                 float qValue1,
                 float qValue2,
                 float rValue);
    ~KalmanFilter();

    void configure(Matrix<systemOrder, systemOrder> A,
                   Matrix<systemOrder, 1> B,
                   Matrix<1, systemOrder> C,
                   float qValue1,
                   float qValue2,
                   float rValue,
                   float initialPos = 0.0f);
    Matrix<systemOrder, 1> update(float input, float output);
};

#endif
