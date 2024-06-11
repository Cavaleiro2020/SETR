#define _GNU_SOURCE 
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <Python.h>
#include <wiringPi.h>
#include <time.h>

#include "sched_priority.c"
#include "entity.c"
#include "PID.c" 

#define THREAD_COUNT 3
#define MS(x) x*1000
#define SEC_NS 1000000000
#define PWM_PIN_X 13
#define PWM_PIN_Y 12
#define INITIAL_PWM_VALUE 50

static volatile int done;

double ix, iy, ax, ay, sx, sy;

typedef struct {
	int id;
	int priority;
	struct timespec sync;
	struct timespec delay;
	struct timespec period;
	void (*func)(void *arg);
	int  (*init)(void *arg);
	int  (*clean)(void *arg);
	void *arg;
} thread_arg_t;

typedef struct {
	PyObject *pyObject;
}task1_arg_t;

typedef struct {
	PyObject *pyObject;
} task2_arg_t;

typedef struct {
	PIDController *controller;
} task3_arg_t;

int t1_init(void *arg) 
{ 
    // Initialize wiringPi and set up the GPIO pin
    if (wiringPiSetupGpio() == -1) {
        printf("wiringPi setup failed\n");
        return 1;
    }
    
    
    pinMode(PWM_PIN_X, PWM_OUTPUT);
    pinMode(PWM_PIN_Y, PWM_OUTPUT);
    
    // Initialize hardware PWM on the specified pin
    pwmSetMode(PWM_MODE_MS);
    pwmSetClock(576);
    pwmSetRange(1000);
    pwmWrite(PWM_PIN_X, INITIAL_PWM_VALUE);
    pwmWrite(PWM_PIN_Y, INITIAL_PWM_VALUE);
	
	return 0; 
}
void t1_run(void *arg) 
{
	const double max = 80;
	const double min = 20;
	
	//double dx =  ((max + min) / 2) + (ax * (max - min));
	//double dy =  ((max + min) / 2) + (ay * (max - min));
	double dx = ((max + min) / 2) + (ax - ay) / 2;
	double dy = ((max + min) / 2) + (ax + ay) / 2;
	int x = (int) dx;
	int y = (int) dy;
	
	if (x < min) x = min;
	if (x > max) x = max;
	if (y < min) y = min;
	if (y > max) y = max;

	printf("       PID: normalizedX = %d; normalizedY = %d", x, y);
   
    pwmWrite(PWM_PIN_X, x);
    pwmWrite(PWM_PIN_Y, y);
}
int t1_clean(void *arg) { 
	pwmWrite(PWM_PIN_X, 0);
    pwmWrite(PWM_PIN_Y, 0);
	return 0;
}


int t2_init(void *arg) 
{
	task2_arg_t *my_arg = (task2_arg_t *)arg;
	

	Py_Initialize();
	// Set current directory in python path 
	if ( set_path() ) { return 1; }
	
	// Initialize task struct
	my_arg->pyObject = load_entity("Camera");
    if (my_arg->pyObject == NULL) { 
        perror("Error loading Camera Entity!\n"); 
        return 1;
    }
	
	return 0; 
}
void t2_run(void *arg) 
{ 
	task2_arg_t *my_arg = (task2_arg_t *)arg;
	PyObject *position = PyObject_CallMethod(my_arg->pyObject, "detect_ball", NULL);
	
	if ( position == NULL || !PyList_Check(position) ) {
		perror("Error: Expecting List!\n");
		return;
	}
	
	if (PyList_Size(position) != 2) {
		perror("Error: Expecting only 2 elements!\n");
		return;
	}
	
	int x = (double) PyLong_AsLong(PyList_GetItem(position, 0));
	int y = (double) PyLong_AsLong(PyList_GetItem(position, 1));
	
	if (x < 0 || y < 0) { }//printf("Lost Ball Position\n"); }
	else { 
		ix = x;
		iy = y;
		//printf("X: %f; Y: %f\n", ix, iy);
	}

}
int t2_clean(void *arg) { 
	if ( Py_FinalizeEx() < 0 ) { return 1; }
	return 0;
}


