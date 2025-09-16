#include <sys/time.h>
#include <pthread.h>
#include <stdio.h>
#include <malloc.h>
#include "p_sema.h"
#include "linuxdef.h"

p_sema_t* PSemaphoreCreate(int val)
{
	p_sema_t* sem;
	pthread_mutexattr_t attr;
	pthread_condattr_t  wait_attr;

	sem = (p_sema_t*) malloc(sizeof(p_sema_t));
	if(!sem) { return NULL;}

	/* Create mutex */
	pthread_mutexattr_init(&attr);
	if(pthread_mutex_init(&(sem->mutex), &attr) != 0)
	{
		pthread_mutexattr_destroy(&attr);
		free(sem);
		return NULL;
	}

	/* Create conditional variable for waiting */
	pthread_condattr_init(&wait_attr);
	if(pthread_cond_init(&(sem->wait), &wait_attr) != 0)
	{
		pthread_mutexattr_destroy(&attr);
		pthread_condattr_destroy(&wait_attr);
		free(sem);
		return NULL;
	}

	/* Set semaphore value */
	sem->semval = val;

	/* Clean up */
	pthread_mutexattr_destroy(&attr);
	pthread_condattr_destroy(&wait_attr);

	return sem;
}


int PSemaphoreDestroy(p_sema_t* sem)
{
	if(!sem) { return 0; }

	pthread_mutex_destroy(&(sem->mutex));
	pthread_cond_destroy(&(sem->wait));
	free(sem);
	return 0;
}

void PSemaphoreRequest(p_sema_t* sem)
{
	int out = 0;
	if(!sem) { return; }

	pthread_mutex_lock(&(sem->mutex));
	do {
		if(sem->semval > 0)
		{
			sem->semval--;
			out = 1;
		}
		else
		{
                    struct timeval now;
                    struct timespec timeout;
		    struct timezone tz;
		    int retcode;
		    tz.tz_minuteswest = 0;
		    gettimeofday(&now, &tz);
		    timeout.tv_sec = now.tv_sec + 1;
/*		    timeout.tv_nsec = now.tv_usec * 1000;*/
  			/* Wait for semaphore available */
			retcode = pthread_cond_timedwait(&(sem->wait), &(sem->mutex), &timeout);
/*			pthread_cond_wait(&(sem->wait), &(sem->mutex));*/
			if (retcode) {
			  ErrorOut("!!!!! PSemaphoreRequest: timeout !!!!!");
			}
 		}
	} while(!out);
	pthread_mutex_unlock(&(sem->mutex));
}

void PSemaphoreRelease(p_sema_t* sem)
{
  int ret;
	if(!sem) { return; }

	pthread_mutex_lock(&(sem->mutex));
	sem->semval++;
	ret = pthread_cond_signal(&(sem->wait)); /* Wake up one waiting thread */
	if (ret) {
	  printf("\n !!!!!PSemaphoreRelease: pthread_cond_signal error !!!!!");
	}
	
	pthread_mutex_unlock(&(sem->mutex));
}

