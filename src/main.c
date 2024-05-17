#define _GNU_SOURCE 
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <Python.h>

#include "sched_priority.c"
#include "entity.c"

#define THREAD_COUNT 3
#define MS(x) x*1000
#define SEC_NS 1000000000

static volatile int done;

typedef struct {
	int id;
	int priority;
	struct timespec sync;
	struct timespec delay;
	struct timespec period;
	void (*func)(void *arg);
	int  (*init)(void *arg);
	void *arg;
} thread_arg_t;

typedef struct {
	int a;
}task1_arg_t;

typedef struct {
	PyObject *pyObject;
} task2_arg_t;

int t1_init(void *arg) 
{ 
	task1_arg_t *my_arg = (task1_arg_t *)arg;
	
	// Initialize task struct
	my_arg->a = 1;
	 
	return 0; 
}
void t1_run(void *arg) 
{
	task1_arg_t *my_arg = (task1_arg_t *)arg;
	printf("Number: %d\n", my_arg->a); 	
}


int t2_init(void *arg) 
{
	task2_arg_t *my_arg = (task2_arg_t *)arg;
	
	// Initialize task struct
	my_arg->pyObject = load_entity("Hello");
    if (my_arg->pyObject == NULL) { 
        perror("Error loading Hello Entity\n"); 
        return 1;
    }
	 
	return 0; 
}
void t2_run(void *arg) 
{ 
	task2_arg_t *my_arg = (task2_arg_t *)arg; 
	PyObject_CallMethod(my_arg->pyObject, "func", NULL);
}


int t3_init(void *arg) { return 0; }
void t3_run(void *arg) { done = 1; }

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
  
	start.tv_nsec += delay.tv_nsec;
	if (start.tv_nsec >= SEC_NS) { reset_time(&start); }
	clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &start, NULL); 
  
	struct timespec next_start;
	clock_gettime(CLOCK_MONOTONIC, &next_start);
  
	while (!done) {
		// do work
		my_arg->func(my_arg->arg);
    
		next_start.tv_nsec += period.tv_nsec;
		if (next_start.tv_nsec >= SEC_NS) { reset_time(&next_start); }
		clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &next_start, NULL); 
	} 
  
	return NULL;
}

int main(int argc, char *argv[]) {
	// set processor affinity for the whole process (includes all launched threads)
	cpu_set_t set;
	CPU_ZERO(&set);
	CPU_SET(1, &set); /* run only on core 0 */
	sched_setaffinity(0 /* pid, 0 => this process*/, sizeof(cpu_set_t), &set);

	// Initialize Interpreter
    Py_Initialize();
    
    // Set current directory in python path 
    if ( set_path() ) { return 1; }

	pthread_attr_t attr; 
	pthread_t tid[THREAD_COUNT];
	
	struct timespec start; 
	clock_gettime(CLOCK_MONOTONIC, &start);
	
	task1_arg_t task1_arg;
	task2_arg_t task2_arg;
	thread_arg_t my_arg[THREAD_COUNT] = {
		{.id = 0, .priority = 1, .sync = start, .delay = {0, MS(30000)},  .period = {0, MS(20000)}, .func = t1_run, .init = t1_init, .arg = &task1_arg},
		{.id = 1, .priority = 1, .sync = start, .delay = {0, 0},  .period = {0, MS(50000)}, .func = t2_run, .init = t2_init, .arg = &task2_arg},
		{.id = 2, .priority = 2, .sync = start, .delay = {0, MS(200000)}, .period = {0, 0},         .func = t3_run, .init = t3_init, .arg = NULL}
	};
	
	pthread_attr_init(&attr); /* Initialize attr with default values */ 
	for (int i = 0; i < THREAD_COUNT; i++) {
		pthread_create(&(tid[i]), &attr, thread_function, &(my_arg[i])); /* create thread... */ 
	}
	
	for (int i = 0; i < THREAD_COUNT; i++) 
		pthread_join(tid[i], NULL);

	// Close Interpreter
    if (Py_FinalizeEx() < 0) { return 1; }
    
    printf("Ending...\n");

	return 0;
}


