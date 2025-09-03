#ifndef __P_SEMA_H__
#define __P_SEMA_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <pthread.h>

typedef struct {
	pthread_mutex_t	mutex;
	pthread_cond_t	wait;
	int		semval;
} p_sema_t;

p_sema_t* PSemaphoreCreate(int val);
int PSemaphoreDestroy(p_sema_t* sem);

void PSemaphoreRequest(p_sema_t* sem);
void PSemaphoreRelease(p_sema_t* sem);

#ifdef __cplusplus
}
#endif

#endif /* __P_SEMA_H__ */
