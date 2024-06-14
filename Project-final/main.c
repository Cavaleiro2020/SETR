#define _GNU_SOURCE 
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <Python.h>
#include <wiringPi.h>
#include <time.h>
#include <termios.h>
#include <math.h>
#include <fcntl.h>
#include <SDL2/SDL.h>

#include "sched_priority.c"
#include "entity.c"
#include "PID.c" 

#define THREAD_COUNT 6

#define MOTION_DISABLED 0
#define MOTION_TRIANGLE 1
#define MOTION_SQUARE 2
#define MOTION_STOP 3
#define MOTION_ITERATIONS 2000
#define MOTION_RADIUS 150.0

#define MS(x) x*1000
#define SEC_NS 1000000000
#define SEC_NS_D 1000000000.0
#define PI 3.14159265

#define PWM_PIN_X 13
#define PWM_PIN_Y 12
#define INITIAL_PWM_VALUE 50

#define KP 0.05
#define KD 0.02
#define KI 0.00

#define BALL_SIZE 50
#define SCREEN_HEIGHT 600
#define SCREEN_WIDTH 600



SDL_Window* window;
SDL_Renderer* renderer;
static volatile int done;
double ix, iy, ax, ay, sx, sy;
int motion_state;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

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

/* ---------------- Task Arguments ---------------- */
typedef struct {
	
}task1_arg_t;

typedef struct {
	PyObject *pyObject;
} task2_arg_t;

typedef struct {
	PIDController *controller;
} task3_arg_t;

typedef struct {
	
} task4_arg_t;

typedef struct {
	int iterations;
	int point;
} task5_arg_t;
/* ---------------- Task 1 (Actuators) ---------------- */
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

	//printf("       PID: normalizedX = %d; normalizedY = %d", x, y);
   
    pwmWrite(PWM_PIN_X, x);
    pwmWrite(PWM_PIN_Y, y);
}
int t1_clean(void *arg) { 
	pwmWrite(PWM_PIN_X, 0);
    pwmWrite(PWM_PIN_Y, 0);
	return 0;
}

/* ---------------- Task 2 (Ball Recognition) ---------------- */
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
	
	if (x < 0 || y < 0) { 
		//printf("Lost Ball Position\n"); 
		}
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

