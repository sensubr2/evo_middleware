/*
Copyright (c) NDS Limited 2011

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.

File :          ipctl_queue.c
Description :

*/

#include "shared_priv.h"
#include <string.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <stdio.h>
#include <errno.h>
#include <time.h>

#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "ipc_tl_common.h"

#ifdef ENABLE_ANDROID_SUPPORT
#include "ashmem_wrapper.h"
#endif

extern SYSTEMUTIL_CTX_Context f_ipctlCtx;

#define IPC_TL_QUEUE_BYTES_AVAILABLE(q) ((q)->queue_size - (q)->queue_used)
#define IPC_TL_QUEUE_SMALLEST_FRAGMENT(size) ((size < SMALLEST_FRAGMENT) ? size : SMALLEST_FRAGMENT)

#define IPC_TL_FLUSH_MSG_TIMEOUT                 (1000U)  /**< Maximum message timeout in pool threads - 5 Seconds */


/* Local function prototypes */
static bool IPC_TL_QUEUE_MatchClient(queue_struct_t * queue, uint8_t * buffer, uint8_t requiredId);
static SYSTEM_STATUS IPC_TL_QUEUE_ReadFragment(bool first, message_struct_t * msg_struct, uint8_t ** msg, local_queue_t * queue, uint16_t count);
static void IPC_TL_QUEUE_ReadData(uint8_t * data, uint16_t size, local_queue_t * queue, bool discard);
static uint16_t IPC_TL_QUEUE_WriteData(uint8_t * data, uint16_t dataSize, local_queue_t * queue);
static void IPC_TL_QUEUE_SetTimeout(struct timespec * timeoutStruct, uint32_t timeout);

static SYSTEM_STATUS IPC_THR_MutexLock(pthread_mutex_t *mutex);
static SYSTEM_STATUS IPC_THR_MutexUnlock(pthread_mutex_t *mutex);

/**
 * @brief Lock a mutex object.
 */
static SYSTEM_STATUS IPC_THR_MutexLock(pthread_mutex_t *mutex)
{
    SYSTEM_STATUS l_status = IPC_TL_STATUS_FAIL;

    IPC_TL_LOG_DECLARE("IPC_THR_MutexLock");

    if (NULL == mutex)
    {
        IPC_TL_LOG_ERROR(("NULL pointer passed for mutex"));
    }
    else if (pthread_mutex_lock(mutex) != 0)
    {
        IPC_TL_LOG_ERROR(("Unable to lock the mutex. errno %d", errno));
    }
    else
    {
        l_status = IPC_TL_STATUS_OK;
    }
    return l_status;
}


/**
 * @brief Unlock a mutex object.
 */
static SYSTEM_STATUS IPC_THR_MutexUnlock(pthread_mutex_t *mutex)
{
    SYSTEM_STATUS l_status = IPC_TL_STATUS_FAIL;

    IPC_TL_LOG_DECLARE("IPC_THR_MutexUnlock");

    if (NULL == mutex)
    {
        IPC_TL_LOG_ERROR(("NULL pointer passed for mutex"));
    }
    else if (pthread_mutex_unlock(mutex) != 0)
    {
        IPC_TL_LOG_ERROR(("Unable to unlock the mutex. errno %d", errno));
    }
    else
    {
        l_status = IPC_TL_STATUS_OK;
    }

    return l_status;
}

