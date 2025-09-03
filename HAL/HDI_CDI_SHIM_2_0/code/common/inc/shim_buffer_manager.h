
/*CQ=>ULive01150354 - Closed caption insertion on VBI v2.76 */
/*CQ=>ULive01272135 - Closed caption data inserted in VBI is corrupted after long run v2.78 */
/*CQ=>ULive01277987 - CC data is displaying with 2-3 sec difference between VBI and HDMI [Intermittent] v2.92 */

#ifndef __SHIM_BUFFER_MANAGER_H__
#define __SHIM_BUFFER_MANAGER_H__

#define SHIM_MAX_FIFO_NAME_LEN  50
#define SHIM_FIFO_NAME  "/fifo/fifo_"

typedef struct shim_buffer_t
{
    struct shim_buffer_t *next;
    struct shim_buffer_t *prev;
}shim_buffer;

typedef struct shim_buffer_mgm_t
{
    shim_buffer  *free_buffers;
    shim_buffer  *allocated_buffers;
    void         *base_address;
    uint32_t     buffer_size;
    uint32_t     nb_buffers; /* Only for debugging purposes */
    OS_EVENT *sem;  /* Semaphore for protecting the buffer variables */
}shim_buffer_mgm;

typedef struct
{
    int32_t read_fd;
    int32_t write_fd;
    char fifo_name[SHIM_MAX_FIFO_NAME_LEN];
    uint32_t **queue_memory;
    uint32_t queue_size;
    uint32_t read_index;  /* index of last read data */
    uint32_t write_index; /* index of last written data */
    uint32_t queue_full;
    OS_EVENT *sem;
}shim_circular_queue;

void shim_clear_queue(shim_circular_queue *queue);
void *shim_get_data_from_queue(shim_circular_queue *queue);
void shim_add_data_to_queue_front(shim_circular_queue *queue, void *data);
void shim_add_data_to_queue(shim_circular_queue *queue, void *data);
shim_circular_queue *shim_create_circular_queue (uint32_t queue_size);
void shim_reset_buffers(shim_buffer_mgm *buffer_manager);
void shim_free_buffer(shim_buffer_mgm *buffer_manager,void *buffer);
void *shim_get_buffer(shim_buffer_mgm *buffer_manager);
shim_buffer_mgm *create_fixed_size_buffers(uint32_t nb_buffers,uint32_t buffer_size);
 int shim_create_fifo( char *filename,int *read_fd, int *write_fd);
uint32_t shim_get_queue_usage(shim_circular_queue *queue);

#endif  /* #ifndef __SHIM_BUFFER_MANAGER_H__ */

