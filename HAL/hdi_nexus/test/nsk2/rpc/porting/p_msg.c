#include <pthread.h>
#include <malloc.h>
#include <string.h>
#include <stdio.h>
#include "p_msg.h"

p_msq_t* PCreateMessageQueue(unsigned long queue_size, int queue_item_size)
{
	p_msq_t* msq;
	int i, j;
	pthread_mutexattr_t attr;
	pthread_condattr_t  wait_attr;

	if(queue_size == 0) return NULL;
	if(queue_item_size <= 0) return NULL;

	/* Allocate the message queue structure */
	msq = (p_msq_t*) malloc(sizeof(p_msq_t));
	if(!msq)
	{
		return NULL;
	}

	/* Allocate the message queue */
	msq->queue = (char**)malloc(queue_size * sizeof(char*));
	if(!msq->queue)
	{
		perror("PCreateMessageQueue:malloc(queue_size)");
		free(msq);
		return NULL;
	}
	memset(msq->queue, 0, queue_size * sizeof(char*));

	/* Create mutex */
	pthread_mutexattr_init(&attr);
	if(pthread_mutex_init(&(msq->mutex), &attr) != 0)
	{
		pthread_mutexattr_destroy(&attr);
		free(msq);
		return NULL;
	}

	/* Create conditional variable for waiting */
	pthread_condattr_init(&wait_attr);
	if(pthread_cond_init(&(msq->wait), &wait_attr) != 0)
	{
		pthread_mutexattr_destroy(&attr);
		pthread_condattr_destroy(&wait_attr);
		pthread_mutex_destroy(&(msq->mutex));
		free(msq);
		return NULL;
	}

	/* Allocate the queue items */
	for(i = 0; i < queue_size; i++)
	{
		msq->queue[i] = malloc(queue_item_size);
		if(!msq->queue[i])
		{
			perror("PCreateMessageQueue:malloc(queue_item_size)");
			for(j = 0; j < queue_size; j++)
			{
				if(msq->queue[j]) free(msq->queue[j]);
			}
			free(msq);
			return NULL;
		}
	}

	msq->queue_size = queue_size;
	msq->queue_item_size = queue_item_size;

	msq->queue_head  = 0;
	msq->queue_count = 0;

        /* Clean up */
	pthread_mutexattr_destroy(&attr);
	pthread_condattr_destroy(&wait_attr);

	return msq;
}

void PDestroyMessageQueue(p_msq_t* msq)
{
	int i;
	if(!msq) return;

	pthread_mutex_destroy(&(msq->mutex));
	pthread_cond_destroy(&(msq->wait));

	for(i = 0; i < msq->queue_size; i++)
	{
		if(msq->queue[i]) free(msq->queue[i]);
		msq->queue[i] = NULL;
	}
	free(msq->queue);
	msq->queue = NULL;

	free(msq);
}


int PSendMessage(p_msq_t* msq, void* data, unsigned long len)
{
	char* msg_data;
	int index;

	if(!msq) return -1;

	pthread_mutex_lock(&(msq->mutex));

	while(1) {
		if(msq->queue_count < msq->queue_size) {
			/* Add a new entry */
			index = (msq->queue_head + msq->queue_count) %
				msq->queue_size;

			msg_data = msq->queue[index];

			msq->queue_count++;

			memset(msg_data, 0, msq->queue_item_size);
			memcpy(msg_data, data,
					msq->queue_item_size < len ?
					msq->queue_item_size : len);

			/* Signal that there was a entry added */
			pthread_cond_signal(&(msq->wait));

			/* Done */
			break;
		}
		else
		{
			/* Wait for entries available */
#ifdef DEBUG
			fprintf(stderr, "PSendMessage blocked\n");
#endif
			pthread_cond_wait(&(msq->wait), &(msq->mutex));
#ifdef DEBUG
			fprintf(stderr, "PSendMessage awoken\n");
#endif
		}
	};

	pthread_mutex_unlock(&(msq->mutex));

	return 0; /* Success */
}

