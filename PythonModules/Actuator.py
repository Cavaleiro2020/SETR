import RPi.GPIO as GPIO

class Actuator:
    def __init__(self):
        GPIO.setmode(GPIO.BOARD)		# set pin numbering system
        GPIO.setup(12, GPIO.OUT)
        GPIO.setup(13, GPIO.OUT)
        self.pwm_x = GPIO.PWM(12, 100)		# create PWM instance with frequency
        self.pwm_x.start(15)
        self.pwm_y = GPIO.PWM(13, 100)		# create PWM instance with frequency
        self.pwm_y.start(15)	
    
    def change_duty_cycle_x(self, pwm_x, pwm_y):
        if pwm_x < 5 or pwm_x > 24:
            print("pwm_x needs to be between 5 and 24")
            return
        else:
            self.pwm_x.ChangeDutyCycle(pwm_x)
        
    def change_duty_cycle_y(self, pwm_x, pwm_y):
        if pwm_y < 5 or pwm_y > 24:
            print("pwm_y needs to be between 5 and 24")
            return
        else:
            self.pwm_y.ChangeDutyCycle(pwm_y)

    def action(self, pwm_x, pwm_y):
        self.change_duty_cycle_x(pwm_x, pwm_y)
        self.change_duty_cycle_y(pwm_x, pwm_y)               
    
    def __del__(self):
        self.pwm_x.stop()
        self.pwm_y.stop()
        GPIO.cleanup()
