typedef struct {
    double Kp;
    double Ki;
    double Kd;
    double dt;
    double prevErrorX;
    double prevErrorY;
    double integralX;
    double integralY;
} PIDController;

// Função para calcular a saída do controlador PID
void computePID(PIDController *pid, double targetX, double targetY, double currentX, double currentY, double *outputX, double *outputY) {
    // Calcular erro
    double errorX = targetX - currentX;
    double errorY = targetY - currentY;

    // Termo proporcional
    double proportionalX = pid->Kp * errorX;
    double proportionalY = pid->Kp * errorY;

    // Termo integral
    pid->integralX += errorX * pid->dt;
    pid->integralY += errorY * pid->dt;
    double integralTermX = pid->Ki * pid->integralX;
    double integralTermY = pid->Ki * pid->integralY;

    // Termo derivativo
    double derivativeX = (errorX - pid->prevErrorX) / pid->dt;
    double derivativeY = (errorY - pid->prevErrorY) / pid->dt;
    double derivativeTermX = pid->Kd * derivativeX;
    double derivativeTermY = pid->Kd * derivativeY;

    // Calcular saída final
    *outputX = proportionalX + integralTermX + derivativeTermX;
    *outputY = proportionalY + integralTermY + derivativeTermY;

    // Salvar erro para a próxima iteração
    pid->prevErrorX = errorX;
    pid->prevErrorY = errorY;
}