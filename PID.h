#ifndef CELULAR_H
#define CELULAR_H

// PID controller class
class PIDController {
public:
    PIDController(double kp, double ki, double kd, double dt)
        : Kp(kp), Ki(ki), Kd(kd), dt(dt), prevErrorX(0.0), prevErrorY(0.0), integralX(0.0), integralY(0.0);

    void compute(double targetX, double targetY, double currentX, double currentY, double &outputX, double &outputY);
private:
    double Kp, Ki, Kd, dt;
    double prevErrorX, prevErrorY;
    double integralX, integralY;
};

#endif