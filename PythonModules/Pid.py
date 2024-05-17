from simple_pid import PID

class Pid:
    def __init__(self):
        self.kp = 0.1
        self.ki = 0.01
        self.kd = 0.0
        self.pid_x = PID(self.kp, self.ki, self.kd, setpoint=15)
        self.pid_y = PID(self.kp, self.ki, self.kd, setpoint=15)


    def pid_x(self, error):
        output = self.pid_x(error)
        if output < 5:
            output = 5
        elif output > 24:
            output = 24
        return output
    
    def pid_y(self, error):
        output = self.pid_y(error)
        if output < 5:
            output = 5
        elif output > 24:
            output = 24
        return output

    def pid(self, error):
        output_x = self.pid_x(error)
        output_y = self.pid_y(error)
        return output_x, output_y       
    
    def __del__(self):
        pass
