/*****************************************************************************
 *  Copyright (c) 2008  : NDS Ltd
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name         :  MOR
 *  Task/Module Name     :  HDI to CDI Conversion Layer
 *  File Name            :  shim_buffer_manager.c
 *  Author               :  Karthik S
 *  Originated           :  18/1/2012
 *
 *  Description          :  Manage the buffers
 *
 *******************************************************************************/
/*CQ=>ULive001257275 - Xdebug support for SHIM subcomponents v2.63 */
/*CQ=>ULive01150354 - Closed caption insertion on VBI v2.76 */
/*CQ=>ULive01272135 - Closed caption data inserted in VBI is corrupted after long run v2.78 */
/*CQ=>ULive01277987 - CC data is displaying with 2-3 sec difference between VBI and HDMI [Intermittent] v2.92 */
/*CQ=>ULive01486161 - Request add the support for the Evolution Gaming Profile(EGP) on android platform CI_286*/
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>

#include "ucos.h"
#include "shim_debug.h"

#include "shim_buffer_manager.h"

#ifdef __ANDROID__   // Added for the common shim header file inclusion to avoid the android compilation error
#include "drvinit.h"
#endif

#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
#include "xdebug_ng.h"
#endif


#ifdef SHIM_ENABLE_XDEBUG_SUPPORT
XDEBUG_DEFINE_VAR(BUFFER_SHIM)
XDEBUG_DEFINE_FILE("shim_buffer_manager.c", BUFFER_SHIM)
static const char *shim_ver = "BUFFER_SHIM 2.0";
SHIM_XDebugLog(buffer,BUFFER_SHIM)
#endif



/*

    1. Aligns the memory needed per buffer and allocates it.
    2. Sets up the pool of
*/
shim_buffer_mgm *create_fixed_size_buffers(uint32_t nb_buffers,uint32_t buffer_size)
{
    shim_buffer_mgm *buffer_manager = NULL;

    shim_buffer *free_buffer_list = NULL;
    uint32_t i=0;

    SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"nb_buffers: %u, buffer_size : %u ",nb_buffers,buffer_size);

    /* make the buffer size a multiple of 4 */
    buffer_size = (buffer_size +3) & (~0x03);
    do
    {
        buffer_manager = malloc(sizeof (shim_buffer_mgm));

        if (buffer_manager == NULL)
        {
            SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to allocate memory for %u bytes",sizeof(shim_buffer_mgm));
            break;
        }

        buffer_manager->base_address = malloc ( (buffer_size + sizeof (shim_buffer)) * nb_buffers);
        if (buffer_manager->base_address == NULL)
        {
            SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to allocate memory for %u bytes",
                                (buffer_size + sizeof (shim_buffer)) * nb_buffers);

            free (buffer_manager);
            buffer_manager = NULL;
            break;
        }

        buffer_manager->free_buffers = buffer_manager->base_address;
        free_buffer_list = buffer_manager->free_buffers;
        free_buffer_list->prev = NULL;

        for (i=0;i<nb_buffers-1;i++)
        {
            free_buffer_list->next = (shim_buffer *)((char *)free_buffer_list + buffer_size + sizeof (shim_buffer));
            free_buffer_list->next->prev  = free_buffer_list;

            free_buffer_list = free_buffer_list->next;
        }
        free_buffer_list->next = NULL;

        buffer_manager->allocated_buffers = NULL;
        buffer_manager->buffer_size = buffer_size;
        buffer_manager->nb_buffers = nb_buffers;

        buffer_manager->sem = OSSemCreate(1); /* Create a semaphore to provide mutually exclusive access */

        if ( buffer_manager->sem == NULL )
        {
            SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemCreate failed");
            break;
        }

    }while (0);

    SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"buffer_manager: %#x",buffer_manager);
    return (void *)buffer_manager;
}



void *shim_get_buffer(shim_buffer_mgm *buffer_manager)
{
    shim_buffer *buffer = NULL;
    UBYTE err;

    SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"buffer_manager: %#x",buffer_manager);

    if (buffer_manager == NULL)
    {
        SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid parameter for buffer manager");
        return NULL;
    }

    OSSemPend (buffer_manager->sem,0,&err);
    if (err != OS_NO_ERR)
    {
        SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to acquire semaphore ");
        return NULL;
    }

    buffer = buffer_manager->free_buffers;

    if (buffer != NULL)
    {
        buffer_manager->free_buffers = buffer->next;

        if (buffer->next != NULL)
        {
            buffer->next->prev = NULL;
        }

        buffer->next = buffer_manager->allocated_buffers;

        if (buffer_manager->allocated_buffers)
        {
            buffer_manager->allocated_buffers->prev = buffer;
        }
        buffer_manager->allocated_buffers = buffer;

        /* Skip the header portion and return the data section to the user */
        buffer++;
    }

    if (OSSemPost (buffer_manager->sem) != OS_NO_ERR)
    {
        SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost failed");
    }

    SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"buffer: %#x",buffer);
    return (void *)buffer;
}