/* ---------------- Task 3 (PID Controller) ---------------- */
int t3_init(void *arg)  {
	task3_arg_t *my_arg = (task3_arg_t *)arg;
	PIDController *controller = (PIDController *) malloc(sizeof(PIDController));
	init_pid(controller, KP, KD, KI, 0.06030);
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

/* ---------------- Task 4 (Command Interpreter) ---------------- */
// Obtain user input without stopping execution
int t4_init(void *arg)  {
	return 0;
}
void t4_run(void *arg)  {
	double x = sx;
	double y = sy;
	int state = motion_state;
	const double max = 500;
	const double min = 100;
	 
	char c = getchar();
	// clean buffer
    fflush(stdin); 
    
    switch (c) {
		case 'w':
			x += 50;
			break;
		case 's':
			x -= 50;
			break;
		case 'a':
			y += 50;
			break;
		case 'd':
			y -= 50;
			break;
		case 'q':
			done = 1;
			break;
		case 'z':
			if (state == MOTION_DISABLED) { state = MOTION_SQUARE; } 
			break;
		case 'x':
			if (state == MOTION_DISABLED) { state = MOTION_TRIANGLE; }
			break;
		case 'r':
			state = MOTION_STOP;
			x = 300;
			y = 300;
			break;
		default:
			break;
	}
	
	if (x < min) x = min;
	if (x > max) x = max;
	if (y < min) y = min;
	if (y > max) y = max;
	
	pthread_mutex_lock(&mutex);
	motion_state = state;
	sx = x;
    sy = y;
    pthread_mutex_unlock(&mutex);
    
    //printf("SetX = %f; SetY = %f\n", sx, sy);
}
int t4_clean(void *arg) { 
	return 0;
}

/* ---------------- Task 5 (Ball Motion) ---------------- */
void reset_motion(void *arg, int *state, double *x, double *y) {
	task5_arg_t *my_arg = (task5_arg_t *)arg;
	
	my_arg->iterations = 0;
	my_arg->point = 0;
	*state = MOTION_DISABLED;
	*x = 300;
	*y = 300;
}
void square_motion(void *arg, double *x, double *y) {
	task5_arg_t *my_arg = (task5_arg_t *)arg;
	
	my_arg->iterations = 0;
	my_arg->point += 1;
	
	if (my_arg->point < 5) {
		double angle = 90.0 * my_arg->point - 45.0;
		double rad = PI * angle / 180.0;
		*x = cos(rad) * MOTION_RADIUS + 300;
		*y = sin(rad) * MOTION_RADIUS + 300;
	}
	
}
void triangle_motion(void *arg, double *x, double *y) {
	task5_arg_t *my_arg = (task5_arg_t *)arg;
	
	my_arg->iterations = 0;
	my_arg->point += 1;
	
	if (my_arg->point < 4) {
		double angle = 120.0 * (my_arg->point - 1);
		double rad = PI * angle / 180.0;
		*x = cos(rad) * MOTION_RADIUS + 300;
		*y = sin(rad) * MOTION_RADIUS + 300;
	}
	
}
int t5_init(void *arg)  {
	task5_arg_t *my_arg = (task5_arg_t *)arg;
	my_arg->iterations = 0;
	my_arg->point = 0;
	return 0;
}
void t5_run(void *arg)  {
	task5_arg_t *my_arg = (task5_arg_t *)arg;
	int state = motion_state;
	double x = sx;
	double y = sy;
	
    switch (state) {
		case (MOTION_STOP):
			reset_motion(my_arg, &state, &x, &y);
			break;
		case (MOTION_SQUARE):
			if (my_arg->point == 5) {
				reset_motion(my_arg, &state, &x, &y);
			} else if ( (my_arg->iterations == 0 && my_arg->point == 0) || (my_arg->iterations > MOTION_ITERATIONS) ) {
				square_motion(my_arg, &x, &y);
			} else {
				my_arg->iterations += 1;
			}
			break;
		case (MOTION_TRIANGLE):
			if (my_arg->point == 4) {
				reset_motion(my_arg, &state, &x, &y);
			} else if ( (my_arg->iterations == 0 && my_arg->point == 0) || (my_arg->iterations > MOTION_ITERATIONS) ) {
				triangle_motion(my_arg, &x, &y);
			} else {
				my_arg->iterations += 1;
			}
			break;
		default:
			break;
	}
	
	pthread_mutex_lock(&mutex);
	motion_state = state;
	sx = x;
    sy = y;
    pthread_mutex_unlock(&mutex);
}
int t5_clean(void *arg) { 
	return 0;
}

/* ---------------- Task 6 (User Interace) ---------------- */
void DrawCircle(SDL_Renderer * renderer, int32_t centreX, int32_t centreY, int32_t radius)
{
   const int32_t diameter = (radius * 2);

   int32_t x = (radius - 1);
   int32_t y = 0;
   int32_t tx = 1;
   int32_t ty = 1;
   int32_t error = (tx - diameter);

   while (x >= y)
   {
      //  Each of the following renders an octant of the circle
      SDL_RenderDrawPoint(renderer, centreX + x, centreY - y);
      SDL_RenderDrawPoint(renderer, centreX + x, centreY + y);
      SDL_RenderDrawPoint(renderer, centreX - x, centreY - y);
      SDL_RenderDrawPoint(renderer, centreX - x, centreY + y);
      SDL_RenderDrawPoint(renderer, centreX + y, centreY - x);
      SDL_RenderDrawPoint(renderer, centreX + y, centreY + x);
      SDL_RenderDrawPoint(renderer, centreX - y, centreY - x);
      SDL_RenderDrawPoint(renderer, centreX - y, centreY + x);

      if (error <= 0)
      {
         ++y;
         error += ty;
         ty += 2;
      }

      if (error > 0)
      {
         --x;
         tx += 2;
         error += (tx - diameter);
      }
   }
}

int t6_init(void *arg)  {
	// Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        printf("SDL could not initialize! SDL_Error: %s\n", SDL_GetError());
        return -1;
    }

    // Create window
    window = SDL_CreateWindow("SDL Ball Example", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, SCREEN_WIDTH, SCREEN_HEIGHT, SDL_WINDOW_SHOWN);
    if (window == NULL) {
        printf("Window could not be created! SDL_Error: %s\n", SDL_GetError());
        return -1;
    }

    // Create renderer
    renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_SOFTWARE);
    if (renderer == NULL) {
        printf("Renderer could not be created! SDL Error: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return -1;
    }
    return 0;
}

void t6_run(void *arg)  {
	// Clear screen
	SDL_SetRenderDrawColor(renderer, 0x00, 0x00, 0x00, 0xFF);
	SDL_RenderClear(renderer);

	// Draw the ball
	SDL_SetRenderDrawColor(renderer, 0x00, 0xFF, 0x00, 0x00);
	DrawCircle(renderer, sx, sy, 30);
	
	SDL_SetRenderDrawColor(renderer, 0x00, 0xFF, 0xFF, 0x00);
	DrawCircle(renderer, ix, iy, BALL_SIZE);

	// Update screen
	SDL_RenderPresent(renderer);

	// Delay to control frame rate
	SDL_Delay(10);
}

