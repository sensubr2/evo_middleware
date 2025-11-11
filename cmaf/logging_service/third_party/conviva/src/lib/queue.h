#ifndef CCLQUEUE_H
#define CCLQUEUE_H

/**
 * Forward declaration for Queue.
 */
typedef struct ccl_queue ccl_queue_t;

/**
 * Creates a Queue object.  By default, the size of the Queue object grows.
 * @return a new Queue object.
 */
extern ccl_queue_t *ccl_queue_create(void);

/**
 * Creates a Queue with the specified size.  If fix_size is true, the
 * size of the Queue will not grow, the oldest item will be replaced
 * with a new one.
 * @param maxsize maximum size of the Queue
 * @return a new Queue object.
 */
extern ccl_queue_t *ccl_queue_create_size(int maxsize);

/**
 * Destroys the Queue.
 * @param queue the Queue object
 */
extern void ccl_queue_destroy(ccl_queue_t *queue);

/**
 * Enqueues an item to the Queue.
 * @param queue the Queue object
 * @param data a new data
 */
extern void* ccl_enqueue(ccl_queue_t *queue, void *data);

/**
 * Dequeues from the queue.
 * @param queue the Queue object
 */
extern void *ccl_dequeue(ccl_queue_t *queue);

/**
 * Gets front item from the queue.
 * @param queue the Queue object
 */
extern void *ccl_queue_get(ccl_queue_t *queue);

/**
 * Get all the elements from the Queue.
 * @param queue the Queue object
 * @param size a pointer to the size of the returned array
 * @return an array of void pointers which contain the items in the Queue
 */
extern void **ccl_queue_get_all(ccl_queue_t *queue, int *size);

/**
 * Returns the size of the Queue.
 * @param queue the Queue object
 */
extern int ccl_queue_size(ccl_queue_t *queue);

/**
 * Flushes the Queue to get the all items.  The returned array must be freed.
 * @param queue the Queue object
 * @param size a pointer to the size of the returned array
 * @return an array of void pointers which contain the items in the Queue
 */
extern void **ccl_queue_flush(ccl_queue_t *queue, int *size);

/**
 * Resets the Queue.   Note that the memory of the items will not be freed.
 * @param queue the Queue object
 */
extern void ccl_queue_empty(ccl_queue_t *queue);

/**
 * Initialized the ccl queue.
 */
extern int ccl_queue_init(void);

/**
 * Cleans up the ccl queue.
 */
extern void ccl_queue_done(void);

#endif /* CCLQUEUE_H */