queue_struct_t * IPC_TL_QUEUE_Create(const char * name, uint16_t size)
{
    queue_struct_t *queue = NULL;
    int fd = -1;
    bool l_success = false;
#ifndef ENABLE_ANDROID_SUPPORT
    mode_t l_mode = (mode_t)((uint32_t)S_IRUSR | (uint32_t)S_IWUSR | (uint32_t)S_IXUSR |
                    (uint32_t)S_IRGRP | (uint32_t)S_IWGRP | (uint32_t)S_IXGRP |
                    (uint32_t)S_IROTH | (uint32_t)S_IWOTH | (uint32_t)S_IXOTH);

    mode_t old_umask = umask(0);
#endif

    IPC_TL_LOG_FN_ENTRY("IPC_TL_QUEUE_Create");
    IPC_TL_LOG_PARAMS(("Queue Name: %s", name));

#ifdef ENABLE_ANDROID_SUPPORT
    /* First remove the shared memory object if it already exists */
    android_shm_unlink((const char*)name, true);

    fd = android_shm_open((const char*)name, sizeof(queue_struct_t) + size, true);
#else
    /* First remove the shared memory object if it already exists */
    (void)shm_unlink(name);

    /* Now create a new shared memory object */
    fd = shm_open(name, (int)((uint32_t)O_RDWR | (uint32_t)O_CREAT), l_mode);

    // restore old
    umask(old_umask);
#endif

    if(fd == -1)
    {
#ifdef ENABLE_ANDROID_SUPPORT
        IPC_TL_LOG_ERROR(("Failed to open shared memory object %s", name));
#else
        IPC_TL_LOG_ERROR(("Failed to open shared memory object %s errno:- %d", name, errno));
#endif
    }
    else
    {
#ifndef ENABLE_ANDROID_SUPPORT
        if (0 != ftruncate(fd, (off_t)sizeof(queue_struct_t) + (off_t)size))
        {
            IPC_TL_LOG_ERROR(("Failed to set shared memory size to %u", (sizeof(queue_struct_t) + size)));
        }
        else
#endif
        {
            queue = (queue_struct_t *)mmap(0, sizeof(queue_struct_t) + (size_t)size, (int)((uint32_t)PROT_READ | (uint32_t)PROT_WRITE), MAP_SHARED, fd, 0);

            if(queue == MAP_FAILED)
            {
                IPC_TL_LOG_ERROR(("Failed to mmap shared memory object fd: %i size %u", fd, (sizeof(queue_struct_t) + size)));
            }
            else
            {
                SYSTEMUTIL_THR_CondAttr_t c_attr;
                SYSTEMUTIL_THR_MutexAttr_t m_attr;

                if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexAttrInit(&m_attr)))
                {
                    IPC_TL_LOG_ERROR(("Failed to initialise SYSTEMUTIL_THR_MutexAttr_t"));
                }
                else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexAttrSetPShared(&m_attr,
                                                                                 SYSTEMUTIL_THR_PROCESS_SHARED)))
                {
                    IPC_TL_LOG_ERROR(("Failed to set SYSTEMUTIL_THR_PROCESS_SHARED"));
                }
                else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexInit(&queue->mtx,
                                                                       &m_attr,
                                                                       f_ipctlCtx)))
                {
                    IPC_TL_LOG_ERROR(("Failed to initialise queue mutex"));
                }
                else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexAttrDestroy(&m_attr)))
                {
                    IPC_TL_LOG_ERROR(("Failed to destroy SYSTEMUTIL_THR_MutexAttr_t"));
                }
                else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_CondAttrInit(&c_attr)))
                {
                    IPC_TL_LOG_ERROR(("Failed to initialise SYSTEMUTIL_THR_CondAttr_t"));
                }
                else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_CondAttrSetPShared(&c_attr,
                                                                                 SYSTEMUTIL_THR_PROCESS_SHARED)))
                {
                    IPC_TL_LOG_ERROR(("Failed to set SYSTEMUTIL_THR_PROCESS_SHARED"));
                }
                else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_CondInit(&queue->signal,
                                                                      &c_attr)))
                {
                    IPC_TL_LOG_ERROR(("Failed to initialise queue condition variable"));
                }
                else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_CondAttrDestroy(&c_attr)))
                {
                    IPC_TL_LOG_ERROR(("Failed to destroy SYSTEMUTIL_THR_CondAttr_t"));
                }
                else
                {
                    queue->next_client_id = 1U;
                    queue->start_offset = 0U;
                    queue->end_offset = 0U;
                    queue->queue_used = 0U;
                    queue->send_in_progress = false;
                    queue->queue_size = size;
                    l_success = true;
                    IPC_TL_LOG_INFO(("IPCTL Queue for %s created successfully", name));
                }
            }
        }
    }

    if (false == l_success)
    {
        if (NULL != queue)
        {
            (void)munmap(queue, sizeof(queue_struct_t) + size);
            queue = NULL;
        }

#ifdef ENABLE_ANDROID_SUPPORT
        android_shm_unlink((const char*)name, true);
#else
        (void)shm_unlink(name);
#endif
    }

#ifndef ENABLE_ANDROID_SUPPORT
    /* Close the file descriptor as it is no longer needed */
    if (-1 != fd)
    {
        close(fd);
    }
#endif

    IPC_TL_LOG_FN_EXIT(((true == l_success) ? IPC_TL_STATUS_OK : IPC_TL_STATUS_FAIL));
    return queue;
}