void shim_free_buffer(shim_buffer_mgm *buffer_manager,void *buffer)
{
    /* get the header section */
    shim_buffer *buf_mgm = ((shim_buffer *)buffer) - 1;
    UBYTE err;

    SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"buffer_manager: %#x, buffer : %#x ",buffer_manager,buffer);

    if ((buffer_manager == NULL) || (buffer == NULL))
    {
        SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid parameter for buffer manager/buffer");
        return ;
    }

    OSSemPend (buffer_manager->sem,0,&err);
    if (err != OS_NO_ERR)
    {
        SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to acquire semaphore ");
        return ;
    }


    if (buf_mgm->prev != NULL)
    {
        buf_mgm->prev->next = buf_mgm->next;
    }
    else
    {
        buffer_manager->allocated_buffers = buf_mgm->next;
    }
    if (buf_mgm->next != NULL)
    {
        buf_mgm->next->prev = buf_mgm->prev;
    }

    /* Attach to free buffer list */
    buf_mgm->next = buffer_manager->free_buffers;
    buf_mgm->prev = NULL;

    if (buf_mgm->next)
    {
        buf_mgm->next->prev = buf_mgm;
    }

    buffer_manager->free_buffers = buf_mgm;

    if (OSSemPost (buffer_manager->sem) != OS_NO_ERR)
    {
        SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost failed");
    }

    SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," ");

    return;
}


void shim_reset_buffers(shim_buffer_mgm *buffer_manager)
{

    UBYTE err;

    shim_buffer *free_buffer_list = NULL;
    uint32_t i = 0,nb_buffers = 0;

    SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"buffer_manager: %#x",buffer_manager);

    if (buffer_manager == NULL)
    {
        SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"Invalid parameter for buffer manager");
        return ;
    }

    OSSemPend (buffer_manager->sem,0,&err);
    if (err != OS_NO_ERR)
    {
        SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to acquire semaphore ");
        return ;
    }


    buffer_manager->free_buffers = buffer_manager->base_address;
    free_buffer_list = buffer_manager->free_buffers;
    free_buffer_list->prev = NULL;

    for (i=0;i<nb_buffers-1;i++)
    {
        free_buffer_list->next = (shim_buffer *)((char *)free_buffer_list +buffer_manager->buffer_size + sizeof (shim_buffer));
        free_buffer_list->next->prev  = free_buffer_list;

        free_buffer_list = free_buffer_list->next;
    }
    free_buffer_list->next = NULL;

    buffer_manager->allocated_buffers = NULL;

    if (OSSemPost (buffer_manager->sem) != OS_NO_ERR)
    {
        SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost failed");
    }

    SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," ");
    return;
}



shim_circular_queue *shim_create_circular_queue (uint32_t queue_size)
{
    static int fifo_count;
    shim_circular_queue *queue = NULL;

    SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"queue_size: %d",queue_size);
    do
    {
        queue = malloc(sizeof (shim_circular_queue));

        if (queue == NULL)
        {
            SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to allocate memory for %u bytes",sizeof(shim_circular_queue));
            break;
        }

        sprintf(queue->fifo_name,"%s%u",SHIM_FIFO_NAME,fifo_count);

        if (shim_create_fifo(queue->fifo_name,&queue->read_fd,&queue->write_fd) == -1)
        {
            SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to create fifo");
            free (queue);
            queue = NULL;
            break;
        }

        queue->queue_memory = malloc (queue_size * (sizeof (uint32_t)));
        if (queue->queue_memory == NULL)
        {
            SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to allocate memory for %u bytes",queue_size * (sizeof (uint32_t)));
            free (queue);
            queue = NULL;
            break;
        }

        queue->queue_size = queue_size;
        queue->read_index = 0;
        queue->write_index = 0;
        queue->queue_full = false;

        queue->sem = OSSemCreate(1);

        if (queue->sem == NULL)
        {
            SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to create sem ");
            free (queue->queue_memory);
            free (queue);
            queue = NULL;
            break;
        }

        fifo_count++;

    }while (0);

    SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"queue: %#x",queue);
    return queue;
}



int shim_create_fifo( char *filename,int *read_fd, int *write_fd)
{
    int  rv=-1;

    SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"filename : %s",filename);
    do
    {
        rv = mkfifo(filename, S_IRWXU);

        if (rv != 0 && errno == EEXIST)
        {
            unlink(filename);
            SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"filename : %s already exists, so Unlinking it and re-creating",filename);
            continue;
        }

        *read_fd = open(filename, O_NONBLOCK|O_RDONLY);
        *write_fd = open(filename, O_WRONLY);
        unlink(filename);


        if (*read_fd <=0 || *write_fd <=0)
        {
            /* Unable to open */
            rv  = -1;
        }

        break;

    }while (1);

    SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"retval = %s",(rv == 0)?"SUCCESS":"FAILED");
    return (rv);
}

