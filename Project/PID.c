typedef struct {
    double Kp;
    double Kd;
    double Ki;
    double dt;
    double prevErrorX;
    double prevErrorY;
    double integralX;
    double integralY;
} PIDController;

void init_pid(PIDController *pid, double Kp, double Kd, double Ki, double dt) {
    pid->Kp = Kp;
    pid->Kd = Kd;
    pid->Ki = Ki;
    pid->prevErrorX = 0;
    pid->prevErrorY = 0;
    pid->integralX = 0;
    pid->integralY = 0;
    pid->dt = dt;
}

// Função para calcular a saída do controlador PID
void computePID(PIDController *pid, double targetX, double targetY, double currentX, double currentY, double *outputX, double *outputY) {
    // Calcular erro
    double errorX = targetX - currentX;
    double errorY = targetY - currentY;

    // Termo proporcional
    double proportionalX = pid->Kp * errorX;
    double proportionalY = pid->Kp * errorY;

    // Termo derivativo
    double derivativeX = (errorX - pid->prevErrorX) / pid->dt;
    double derivativeY = (errorY - pid->prevErrorY) / pid->dt;
    double derivativeTermX = pid->Kd * derivativeX;
    double derivativeTermY = pid->Kd * derivativeY;
    
    // Termo integral
    pid->integralX =+ errorX * pid->dt;
    pid->integralY =+ errorY * pid->dt;
    double integralTermX = pid->Ki * pid->integralX;
    double integralTermY = pid->Ki * pid->integralY;


    // Calcular saída final
    *outputX = proportionalX + derivativeTermX + integralTermX;
    *outputY = proportionalY + derivativeTermY + integralTermY;

    // Salvar erro para a próxima iteração
    pid->prevErrorX = errorX;
    pid->prevErrorY = errorY;
    
    //if (abs(errorX) < 20){
    //    *outputX = 0.0;
    //}
    //if (abs(errorY) < 20){
    //    *outputY = 0.0;
    //}
    
    //printf("\nPID: errorx = %f; errory = %f; outputx = %f ; outputy = %f", errorX, errorY, *outputX, *outputY);
}