queue_struct_t *IPC_TL_QUEUE_Open(const char *name)
{
    queue_struct_t *queue = NULL;
    int fd = -1;
#ifndef ENABLE_ANDROID_SUPPORT
    mode_t l_mode = (mode_t)((uint32_t)S_IRUSR | (uint32_t)S_IWUSR | (uint32_t)S_IXUSR |
                    (uint32_t)S_IRGRP | (uint32_t)S_IWGRP | (uint32_t)S_IXGRP |
                    (uint32_t)S_IROTH | (uint32_t)S_IWOTH | (uint32_t)S_IXOTH);
#endif

    IPC_TL_LOG_FN_ENTRY("IPC_TL_QUEUE_Open");

    /* Open only - do not create as the server will only unlink it on startup */
#ifdef ENABLE_ANDROID_SUPPORT
    fd = android_shm_open((const char*)name, 0, false);
#else
    fd = shm_open(name, O_RDWR, l_mode);
#endif
    if(fd == -1)
    {
#ifdef ENABLE_ANDROID_SUPPORT
        IPC_TL_LOG_ERROR(("Failed to open shared memory object: %s", name));
#else
        IPC_TL_LOG_ERROR(("Failed to open shared memory object: %s errno: %d", name, errno));
#endif
    }
    else
    {
        /* Read queue size from the queue and then mmap again - how else to get size that only server knows? */
        queue = (queue_struct_t *)mmap(0, sizeof(queue_struct_t), (int)((uint32_t)PROT_READ | (uint32_t)PROT_WRITE), MAP_SHARED, fd, 0);
        if(queue == NULL)
        {
            IPC_TL_LOG_ERROR(("Failed to mmap shared memory object: %s errno: %d", name, errno));
        }
        else
        {
            uint16_t l_size = queue->queue_size;

            /* munmap the current mapping then mmap the full queue size */
            (void)munmap((void *)queue, sizeof(queue_struct_t));
            queue = NULL;
            queue = (queue_struct_t *)mmap(0, sizeof(queue_struct_t) + l_size, (int)((uint32_t)PROT_READ | (uint32_t)PROT_WRITE), MAP_SHARED, fd, 0);

            if(queue == MAP_FAILED)
            {
                IPC_TL_LOG_ERROR(("Failed to mmap shared memory object: %s errno: %d", name, errno));
            }
            else
            {
                IPC_TL_LOG_INFO(("Queue %s opened successfully", name));
            }
        }
    }

#ifndef ENABLE_ANDROID_SUPPORT
    if (-1 != fd)
    {
        /* Close the file descriptor as it is no longer needed */
        close(fd);
    }
#endif

    IPC_TL_LOG_FN_EXIT(((NULL == queue) ? IPC_TL_STATUS_FAIL : IPC_TL_STATUS_OK));
    return queue;
}

void IPC_TL_QUEUE_Destroy(const char * name, queue_struct_t * queue)
{
    IPC_TL_LOG_FN_ENTRY("IPC_TL_QUEUE_Destroy");
    IPC_TL_LOG_INFO(("Destroying the queue %s", name));
    (void)munmap((void*)queue, sizeof(queue_struct_t) + queue->queue_size);

#ifdef ENABLE_ANDROID_SUPPORT
    android_shm_unlink((const char*)name, false);
    android_shm_unlink((const char*)name, true);
#else
    (void)shm_unlink(name);
#endif

    IPC_TL_LOG_FN_EXIT(IPC_TL_STATUS_OK);
}

void IPC_TL_QUEUE_Close(queue_struct_t * queue)
{
    IPC_TL_LOG_FN_ENTRY("IPC_TL_QUEUE_Close");
    (void)munmap((void*)queue, sizeof(queue_struct_t) + queue->queue_size);
    IPC_TL_LOG_FN_EXIT(IPC_TL_STATUS_OK);
}

