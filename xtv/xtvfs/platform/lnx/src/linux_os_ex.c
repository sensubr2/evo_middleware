#include "linuxdef.h"
#include "xporting.h"
#include "p_sema.h"
#include "p_msg.h"

#include <unistd.h>
#include <time.h>
#include <malloc.h>
#include <pthread.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/sem.h>
#include <sys/times.h>
#include <sys/time.h>
#include <string.h>
#include <pthread.h>
#include "p_sema.h"
#include "linuxdef.h"

static int PSemaphoreRequestTimeout(p_sema_t* sem, unsigned long timeoutTicks)
{
	int ret = NDS_OS_STATUS_OK;
	if(!sem) return X_NDS_OS_STATUS_FAIL;

	pthread_mutex_lock(&(sem->mutex));
	if(sem->semval > 0)
	{
		sem->semval--;
	}
	else
	{
        struct timeval now;
        struct timespec timeout;
	    struct timezone tz;
	    int retcode;
	    tz.tz_minuteswest = 0;
	    gettimeofday(&now, &tz);
	    timeout.tv_sec = now.tv_sec + timeoutTicks / X_NDS_OS_Time_Tick_Per_Sec();
			/* Wait for semaphore available */
		retcode = pthread_cond_timedwait(&(sem->wait), &(sem->mutex), &timeout);
		if (retcode) {
		  ret = XTVFS_STATUS_TIMEOUT;
		}
	}
	pthread_mutex_unlock(&(sem->mutex));
	return ret;
}



/**************************************************
 * Stops task execution until semaphore is released or timeout expire. 
 On exit semaphore is locked.
 **************************************************
 * Parameters: 
 	sem_handle - in - handle of semaphore
 	timeout	    - in - max count of ticks to wait for semaphore 
 **************************************************
 *  Return values:
 *  NDS_OS_STATUS_OK    - on success.
 *  NDS_OS_STATUS_FAIL  - if semaphore handle is invalid.
 *  XTVFS_STATUS_TIMEOUT - timeout expaired before the semaphore release
 */
int X_NDS_OS_RequestSemaphoreWithTimeout (void *sem_handle, unsigned long timeout)
{
	return PSemaphoreRequest((p_sema_t*)sem_handle, timeout);
}