int t6_clean(void *arg) {
	SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

/* Utility used to reset timespec struct to prevent tv_nsec overflow */
void reset_time(struct timespec *time) {
	time->tv_nsec -= SEC_NS;
	time->tv_sec  += 1;
}

/* Thread function that will serve as a general wrapper for the different tasks */
void* thread_function(void* arg) { 
	thread_arg_t *my_arg = (thread_arg_t *)arg;
	//struct timespec ref = my_arg->sync;
	//ref.tv_sec += 7;
	struct timespec start = my_arg->sync;
	struct timespec period = my_arg->period; 
	struct timespec delay = my_arg->delay;
	
	// Initialize task parameters
	if (my_arg->priority == 10) { set_sched_fifo(my_arg->priority); }
	else if (my_arg->priority < 10)  { set_sched_rr(my_arg->priority); }
	if ( my_arg->init(my_arg->arg) ) { 
		printf("Could not load function parameters for task %d", my_arg->id);
		return NULL; 
	}
  
	// Initial task delay
	start.tv_sec += delay.tv_sec;
	start.tv_nsec += delay.tv_nsec;
	if (start.tv_nsec >= SEC_NS) { reset_time(&start); }
	clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &start, NULL); 
	struct timespec next_start;
	clock_gettime(CLOCK_MONOTONIC, &next_start);
	
	//int counter = 0;
	//struct timespec mark;
	//double timestamp = 0.0;
	while (!done) {
		/* ------------------ log --------------------*/
		//counter += 1;
		//clock_gettime(CLOCK_MONOTONIC, &mark);
		//timestamp = ( (double) mark.tv_sec + (double) mark.tv_nsec / SEC_NS_D ) - ( (double) ref.tv_sec + (double) ref.tv_nsec / SEC_NS_D );
		
		//printf("SE : %d : %d : %f\n", my_arg->id, counter, timestamp);
		/* ------------------ log --------------------*/
		
		// do work
		my_arg->func(my_arg->arg);
		
		/* ------------------ log --------------------*/
		//clock_gettime(CLOCK_MONOTONIC, &mark);
		//timestamp = ( (double) mark.tv_sec + (double) mark.tv_nsec / SEC_NS_D ) - ( (double) ref.tv_sec + (double) ref.tv_nsec / SEC_NS_D );
		
		//printf("FE : %d : %d : %f\n", my_arg->id, counter, timestamp);
		/* ------------------ log --------------------*/
		
		// Task period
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
	
	// set terminal input to non-blocking
	int flags = fcntl(STDIN_FILENO, F_GETFL, 0);
	fcntl(STDIN_FILENO, F_SETFL, flags | O_NONBLOCK);
	
	// set stdin to non-canonical and NO ECHO
	struct termios oldattr, newattr;
    tcgetattr(STDIN_FILENO, &oldattr);
    newattr = oldattr;
    newattr.c_lflag &= ~(ICANON | ECHO);
    tcsetattr(STDIN_FILENO, TCSANOW, &newattr);

	pthread_attr_t attr; 
	pthread_t tid[THREAD_COUNT];
	
	struct timespec start; 
	clock_gettime(CLOCK_MONOTONIC, &start);
	
	sx = 300;
	sy = 300;
	motion_state = MOTION_DISABLED;
	
	task1_arg_t task1_arg;
	task2_arg_t task2_arg;
	task3_arg_t task3_arg;
	task4_arg_t task4_arg;
	task5_arg_t task5_arg;
	thread_arg_t my_arg[THREAD_COUNT] = {
		{.id = 1, .priority = 10, .sync = start, .delay = {7, MS(0)}, .period = {0, MS(60300)}, .func = t2_run, .init = t2_init, .clean = t2_clean, .arg = &task2_arg},
		{.id = 2, .priority = 10, .sync = start, .delay = {7, MS(60000)}, .period = {0, MS(60300)}, .func = t3_run, .init = t3_init, .clean = t3_clean, .arg = &task3_arg},
		{.id = 3, .priority = 10, .sync = start, .delay = {7, MS(60150)}, .period = {0, MS(60300)}, .func = t1_run, .init = t1_init, .clean = t1_clean, .arg = &task1_arg},
		{.id = 4, .priority = 5, .sync = start, .delay = {7, MS(12000)}, .period = {0, MS(5000)}, .func = t4_run, .init = t4_init, .clean = t4_clean, .arg = &task4_arg},
		{.id = 5, .priority = 5, .sync = start, .delay = {7, MS(12000)}, .period = {0, MS(2000)}, .func = t5_run, .init = t5_init, .clean = t5_clean, .arg = &task5_arg},
		{.id = 6, .priority = 5, .sync = start, .delay = {7, MS(12000)}, .period = {0, MS(4000)}, .func = t6_run, .init = t6_init, .clean = t6_clean, .arg = NULL}
	};
	
	pthread_attr_init(&attr); /* Initialize attr with default values */ 
	for (int i = 0; i < THREAD_COUNT; i++) {
		pthread_create(&(tid[i]), &attr, thread_function, &(my_arg[i])); /* create thread... */ 
	}
	
	for (int i = 0; i < THREAD_COUNT; i++) 
		pthread_join(tid[i], NULL);
	
	// reset terminal attributes
	fcntl(STDIN_FILENO, F_SETFL, flags);
    tcsetattr(STDIN_FILENO, TCSANOW, &oldattr);
   
    //printf("Ending...\n");

	return 0;
}