SYSTEM_STATUS IPC_TL_QUEUE_Flush( local_queue_t *queue_data,
                                  uint8_t required_id )
{
    SYSTEM_STATUS l_status = IPC_TL_STATUS_FAIL;
    queue_struct_t *l_queue = queue_data->queue;

    bool        from_self;
    uint8_t     dummy;
    uint32_t    eventId;
    uint8_t     *message = NULL;
    uint16_t    msg_size;

    IPC_TL_LOG_FN_ENTRY("IPC_TL_QUEUE_Flush");

    /* Flush the message for the given client number */
    while(true)
    {
        if( l_queue->queue_used )
        {
            l_status = IPC_TL_QUEUE_ReadMsg(&message, queue_data, &msg_size,
                required_id, &dummy, &eventId, &from_self, IPC_TL_FLUSH_MSG_TIMEOUT);

            if(IPC_TL_STATUS_OK == l_status)
            {
                IPC_TL_LOG_INFO(("IPC_TL_QUEUE_Flush: Free the memory buffer"));
                IPC_TL_CTX_FREE_WRAPPER(queue_data->context, message);
            }
            else
            {
                l_status = IPC_TL_STATUS_TIMEOUT;
                IPC_TL_LOG_INFO(("IPC_TL_QUEUE_Flush: Flush Timeout Status = %d",
                        l_status));
                break;
            }
        }
        else
        {
            l_status = IPC_TL_STATUS_OK;
            IPC_TL_LOG_INFO(("No Data On the Queue for the client %d \n",
                        required_id));
            break;
        }
    }

    return l_status;

}

SYSTEM_STATUS IPC_TL_QUEUE_ReadMsg(uint8_t **msg,
                                   local_queue_t *queue_data,
                                   uint16_t *msg_size,
                                   uint8_t required_id,
                                   uint8_t *source_cl_id,
                                   uint32_t *eventId,
                                   bool *from_self,
                                   uint32_t timeout)
{
    SYSTEM_STATUS l_status = IPC_TL_STATUS_FAIL;
    message_struct_t msg_struct;
    bool l_readQueue = false;
    queue_struct_t * l_queue = queue_data->queue;
    pthread_mutex_t *mutex = NULL;

    IPC_TL_LOG_FN_ENTRY("IPC_TL_QUEUE_ReadMsg");

    if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexGetInternal(&(l_queue->mtx), &mutex)))
    {
        IPC_TL_LOG_ERROR(("Failed to obtain the mutex from SYSTEMUTIL"));
    }
    else if (SYSTEM_STATUS_IS_OK(IPC_THR_MutexLock(mutex)))
    {
        struct timespec l_timeoutStruct;

        /* Wait until there is a message with matching client Id available (or we timeout) */
        if (l_queue->queue_used > 0U)
        {
            IPC_TL_LOG_INFO(("Data in queue already - no need to wait!"));
            l_readQueue = IPC_TL_QUEUE_MatchClient(l_queue, queue_data->queue_buffer, required_id);
        }

        /* Wait for messages to arrive */
        while (false == l_readQueue)
        {
            SYSTEM_STATUS tmp_status = IPC_TL_STATUS_FAIL;

            if (timeout == IPC_TL_WAIT_FOREVER)
            {
                IPC_TL_LOG_INFO(("Waiting forever on condition variable"));
                tmp_status = SYSTEMUTIL_THR_CondWait(&l_queue->signal, &l_queue->mtx);
            }
            else
            {
                IPC_TL_QUEUE_SetTimeout(&l_timeoutStruct, timeout);
                tmp_status = SYSTEMUTIL_THR_CondTimedWait(&l_queue->signal, &l_queue->mtx, &l_timeoutStruct);
            }

            if (!SYSTEM_STATUS_IS_OK(tmp_status))
            {
                if (SYSTEMUTIL_STATUS_TIMEDOUT == tmp_status)
                {
                    IPC_TL_LOG_WARN(("Timed out waiting for message on IPC_TL queue"));
                    l_status = IPC_TL_STATUS_TIMEOUT;
                }
                else
                {
                    IPC_TL_LOG_ERROR(("Failed waiting on condition variable for queue"));
                }
                break;
            }
            else
            {
                if (l_queue->queue_used > 0U)
                {
                    l_readQueue = IPC_TL_QUEUE_MatchClient(l_queue, queue_data->queue_buffer, required_id);
                }
            }
        }

        /* Only bother attempting to read if there is something in the queue for us */
        if (true == l_readQueue)
        {
            bool failure = false;


            if (SYSTEM_STATUS_IS_OK(IPC_TL_QUEUE_ReadFragment(true, &msg_struct, msg, queue_data, 0U)))
            {
                *msg_size = msg_struct.total_size;
                *source_cl_id = msg_struct.cl_id;
                *eventId = msg_struct.eventId;

                if((msg_struct.flags & TO_SELF) == TO_SELF)
                {
                    *from_self = true;
                }
                else
                {
                    *from_self = false;
                }
            }
            else
            {
                /* Failure means client pool memory allocation failed - so continue reading but discard */
                failure = true;
            }

            (void)SYSTEMUTIL_THR_CondBroadcast(&l_queue->signal);

            /* If the message was fragmented read the remaining fragments */
            if((msg_struct.flags & FRAGMENTED) == FRAGMENTED)
            {
                uint16_t count = msg_struct.fragment_size;

                while((msg_struct.flags & LAST_FRAGMENT) != LAST_FRAGMENT)
                {
                    /* If there is data still in the queue then we should read it straight away. We check whether the start offset
                       of the queue is equal to the end offset - if it is not then there should be another message for us to read.
                       Otherwise we will need to wait for more data to be read and for the conditional to be broadcast. */
                    if (l_queue->end_offset == l_queue->start_offset)
                    {
                        /* Don't bother with a timed wait for this as message is in process of sending */
                        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_CondWait(&l_queue->signal, &l_queue->mtx)))
                        {
                            IPC_TL_LOG_ERROR(("Failure attempting to wait on condition variable"));
                        }
                        else
                        {

                            if (IPC_TL_STATUS_OK == IPC_TL_QUEUE_ReadFragment(false, &msg_struct, msg, queue_data, count))
                            {
                                count += msg_struct.fragment_size;
                            }
                            /* We should broadcast the conditional variable even if the read failed since we will have read
                             * at least a message header from the queue in all cases. */
                            (void)SYSTEMUTIL_THR_CondBroadcast(&l_queue->signal);
                        }
                    }
                    else
                    {

                        if (IPC_TL_STATUS_OK == IPC_TL_QUEUE_ReadFragment(false, &msg_struct, msg, queue_data, count))
                        {
                            count += msg_struct.fragment_size;
                        }
                        (void)SYSTEMUTIL_THR_CondBroadcast(&l_queue->signal);
                    }
                }

                if (count == *msg_size)
                {
                    l_status = (true == failure) ? IPC_TL_STATUS_FAIL : IPC_TL_STATUS_OK;
                }
            }
            else
            {
                l_status = (true == failure) ? IPC_TL_STATUS_FAIL : IPC_TL_STATUS_OK;
            }
        }

        (void)IPC_THR_MutexUnlock(mutex);
    }
    else
    {
        IPC_TL_LOG_ERROR(("Unable to lock the mutex"));
    }

    return l_status;
}

