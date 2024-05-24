#include "PID.h";

void PIDController:: compute(double targetX, double targetY, double currentX, double currentY, double &outputX, double &outputY){
    // Calculate error
    double errorX = targetX - currentX;
    double errorY = targetY - currentY;

    // Proportional term
    double proportionalX = Kp * errorX;
    double proportionalY = Kp * errorY;

    // Integral term
    integralX += errorX * dt;
    integralY += errorY * dt;
    double integralTermX = Ki * integralX;
    double integralTermY = Ki * integralY;

    // Derivative term
    double derivativeX = (errorX - prevErrorX) / dt;
    double derivativeY = (errorY - prevErrorY) / dt;
    double derivativeTermX = Kd * derivativeX;
    double derivativeTermY = Kd * derivativeY;

    // Calculate final output
    outputX = proportionalX + integralTermX + derivativeTermX;
    outputY = proportionalY + integralTermY + derivativeTermY;

    // Save error for next iteration
    prevErrorX = errorX;
    prevErrorY = errorY;
}
