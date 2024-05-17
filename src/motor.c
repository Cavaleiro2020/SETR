

#include <stdio.h>
#include <pigpio.h>

int main(){
	
	int pwm_pin = 12;
	
	if(gpioInitialise() < 0) {
		fprintf(stderr, "Failed to initialize pigpio\n");
		return 1;
	}

	gpioSetPWMrange(pwm_pin, 100);
	gpioSetPWMfrequency(pwm_pin, 100);
	
	for(int i = 10; i < 15; i++) {
		gpioPWM(pwm_pin, i);
		time_sleep(1);
	}
	
	for(int i = 10; i > 15; i--){
		gpioPWM(pwm_pin, i);
		time_sleep(1);
	}
	
	gpioTerminate();
	return 0;
}