int PReceiveMessage(p_msq_t* msq, void* data, unsigned long len)
{
	char* msg_data;

	if(!msq) return -1;

	pthread_mutex_lock(&(msq->mutex));

	while(1) {
		if(msq->queue_count > 0) {
			/* Remove the current head of the queue */
			msg_data = msq->queue[msq->queue_head];

			msq->queue_head = (msq->queue_head + 1)%msq->queue_size;
			msq->queue_count--;

			memcpy(data, msg_data,
					msq->queue_item_size < len ?
					msq->queue_item_size : len);

			/* Signal that there was a entry removed */
			pthread_cond_signal(&(msq->wait));

			/* Done */
			break;
		}
		else
		{
			/* Wait for entries available */
#ifdef DEBUG
			fprintf(stderr, "PReceiveMessage blocked\n");
#endif
			pthread_cond_wait(&(msq->wait), &(msq->mutex));
#ifdef DEBUG
			fprintf(stderr, "PReceiveMessage awoken\n");
#endif
		}
	};

	pthread_mutex_unlock(&(msq->mutex));

	return 0; /* Success */
}


int PGetNextMessageBuffer(p_msq_t* msq, void** data, unsigned long *len)
{
	if(!msq) return -1;
	if(!data) return -1;
	
	pthread_mutex_lock(&(msq->mutex));

	while(1) {
		if(msq->queue_count > 0) {
			/* Return the current head of the queue */
			*data = msq->queue[msq->queue_head];
			if(len) *len = msq->queue_item_size;

			/* Done */
			break;
		}
		else
		{
			/* Wait for entries available */
#ifdef DEBUG
			fprintf(stderr, "PGetNextMessageBuffer blocked\n");
#endif
			pthread_cond_wait(&(msq->wait), &(msq->mutex));
#ifdef DEBUG
			fprintf(stderr, "PGetNextMessageBuffer awoken\n");
#endif
		}
	};

	pthread_mutex_unlock(&(msq->mutex));

	return 0; /* Success */
}

int PReleaseMessageBuffer(p_msq_t* msq)
{
	if(!msq) return -1;

	pthread_mutex_lock(&(msq->mutex));

	msq->queue_head = (msq->queue_head + 1)%msq->queue_size;
	msq->queue_count--;

	/* Signal that there was a entry removed */
	pthread_cond_signal(&(msq->wait));

	pthread_mutex_unlock(&(msq->mutex));

	return 0; /* Success */
}

int PGetNewMessageBuffer(p_msq_t* msq, void** data, unsigned long *len)
{
	int index;

	if(!msq) return -1;
	if(!data) return -1;
	
	pthread_mutex_lock(&(msq->mutex));

	while(1) {
		if(msq->queue_count < msq->queue_size) {
			/* Add a new entry */
			index = (msq->queue_head + msq->queue_count) %
				msq->queue_size;

			*data = msq->queue[index];
			if(len) *len = msq->queue_item_size;

			/* Done */
			break;
		}
		else
		{
			/* Wait for entries available */
#ifdef DEBUG
			fprintf(stderr, "PGetNewMessageBuffer blocked\n");
#endif
			pthread_cond_wait(&(msq->wait), &(msq->mutex));
#ifdef DEBUG
			fprintf(stderr, "PGetNewMessageBuffer awoken\n");
#endif
		}
	};

	pthread_mutex_unlock(&(msq->mutex));

	return 0; /* Success */
}

int PCommitMessageBuffer(p_msq_t* msq)
{
	pthread_mutex_lock(&(msq->mutex));

	msq->queue_count++;

	/* Signal that there was a entry added */
	pthread_cond_signal(&(msq->wait));

	pthread_mutex_unlock(&(msq->mutex));

	return 0; /* Success */
}
