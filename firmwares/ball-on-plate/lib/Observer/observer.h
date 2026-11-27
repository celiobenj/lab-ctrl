#ifndef OBSERVER_H
#define OBSERVER_H

#include <BasicLinearAlgebra.h>
using namespace BLA;

class Observer {
private:
    static const int systemOrder = 2;

    Matrix<systemOrder, systemOrder> A;
    Matrix<systemOrder, 1>           B;
    Matrix<1, systemOrder>           C;
    Matrix<systemOrder, 1>           L;
    Matrix<systemOrder, 1>           x_hat = {0.0f, 0.0f};

public:
    Observer();
    Observer(Matrix<systemOrder, systemOrder> A,
             Matrix<systemOrder, 1> B,
             Matrix<1, systemOrder> C,
             Matrix<systemOrder, 1> L);
    ~Observer();

    void configure(Matrix<systemOrder, systemOrder> A,
                   Matrix<systemOrder, 1> B,
                   Matrix<1, systemOrder> C,
                   Matrix<systemOrder, 1> L,
                   float initialPos = 0.0f);
    Matrix<systemOrder, 1> update(float input, float output);
};

#endif