static SYSTEM_STATUS IPC_TL_QUEUE_ReadFragment(bool first, message_struct_t * msg_struct, uint8_t ** msg, local_queue_t * queue, uint16_t count)
{
    SYSTEM_STATUS l_status = IPC_TL_STATUS_FAIL;

    IPC_TL_LOG_FN_ENTRY("IPC_TL_QUEUE_ReadFragment");

    /* First read out the message header */
    IPC_TL_QUEUE_ReadData((uint8_t *)msg_struct, (uint16_t)sizeof(message_struct_t), queue, false);

    if (msg_struct->total_size > 0U)
    {
        /* Allocate message memory if this is the first fragment received */
        if (true == first)
        {
            *msg = (uint8_t *)IPC_TL_CTX_MALLOC_WRAPPER(queue->context, (uint32_t)msg_struct->total_size);
        }

        /* Either memory allocation failed or was never allocated in the first place */
        if (*msg == NULL)
        {
            if (true == first)
            {
                IPC_TL_LOG_ERROR(("Failed to allocate memory for received message from client context"));
            }
            IPC_TL_QUEUE_ReadData(&((*msg)[count]), msg_struct->fragment_size, queue, true);
        }
        else
        {
            IPC_TL_QUEUE_ReadData(&((*msg)[count]), msg_struct->fragment_size, queue, false);
            l_status = IPC_TL_STATUS_OK;
        }
    }
    else
    {
        /* If no data is passed only the header i.e for connection event */
        IPC_TL_LOG_INFO(("Zero length message received with event Id of %u", msg_struct->eventId));
        l_status = IPC_TL_STATUS_OK;
    }

    IPC_TL_LOG_FN_EXIT(l_status);
    return l_status;
}

