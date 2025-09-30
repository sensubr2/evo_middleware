#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "queue.h"

#ifndef USE_LOCK
#define USE_LOCK
#endif
#ifdef USE_LOCK
#include "ccl.h"
extern ccl_platform_t *gPlatformIf;
static void *lock;
#endif

struct ccl_queue_node {
  void *data;
  struct ccl_queue_node *next;
};

struct ccl_queue {
  struct ccl_queue_node *head;
  struct ccl_queue_node *tail;
  int count;
  int size;
};

int ccl_queue_init(void)
{
#ifdef USE_LOCK
    if (gPlatformIf->mutex_init != NULL) {
        lock = gPlatformIf->mutex_init();
    } else {
        lock = NULL;
    }
    return lock ? 0 : -1;
#else
    return 0;
#endif
}

void ccl_queue_done(void)
{
#ifdef USE_LOCK
    if (lock != NULL) {
        gPlatformIf->mutex_destroy(lock);
    }
    lock = NULL;
#endif
}

ccl_queue_t *ccl_queue_create_size(int size)
{
    ccl_queue_t *queue;

    queue = (ccl_queue_t *) gPlatformIf->mem_alloc(sizeof(ccl_queue_t));
    if (queue == NULL) {
        return NULL;
    }

    queue->count = 0;
    queue->size = size;
    queue->head = queue->tail = NULL;

    return queue;
}

ccl_queue_t *ccl_queue_create(void)
{
    return ccl_queue_create_size(0);
}

void *ccl_dequeue(ccl_queue_t *queue)
{
    struct ccl_queue_node *node;
    void *data;

    if (queue == NULL) {
        return NULL;
    }

    if (queue->head == NULL) {
        return NULL;
    }

#ifdef USE_LOCK
    if (lock != NULL) gPlatformIf->mutex_lock(lock);
#endif

    node = queue->head;
    data = node->data;

    if (queue->head == queue->tail) {
        queue->head = queue->tail = NULL;
	queue->count = 0;
    } else {
        queue->head = queue->head->next;
	queue->count--;
    }

    gPlatformIf->mem_free(node);

#ifdef USE_LOCK
    if (lock != NULL) gPlatformIf->mutex_unlock(lock);
#endif

    return data;
}

void *ccl_enqueue(ccl_queue_t *queue, void *data)
{
    void *pushed = NULL;

    if (queue == NULL) {
        return pushed;
    }

    if (queue->size) {
        if (queue->count >= queue->size) {
	    pushed = ccl_dequeue(queue);
        }
    }

#ifdef USE_LOCK
    if (lock != NULL) gPlatformIf->mutex_lock(lock);
#endif

    struct ccl_queue_node *node = (struct ccl_queue_node *) gPlatformIf->mem_alloc(
							sizeof(struct ccl_queue_node));

    node->data = data;
    node->next = NULL;

    if (queue->head == NULL && queue->tail == NULL) {
        queue->head = queue->tail = node;
    } else {
        queue->tail->next = node;
        queue->tail = node;
    }

    queue->count++;

#ifdef USE_LOCK
    if (lock != NULL) gPlatformIf->mutex_unlock(lock);
#endif

    return pushed;
}

int ccl_queue_size(ccl_queue_t *queue)
{
    if (queue == NULL) {
        return 0;
    }
    return queue->count;
}

void **ccl_queue_flush(ccl_queue_t *queue, int *size)
{
    int i;
    void **ret;
    struct ccl_queue_node *node;

    if (queue == NULL) {
        if (size != NULL) *size = 0;
        return NULL;
    }

    if (queue->count == 0) {
        if (size != NULL) *size = 0;
        return NULL;
    }

#ifdef USE_LOCK
    if (lock != NULL) gPlatformIf->mutex_lock(lock);
#endif

    ret = (void **) gPlatformIf->mem_alloc(sizeof(void *) * (unsigned long) queue->count);
    if (ret == NULL) {
        if (size != NULL) *size = 0;
#ifdef USE_LOCK
        if (lock != NULL) gPlatformIf->mutex_unlock(lock);
#endif
        return NULL;
    }

    i = 0;

    node = queue->head;

    while (node != NULL) {
        struct ccl_queue_node *tmp = node;
	node = node->next;
	ret[i++] = tmp->data;
	gPlatformIf->mem_free(tmp);
    }

    /* should be same as count */
    if (size != NULL) *size = i;

    queue->count = 0;
    queue->head = queue->tail = NULL;

#ifdef USE_LOCK
    if (lock != NULL) gPlatformIf->mutex_unlock(lock);
#endif

    return ret;
}

void ccl_queue_empty(ccl_queue_t *queue)
{
    struct ccl_queue_node *node;

    if (queue == NULL) {
        return;
    }

    if (queue->count == 0) {
        return;
    }

#ifdef USE_LOCK
    if (lock != NULL) gPlatformIf->mutex_lock(lock);
#endif

    node = queue->head;

    while (node != NULL) {
        struct ccl_queue_node *tmp = node;
	node = node->next;
	gPlatformIf->mem_free(tmp);
    }

    queue->count = 0;
    queue->head = queue->tail = NULL;

#ifdef USE_LOCK
    if (lock != NULL) gPlatformIf->mutex_unlock(lock);
#endif
}

void ccl_queue_destroy(ccl_queue_t *queue)
{
    struct ccl_queue_node *node;

    if (queue == NULL) {
        return;
    }

#ifdef USE_LOCK
    if (lock != NULL) gPlatformIf->mutex_lock(lock);
#endif

    node = queue->head;

    while (node != NULL) {
        struct ccl_queue_node *tmp = node;
	node = node->next;
	gPlatformIf->mem_free(tmp);
    }

    if (queue != NULL) {
        gPlatformIf->mem_free(queue);
    }

#ifdef USE_LOCK
    if (lock != NULL) gPlatformIf->mutex_unlock(lock);
#endif
}
