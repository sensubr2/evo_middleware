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
static void *lock = NULL;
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

static void queue_mutex_lock(void *mutex) {
#ifdef USE_LOCK
    if (mutex != NULL && gPlatformIf->mutex_lock != NULL) {
        gPlatformIf->mutex_lock(mutex);
    }
#endif
}

static void queue_mutex_unlock(void *mutex) {
#ifdef USE_LOCK
    if (mutex != NULL && gPlatformIf->mutex_unlock != NULL) {
        gPlatformIf->mutex_unlock(mutex);
    }
#endif
}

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
    if (lock != NULL && gPlatformIf->mutex_destroy != NULL) {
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

    queue_mutex_lock(lock);

    if (queue == NULL || queue->head == NULL) {
        queue_mutex_unlock(lock);
        return NULL;
    }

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

    queue_mutex_unlock(lock);
    return data;
}

void *ccl_queue_get(ccl_queue_t *queue)
{
    struct ccl_queue_node *node;
    void *data;

    queue_mutex_lock(lock);

    if (queue == NULL || queue->head == NULL) {
        queue_mutex_unlock(lock);
        return NULL;
    }

    node = queue->head;
    data = node->data;

    queue_mutex_unlock(lock);
    return data;
}

void *ccl_enqueue(ccl_queue_t *queue, void *data)
{
    void *pushed = NULL;

    queue_mutex_lock(lock);

    if (queue != NULL && queue->size) {
        if (queue->count >= queue->size) {
            queue_mutex_unlock(lock);
            pushed = ccl_dequeue(queue);

            queue_mutex_lock(lock);
        }
    }

    /* Keeping this check after Dequeue to ensure null check is present after */
    /* lock is acquired                                                       */
    if (queue == NULL) {
        queue_mutex_unlock(lock);
        return pushed;
    }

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

    queue_mutex_unlock(lock);
    return pushed;
}

int ccl_queue_size(ccl_queue_t *queue)
{
    int count = 0;

    queue_mutex_lock(lock);

    if (queue != NULL) {
        count = queue->count;
    }

    queue_mutex_unlock(lock);
    return count;
}

void **ccl_queue_flush(ccl_queue_t *queue, int *size)
{
    int i;
    void **ret;
    struct ccl_queue_node *node;

    queue_mutex_lock(lock);

    if (queue == NULL || queue->count == 0) {
        if (size != NULL) *size = 0;

        queue_mutex_unlock(lock);
        return NULL;
    }

    ret = (void **) gPlatformIf->mem_alloc(sizeof(void *) * (unsigned long) queue->count);
    if (ret == NULL) {
        if (size != NULL) *size = 0;

        queue_mutex_unlock(lock);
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

    queue_mutex_unlock(lock);
    return ret;
}

void ccl_queue_empty(ccl_queue_t *queue)
{
    struct ccl_queue_node *node;

    queue_mutex_lock(lock);

    if (queue == NULL || queue->count == 0) {
        queue_mutex_unlock(lock);
        return;
    }

    node = queue->head;

    while (node != NULL) {
        struct ccl_queue_node *tmp = node;
	node = node->next;
	gPlatformIf->mem_free(tmp);
    }

    queue->count = 0;
    queue->head = queue->tail = NULL;

    queue_mutex_unlock(lock);
}

void **ccl_queue_get_all(ccl_queue_t *queue, int *size)
{
    int i;
    void **ret;
    struct ccl_queue_node *node;

    queue_mutex_lock(lock);

    if (queue == NULL || queue->count == 0) {
        if (size != NULL) *size = 0;

        queue_mutex_unlock(lock);
        return NULL;
    }

    ret = (void **) gPlatformIf->mem_alloc(sizeof(void *) * (unsigned long) queue->count);
    if (ret == NULL) {
        if (size != NULL) *size = 0;

        queue_mutex_unlock(lock);
        return NULL;
    }

    i = 0;

    node = queue->head;

    while (node != NULL) {
        struct ccl_queue_node *tmp = node;
	    node = node->next;
	    ret[i++] = tmp->data;
    }

    /* should be same as count */
    if (size != NULL) *size = i;

    queue_mutex_unlock(lock);
    return ret;
}

void ccl_queue_destroy(ccl_queue_t *queue)
{
    struct ccl_queue_node *node;

    queue_mutex_lock(lock);

    if (queue == NULL) {
        queue_mutex_unlock(lock);
        return;
    }

    node = queue->head;

    while (node != NULL) {
        struct ccl_queue_node *tmp = node;
	node = node->next;
	gPlatformIf->mem_free(tmp);
    }

    /* queue NULL check is already done */
    gPlatformIf->mem_free(queue);

    queue_mutex_unlock(lock);
}