static void IPC_TL_QUEUE_ReadData(uint8_t * data, uint16_t size, local_queue_t * queue, bool discard)
{
    queue = queue;

    /* If offset indicates start of buffer */
    if (queue->queue->start_offset == queue->queue->queue_size)
    {
        if (false == discard)
        {
            memcpy(data, queue->queue_buffer, (size_t)size);
        }
        queue->queue->start_offset = size;
    }
    /* If data wraps back to beginning of buffer */
    else if ((queue->queue->start_offset + size) > queue->queue->queue_size)
    {
        uint16_t to_the_end = queue->queue->queue_size - queue->queue->start_offset;
        uint16_t the_rest = size - to_the_end;

        if (false == discard)
        {
            memcpy(&data[0], &queue->queue_buffer[queue->queue->start_offset], (size_t)to_the_end);
            memcpy(&data[to_the_end], &queue->queue_buffer[0], (size_t)the_rest);
        }
        queue->queue->start_offset = the_rest;
    }
    else
    {
        if (false == discard)
        {
            memcpy(data, &queue->queue_buffer[queue->queue->start_offset], (size_t)size);
        }
        queue->queue->start_offset += size;
    }

    queue->queue->queue_used -= size;
}



SYSTEM_STATUS IPC_TL_QUEUE_SendMsg(uint8_t *msg, uint16_t size, local_queue_t *queue, uint8_t clientId, uint32_t eventId, bool to_self)
{
    SYSTEM_STATUS l_status = IPC_TL_STATUS_FAIL;
    message_struct_t msg_struct;
    uint32_t total_size = (uint32_t)(sizeof(message_struct_t) + size);
    bool l_write = true;
    uint16_t l_queueFree = 0U;
    pthread_mutex_t *mutex = NULL;

    IPC_TL_LOG_FN_ENTRY("IPC_TL_QUEUE_SendMsg");

    if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_MutexGetInternal(&(queue->queue->mtx), &mutex)))
    {
        IPC_TL_LOG_ERROR(("Failed to obtain the mutex from SYSTEMUTIL"));
    }
    else if (SYSTEM_STATUS_IS_OK(IPC_THR_MutexLock(mutex)))
    {
        msg_struct.total_size = (uint16_t)size;
        msg_struct.cl_id = clientId;
        msg_struct.flags = 0U;
        msg_struct.eventId = eventId;

        if (true == to_self)
        {
            msg_struct.flags |= TO_SELF;
        }

        /* Wait for queue to be available */
        while ((true == queue->queue->send_in_progress) ||
               ((IPC_TL_QUEUE_BYTES_AVAILABLE(queue->queue) < (uint16_t)IPC_TL_QUEUE_SMALLEST_FRAGMENT(total_size))))
        {
            IPC_TL_LOG_INFO(("Waiting to be able to write data"));

            if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_THR_CondWait(&queue->queue->signal, &queue->queue->mtx)))
            {
                IPC_TL_LOG_ERROR(("Failed when waiting upon condition variable for send"));
                l_write = false;
                break;
            }
        }

        if (true == l_write)
        {
            IPC_TL_LOG_INFO(("Start writing"));
            queue->queue->send_in_progress = true;

            if (queue->queue->queue_used == 0U)
            {
                queue->queue->start_offset = 0U;
                queue->queue->end_offset = 0U;
            }

            l_queueFree = IPC_TL_QUEUE_BYTES_AVAILABLE(queue->queue);

            if (l_queueFree >= total_size)
            {
                /* Write the header followed by the message data */
                IPC_TL_LOG_INFO(("Sending message in a single fragment"));
                msg_struct.fragment_size = msg_struct.total_size;
                queue->queue->queue_used += (uint16_t)IPC_TL_QUEUE_WriteData((uint8_t *)&msg_struct, (uint16_t)sizeof(message_struct_t), queue);
                queue->queue->queue_used += (uint16_t)IPC_TL_QUEUE_WriteData(msg, size, queue);
            }
            else
            {
                uint32_t left_to_send = size;

                IPC_TL_LOG_INFO(("Sending message in multiple fragments"));

                /* Message fragmentation required */
                msg_struct.flags |= FRAGMENTED;

                while((msg_struct.flags & LAST_FRAGMENT) != LAST_FRAGMENT)
                {
                    total_size = (uint32_t)sizeof(message_struct_t) + left_to_send;

                    l_queueFree = IPC_TL_QUEUE_BYTES_AVAILABLE(queue->queue);
                    while(l_queueFree < IPC_TL_QUEUE_SMALLEST_FRAGMENT(total_size))
                    {
                        (void)SYSTEMUTIL_THR_CondWait(&queue->queue->signal, &queue->queue->mtx);
                        l_queueFree = IPC_TL_QUEUE_BYTES_AVAILABLE(queue->queue);
                    }
                    msg_struct.fragment_size = (l_queueFree >= total_size) ? (uint16_t)left_to_send : (l_queueFree - (uint16_t)sizeof(message_struct_t));

                    msg_struct.flags |= (total_size <= l_queueFree) ? LAST_FRAGMENT : 0U;
                    queue->queue->queue_used += IPC_TL_QUEUE_WriteData((uint8_t *)&msg_struct, (uint16_t)sizeof(message_struct_t), queue);
                    queue->queue->queue_used += IPC_TL_QUEUE_WriteData(&msg[size - left_to_send], msg_struct.fragment_size, queue);

                    left_to_send -= msg_struct.fragment_size;

                    (void)SYSTEMUTIL_THR_CondBroadcast(&queue->queue->signal);

                }
            }

            l_status = IPC_TL_STATUS_OK;
            queue->queue->send_in_progress = false;
            (void)SYSTEMUTIL_THR_CondBroadcast(&queue->queue->signal);
        }

        (void)IPC_THR_MutexUnlock(mutex);
    }
    else
    {
        IPC_TL_LOG_ERROR(("Unable to lock mutex"));
    }

    IPC_TL_LOG_FN_EXIT(l_status);
    return l_status;
}

