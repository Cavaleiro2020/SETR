


#include <stdio.h>
#include <stdlib.h>	
#include <pthread.h> 


void set_sched_fifo(int pri) {
  int ret;
  struct sched_param param; 

  param.sched_priority = pri;   // set priority (higher value => higher priority)

  ret = pthread_setschedparam(pthread_self(), SCHED_FIFO, &param);

  if (ret < 0) { 
    perror("pthread_setschedparam failed to set the SCHED_FIFO priorities"); 
    exit(-1); 
  }
}


void set_sched_rr(int pri) {
  int ret;
  struct sched_param param; 

  param.sched_priority = pri;   // set priority (higher value => higher priority)

  ret = pthread_setschedparam(pthread_self(), SCHED_RR, &param);

  if (ret < 0) { 
    perror("pthread_setschedparam failed to set the SCHED_FIFO priorities"); 
    exit(-1); 
  }
}