int t3_init(void *arg)  {
	task3_arg_t *my_arg = (task3_arg_t *)arg;
	PIDController *controller = (PIDController *) malloc(sizeof(PIDController));
	init_pid(controller, 0.05, 0.02, 0.06030);
	my_arg->controller = controller;
	  
	return 0;
}
void t3_run(void *arg)  { 
	task3_arg_t *my_arg = (task3_arg_t *)arg;
	
	computePID(my_arg->controller, sx, sy, ix, iy, &ax, &ay);
}
int t3_clean(void *arg) { 
	task3_arg_t *my_arg = (task3_arg_t *)arg;
	free(my_arg->controller);
	
	return 0;
}

void reset_time(struct timespec *time) {
	time->tv_nsec -= SEC_NS;
	time->tv_sec  += 1;
}

void* thread_function(void* arg) { 
	thread_arg_t *my_arg = (thread_arg_t *)arg;
	struct timespec start = my_arg->sync;
	struct timespec period = my_arg->period; 
	struct timespec delay = my_arg->delay;
	// Initialize task parameters
	set_sched_fifo(my_arg->priority);
	if ( my_arg->init(my_arg->arg) ) { 
		printf("Could not load function parameters for task %d", my_arg->id);
		return NULL; 
	}
  
	start.tv_sec += delay.tv_sec;
	start.tv_nsec += delay.tv_nsec;
	if (start.tv_nsec >= SEC_NS) { reset_time(&start); }
	clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &start, NULL); 
	struct timespec next_start;
	clock_gettime(CLOCK_MONOTONIC, &next_start);
	
	//int counter = 0;
	//double total = 0.0;
	//double max = 0.0;
	//double time_taken;
	
	while (!done) {
		
		//clock_t start, end;		
		//start = clock();
		// do work
		my_arg->func(my_arg->arg);
		//end = clock();
		//time_taken = ((double) (end - start)) / CLOCKS_PER_SEC;
		//total += time_taken;
		//if (time_taken > max) { max = time_taken; }
		//counter++;
		
		//if (counter > 10000) {
		//	printf("Avg Time taken to execute task %d : %f\n", my_arg->id, total/((double) counter));
		//	printf("Max Time taken to execute task %d : %f\n", my_arg->id, max);
		//done = 1;
		//}
    
		next_start.tv_sec += period.tv_sec;
		next_start.tv_nsec += period.tv_nsec;
		if (next_start.tv_nsec >= SEC_NS) { reset_time(&next_start); }
		clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next_start, NULL); 
	}
	
	if ( my_arg->clean(my_arg->arg) ) {
		printf("Could not clean resources for task %d", my_arg->id);
		return NULL;
	}
  
	return NULL;
}

int main(int argc, char *argv[]) {
	// set processor affinity for the whole process (includes all launched threads)
	cpu_set_t set;
	CPU_ZERO(&set);
	CPU_SET(1, &set); /* run only on core 0 */
	sched_setaffinity(0 /* pid, 0 => this process*/, sizeof(cpu_set_t), &set);

	pthread_attr_t attr; 
	pthread_t tid[THREAD_COUNT];
	
	struct timespec start; 
	clock_gettime(CLOCK_MONOTONIC, &start);
	
	sx = 400;
	sy = 400;
	
	
	task1_arg_t task1_arg;
	task2_arg_t task2_arg;
	task3_arg_t task3_arg;
	thread_arg_t my_arg[THREAD_COUNT] = {
		{.id = 1, .priority = 1, .sync = start, .delay = {7, MS(0)}, .period = {0, MS(60300)}, .func = t2_run, .init = t2_init, .clean = t2_clean, .arg = &task2_arg},
		{.id = 2, .priority = 1, .sync = start, .delay = {7, MS(30000)}, .period = {0, MS(30000)}, .func = t3_run, .init = t3_init, .clean = t3_clean, .arg = &task3_arg},
		{.id = 0, .priority = 1, .sync = start, .delay = {7, MS(30150)}, .period = {0, MS(30300)}, .func = t1_run, .init = t1_init, .clean = t1_clean, .arg = &task1_arg}
	};
	
	pthread_attr_init(&attr); /* Initialize attr with default values */ 
	for (int i = 0; i < THREAD_COUNT; i++) {
		pthread_create(&(tid[i]), &attr, thread_function, &(my_arg[i])); /* create thread... */ 
	}
	
	for (int i = 0; i < THREAD_COUNT; i++) 
		pthread_join(tid[i], NULL);

    
    printf("Ending...\n");

	return 0;
}


