#ifndef __P_MSG_H__
#define __P_MSG_H__

#include "p_sema.h"

#ifdef __cplusplus
extern "C" {
#endif

#include <pthread.h>

typedef struct
{
	unsigned long	queue_size;
	int		queue_item_size;

	char**		queue;
	unsigned int	queue_head;
	unsigned int	queue_count;

	pthread_mutex_t	mutex;
	pthread_cond_t	wait;

} p_msq_t;

p_msq_t* PCreateMessageQueue(unsigned long queue_size, int queue_item_size);
void PDestroyMessageQueue(p_msq_t* msq);

int PSendMessage(p_msq_t* msq, void* data, unsigned long len);
int PReceiveMessage(p_msq_t* msq, void* data, unsigned long len);

int PGetNextMessageBuffer(p_msq_t* msq, void** data, unsigned long *len);
int PReleaseMessageBuffer(p_msq_t* msq);

int PGetNewMessageBuffer(p_msq_t* msq, void** data, unsigned long *len);
int PCommitMessageBuffer(p_msq_t* msq);

#ifdef __cplusplus
}
#endif

#endif /* __P_MSG_H__ */