static uint16_t IPC_TL_QUEUE_WriteData(uint8_t * data, uint16_t dataSize, local_queue_t * queue)
{
    IPC_TL_LOG_FN_ENTRY("IPC_TL_QUEUE_WriteData");

    data = data;
    queue = queue;

    /* Write data */
    if (queue->queue->end_offset == queue->queue->queue_size)
    {
        memcpy(&queue->queue_buffer[0], &data[0], (size_t)dataSize);
        queue->queue->end_offset = (uint16_t)dataSize;
    }
    else if ((queue->queue->end_offset + dataSize) > queue->queue->queue_size)
    {
        uint16_t up_to_end = queue->queue->queue_size - queue->queue->end_offset;
        uint16_t the_rest = dataSize - up_to_end;
        memcpy(&queue->queue_buffer[queue->queue->end_offset], &data[0], (size_t)up_to_end);
        memcpy(&queue->queue_buffer[0], &data[up_to_end], (size_t)the_rest);
        queue->queue->end_offset = the_rest;
    }
    else
    {
        memcpy(&queue->queue_buffer[queue->queue->end_offset], &data[0], (size_t)dataSize);
        queue->queue->end_offset += dataSize;
    }

    IPC_TL_LOG_FN_EXIT(IPC_TL_STATUS_OK);

    return dataSize;
}

static bool IPC_TL_QUEUE_MatchClient(queue_struct_t * queue, uint8_t * buffer, uint8_t requiredId)
{
    bool l_retVal = false;

    IPC_TL_LOG_FN_ENTRY("IPC_TL_QUEUE_MatchClient");

    queue = queue;
    buffer = buffer;

    if (requiredId != 0U)
    {
        uint16_t l_msgStartIndex = (queue->start_offset == queue->queue_size) ? 0U : queue->start_offset;
        uint8_t cl_id = buffer[l_msgStartIndex];

        /* First byte of message is the client ID */
        if (cl_id == requiredId)
        {
            l_retVal = true;
        }
        else
        {
            IPC_TL_LOG_INFO(("Expecting %d, got %d on queue", requiredId, cl_id));
        }
    }
    else
    {
        l_retVal = true;
    }

    IPC_TL_LOG_FN_EXIT(((true == l_retVal) ? IPC_TL_STATUS_OK : IPC_TL_STATUS_FAIL));

    return l_retVal;
}

static void IPC_TL_QUEUE_SetTimeout(struct timespec * timeoutStruct, uint32_t timeout)
{
    long l_nanoSeconds = (((long)timeout % (long)1000) * (long)1000000);
    time_t l_seconds = (time_t)((time_t)timeout / (time_t)1000);

    (void)clock_gettime(CLOCK_REALTIME, timeoutStruct);
    l_nanoSeconds += timeoutStruct->tv_nsec;
    timeoutStruct->tv_nsec = l_nanoSeconds % (long)1000000000;
    timeoutStruct->tv_sec += l_seconds + (time_t)(l_nanoSeconds / (long)1000000000);
}