void shim_add_data_to_queue_front(shim_circular_queue *queue, void *data)
{
    uint8_t err;
    SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"queue : %#x , data : %#x",queue,data);

    do
    {
        OSSemPend (queue->sem,0,&err);

        if (err != OS_NO_ERR)
        {
            SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to acquire semaphore ");
            break;
        }

        if (queue->queue_full == true)
        {
            SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"No Space left in queue, %#x",queue);
            break;
        }

        queue->read_index = (queue->read_index == 0) ? (queue->queue_size -1) :  (queue->read_index -1);

        queue->queue_memory[queue->read_index] = data;

        if (queue->read_index == queue->write_index)
        {
            queue->queue_full = true;
        }

        if (write (queue->write_fd,"a",1) != 1)
        {
            SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to wakeup the tasks pending on queue : %#x",queue);
            break;
        }
        SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"Woken up the tasks pending on queue: %#x",queue);
    }while (0);

    if (err == OS_NO_ERR)
    {
        if (OSSemPost (queue->sem) != OS_NO_ERR)
        {
            SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost failed");
        }
    }
    SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," ");
    return;
}

void shim_add_data_to_queue(shim_circular_queue *queue, void *data)
{
    uint8_t err;
    SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"queue : %#x , data : %#x",queue,data);

    do
    {
        OSSemPend (queue->sem,0,&err);

        if (err != OS_NO_ERR)
        {
            SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to acquire semaphore ");
            break;
        }

        if (queue->queue_full == true)
        {
            SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"No Space left in queue, %#x",queue);
            break;
        }

        queue->queue_memory[queue->write_index] = data;

        queue->write_index = (queue->write_index+1 )%queue->queue_size;
        if (queue->read_index == queue->write_index)
        {
            queue->queue_full = true;
        }

        if (write (queue->write_fd,"a",1) != 1)
        {
            SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to wakeup the tasks pending on queue : %#x",queue);
            break;
        }
        SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"Woken up the tasks pending on queue: %#x",queue);
    }while (0);

    if (err == OS_NO_ERR)
    {
         if (OSSemPost (queue->sem) != OS_NO_ERR)
        {
            SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost failed");
        }
    }
    SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," ");
    return;
}

uint32_t shim_get_queue_usage(shim_circular_queue *queue)
{
    uint8_t err;
    uint32_t used_size = 0;
    SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"queue : %#x ",queue);

    do
    {
        OSSemPend (queue->sem,0,&err);

        if (err != OS_NO_ERR)
        {
            SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to acquire semaphore ");
            break;
        }

        if (queue->write_index > queue->read_index)
        {
            used_size = queue->write_index - queue->read_index;
        }
        else if (queue->write_index == queue->read_index)
        {
            if (queue->queue_full == true)
            {
                used_size = queue->queue_size;
            }
            else
            {
                used_size = 0;
            }
        }
        else
        {
            used_size = queue->queue_size + queue->write_index - queue->read_index;
        }

        SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_DEBUG_MED,"used_size : %u ",used_size);
    }while (0);

    if (err == OS_NO_ERR)
    {
         if (OSSemPost (queue->sem) != OS_NO_ERR)
        {
            SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost failed");
        }
    }
    SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," ");
    return used_size;
}


void *shim_get_data_from_queue(shim_circular_queue *queue)
{
    void *data = NULL;
    char temp;
    UBYTE err;
    SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"queue : %#x ",queue);

    do
    {
        OSSemPend (queue->sem,0,&err);
        if (err != OS_NO_ERR)
        {
            SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to acquire semaphore ");
            break;
        }

        if ((queue->read_index == queue->write_index) && (queue->queue_full == false))
        {
            /* No new buffer added to queue */
            break;
        }

        data = queue->queue_memory[queue->read_index];
        queue->read_index = (queue->read_index+1 )%queue->queue_size;
        queue->queue_full = false;
        read (queue->read_fd,&temp,1);
    }while (0);

    if (err == OS_NO_ERR)
    {
        if (OSSemPost (queue->sem) != OS_NO_ERR)
        {
            SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost failed");
        }
    }

    SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT,"data : %#x ",data);
    return data;
}

void shim_clear_queue(shim_circular_queue *queue)
{
    char temp;
    int32_t rv = 0;
    uint8_t err;
    SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_INTERNAL_ENTRY,"queue : %#x ",queue);
    do
    {
        OSSemPend (queue->sem,0,&err);
        if (err != OS_NO_ERR)
        {
            SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"Unable to acquire semaphore ");
            break;
        }
        /* Clear the fifo */
        do
        {
            rv = read (queue->read_fd,&temp,1);
        }while(rv > 0);


        queue->read_index = 0;
        queue->write_index = 0;
    }while (0);

    if (err == OS_NO_ERR)
    {
        if (OSSemPost (queue->sem) != OS_NO_ERR)
        {
            SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_ERROR,"OSSemPost failed");
        }
    }
    SHIM_BUFFER_MANAGER(ALL_FEATURES,SHIM_LOG_INTERNAL_EXIT," ");
    return;
}


