/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include <semaphore.h>
#include <stdint.h>
#include <string.h>
#include <stropts.h>
#include <poll.h>

#include "demuxcommon.h"
#include "diag_log.h"
#include "svm_captrans_esdecode.h"
#include "captrans_private_common.h"
#include "captrans_utils.h"
#include "captrans_monitor.h"
#include "captrans_input.h"


#define CAPTRANS_MAX_NUM_DEVICE_MONITORS (10U)
#define CAPTRANS_MAX_NUM_DEVICES_TO_POLL (CAPTRANS_MAX_NUM_DEVICE_MONITORS + 1U) /* +1 for DEVICE_MONITOR_QUEUE->inFd */


/** @brief CAPTRANS_DEVICE_MONITOR stored monitor params */
typedef struct
{
    uint32_t    stream_handle;      /*!< @brief stream handle */
    int         device_fd;          /*!< @brief device file descriptor */
}CAPTRANS_DEVICE_MONITOR;

static CAPTRANS_DEVICE_MONITOR f_captrans_device_monitor_list[CAPTRANS_MAX_NUM_DEVICE_MONITORS];

static uint32_t f_devmon_thread_shutdown = 0U;

static struct pollfd f_captrans_device_monitor_poll_list[CAPTRANS_MAX_NUM_DEVICES_TO_POLL];
static nfds_t f_captrans_device_monitor_num_polls = 0;


/* Define the CAPTRANS device monitor event handler table */
static CAPTRANS_EVENT_HANDLER CAPTRANS_DEVMON_handler[] =
{
    {CAPTRANS_DEVMON_EV_ADD_MONITOR,         CAPTRANS_INPUT_DoAddDeviceMonitor,    "CAPTRANS_DEVMON_EV_ADD_MONITOR"},
    {CAPTRANS_DEVMON_EV_REMOVE_MONITOR,      CAPTRANS_INPUT_DoRemoveDeviceMonitor, "CAPTRANS_DEVMON_EV_REMOVE_MONITOR"},

    {CAPTRANS_EV_TERMINATION,                NULL, "CAPTRANS_EV_TERMINATION"} /* terminate list */
};

SYSTEMUTIL_THR_Thread_t CAPTRANS_DevMon_ThreadId;

/* Device monitor queue */
SYSTEMITC_API_QUEUE captrans_input_devmon_queue;
SYSTEMITC_API_QUEUE* CAPTRANS_INPUT_DEVMON_QUEUE = &captrans_input_devmon_queue;

static void * CAPTRANS_INPUT_DevMon_ThreadEntry(void * arg);

static CAPTRANS_DEVICE_MONITOR* CAPTRANS_INPUT_GetFreeDeviceMonitor(void);
static void CAPTRANS_INPUT_DevMonHandleInternalEvent(void);


/*===========================================================================*/
/**  @brief Initialises the list of devices being monitored and the list of
  *  devices being polled
  *
  *  @post The device monitor list and poll list will have been initialised
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_DevMon_Init(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    SYSTEM_STATUS l_status = CAPTRANS_STATUS_OK;
    uint8_t i;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_DevMon_Init");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    for (i = 0U; i < CAPTRANS_MAX_NUM_DEVICE_MONITORS; i++)
    {
        f_captrans_device_monitor_list[i].device_fd     = CAPTRANS_POSIX_ERROR;
        f_captrans_device_monitor_list[i].stream_handle = SVM_CAPTRANS_ESDECODE_STREAM_HANDLE_INVALID;
    }

    for (i = 0U; i < CAPTRANS_MAX_NUM_DEVICES_TO_POLL; i++)
    {
        f_captrans_device_monitor_poll_list[i].fd = CAPTRANS_POSIX_ERROR;
        f_captrans_device_monitor_poll_list[i].events = 0;
        f_captrans_device_monitor_poll_list[i].revents = 0;
    }

    /* Create event queues */
    l_status = SYSTEMITC_API_CreateEventQueue(CAPTRANS_INPUT_DEVMON_QUEUE);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        /* Failed to create DevMon event queue */
        DIAG_LOG_FATAL(CAPTRANS_INPUT_LogID, ("Failed to create DevMon event queue"));
    }
    l_status |= SYSTEMUTIL_THR_InitThreadParam(&CAPTRANS_DevMon_ThreadId);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        /* Failed to create signal status thread */
        DIAG_LOG_FATAL(CAPTRANS_INPUT_LogID, ("Failed to create main DevMon thread"));
    }
    l_status |= CAPTRANS_UTILS_ThreadCreate(&CAPTRANS_DevMon_ThreadId, "CAPTRANS_DEVMON_THREADENTRY", CAPTRANS_INPUT_DevMon_ThreadEntry, NULL, SYSTEMUTIL_THR_STATE_JOINABLE);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        /* Failed to create signal status thread */
        DIAG_LOG_FATAL(CAPTRANS_INPUT_LogID, ("Failed to create main DevMon thread"));
    }

    if(SYSTEM_STATUS_IS_OK(l_status))
    {
        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, status);

    return status;
}

/*===========================================================================*/
/**  @brief Destroys the various threads that are used by the CAPTRANS server
  *  component. Currently, these are the CAPTRANS_ITC_Thread. This is done by posting
  *  events to the threads' event queues which, when handled, allow the thread
  *  loops to expire. When the threads have expired, the semaphores that were
  *  used to indicate the end of the thread are destroyed, as are the event
  *  queues for the threads.
  *
  *  @return CAPTRANS_STATUS_OK if successful
  *  @return CAPTRANS_STATUS_NOT_OK otherwise
  *
  *  @pre  None
  *  @post The threads used by the CAPTRANS server component will have been
  *        shut down
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_INPUT_DevMon_Term(void)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    SYSTEM_STATUS l_status = CAPTRANS_STATUS_OK;
    uint32_t temp = 1U;
    uint32_t * thread_return_p = &temp;
    void ** thread_return;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_DevMon_Term");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    thread_return = (void **)&thread_return_p;
    l_status = SYSTEMITC_API_PostEvent( CAPTRANS_INPUT_DEVMON_QUEUE,
#ifdef ENABLE_LP64_SUPPORT
                             (uintptr_t)CAPTRANS_DEVMON_EV_SHUTDOWN_THREAD,
#else
                                        CAPTRANS_DEVMON_EV_SHUTDOWN_THREAD,
#endif
                                        NULL,
                                        0U);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("Failed to send DevMon Queue terminate Call"));
    }
    l_status |= SYSTEMUTIL_THR_Join(&CAPTRANS_DevMon_ThreadId, thread_return);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("Failed to join CAPTRANS_DevMon_Thread"));
    }

    l_status |= SYSTEMITC_API_DeleteEventQueue(CAPTRANS_INPUT_DEVMON_QUEUE);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("Failed to delete event queue: CAPTRANS_INPUT_DEVMON_QUEUE"));
    }

    if(SYSTEM_STATUS_IS_OK(l_status))
    {
        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, status);

    return status;
}



/*===========================================================================*/
/**  @brief Updates the device monitor list and the poll list with the details
  *  of a device that is to be added. The poll list must contain only a single
  *  reference to a device fd, and so a check is made to ensure that duplicates
  *  aren't added.
  *
  *  @param[in] payload - contains the device type, its fd and the handle of
  *             the stream on which it is used.
  *
  *  @post The supplied device is added to the device monitor and poll lists
  */
/*===========================================================================*/
void CAPTRANS_INPUT_DoAddDeviceMonitor(const void *payload)
{
    CAPTRANS_DEVMON_PL_ADD_MONITOR device;
    CAPTRANS_DEVICE_MONITOR *device_monitor;
    bool present = false;
    int i = 0;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_DoAddDeviceMonitor");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    (void)CAPTRANS_MEMCPY(&device, payload, sizeof(CAPTRANS_DEVMON_PL_ADD_MONITOR));

    DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Request to add monitor on stream handle 0x%x", device.stream_handle));

    /* Get a slot in the device monitor list */
    device_monitor = CAPTRANS_INPUT_GetFreeDeviceMonitor();

    if (device_monitor != NULL)
    {
        DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Adding monitor for stream handle 0x%x, device fd %i",
                      device.stream_handle,
                      device.device_fd));

        device_monitor->device_fd     = device.device_fd;
        device_monitor->stream_handle = device.stream_handle;

        /* Find out if this device fd is already in the poll list */
        for (i = 0; i < f_captrans_device_monitor_num_polls; i++)
        {
            if (f_captrans_device_monitor_poll_list[i].fd == device.device_fd)
            {
                present = true;
                break;
            }
        }

        /* Only add the device fd to the poll list if it is not already there */
        if (((uint32_t)f_captrans_device_monitor_num_polls < CAPTRANS_MAX_NUM_DEVICES_TO_POLL) && (present == false))
        {
            uint16_t poll_events = (uint16_t)POLLPRI | (uint16_t)POLLIN;
            f_captrans_device_monitor_poll_list[f_captrans_device_monitor_num_polls].fd = device.device_fd;
            f_captrans_device_monitor_poll_list[f_captrans_device_monitor_num_polls].events = (short)poll_events;
            f_captrans_device_monitor_poll_list[f_captrans_device_monitor_num_polls].revents = 0;
            f_captrans_device_monitor_num_polls++;
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, 0);
}


/*===========================================================================*/
/**  @brief Removes any entries from the device monitor list and the poll list
  *  that are associated with the supplied stream handle. At the current time,
  *  only a single elementary filter may be associated with a stream but this
  *  may change in future
  *
  *  @param[in] payload - contains the stream handle
  *
  *  @post The identified device(s) are removed from the device monitor and
  *        poll lists
  */
/*===========================================================================*/
void CAPTRANS_INPUT_DoRemoveDeviceMonitor(const void *payload)
{
    CAPTRANS_DEVMON_PL_REMOVE_MONITOR device;
    int f_captrans_device_monitor_num_polls_above_current;
    uint8_t device_count;
    uint8_t i;
    uint8_t j;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_DoRemoveDeviceMonitor");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    (void)CAPTRANS_MEMCPY(&device, payload, sizeof(CAPTRANS_DEVMON_PL_REMOVE_MONITOR));

    DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Request to remove monitor on stream handle 0x%x", device.stream_handle));

    /* find all devices associated with the stream */
    for (i = 0U; i < CAPTRANS_MAX_NUM_DEVICE_MONITORS; i++)
    {
        if (f_captrans_device_monitor_list[i].stream_handle == device.stream_handle)
        {
            /* found an entry in the monitor list - check if other jobs are
            using it before we remove it from the poll list */
            device_count = 0U;
            for (j = 0U; j < CAPTRANS_MAX_NUM_DEVICE_MONITORS; j++)
            {
                if (f_captrans_device_monitor_list[j].device_fd == f_captrans_device_monitor_list[i].device_fd)
                {
                    device_count++;
                }
            }

            /* if there is only a single reference to this device, remove from poll list */
            if (device_count == 1U)
            {
                for (j = 0U; j < (uint32_t)f_captrans_device_monitor_num_polls; j++)
                {
                    if ((f_captrans_device_monitor_poll_list[j].fd != CAPTRANS_POSIX_ERROR) &&
                        (f_captrans_device_monitor_poll_list[j].fd == f_captrans_device_monitor_list[i].device_fd))
                    {
                        /* found the device in the poll list */
                        f_captrans_device_monitor_num_polls_above_current = f_captrans_device_monitor_num_polls - ((int)j + 1);

                        /* if there are more poll list entries above the current one */
                        if (f_captrans_device_monitor_num_polls_above_current > 0)
                        {
                            /* move list down so there are no 'gaps' */
                            (void)memmove((void*)&f_captrans_device_monitor_poll_list[j],
                                          (void*)&f_captrans_device_monitor_poll_list[j + 1U],
                                          ((size_t)f_captrans_device_monitor_num_polls_above_current * sizeof(f_captrans_device_monitor_poll_list[j])));
                        }

                        /* decrement num of poll devices and reset the last one */
                        f_captrans_device_monitor_num_polls--;
                        f_captrans_device_monitor_poll_list[f_captrans_device_monitor_num_polls].fd = CAPTRANS_POSIX_ERROR;
                        f_captrans_device_monitor_poll_list[f_captrans_device_monitor_num_polls].events = 0;
                        f_captrans_device_monitor_poll_list[f_captrans_device_monitor_num_polls].revents = 0;
                        break;
                    }
                }
            }

            /* finished with the monitor list entry - now remove it */
            f_captrans_device_monitor_list[i].device_fd     = CAPTRANS_POSIX_ERROR;
            f_captrans_device_monitor_list[i].stream_handle = SVM_CAPTRANS_ESDECODE_STREAM_HANDLE_INVALID;
        }
    }

    if (sem_post(device.p_poll_sem) != CAPTRANS_POSIX_OK)
    {
        DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("Failed to post poll_sem"));
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, 0);
}


/*===========================================================================*/
/**  @brief Finds the first free entry in the device monitor list and returns a
  *  pointer to it.
  *
  *  @return monitor - a pointer to the free device monitor structure
  */
/*===========================================================================*/
static CAPTRANS_DEVICE_MONITOR* CAPTRANS_INPUT_GetFreeDeviceMonitor(void)
{
    CAPTRANS_DEVICE_MONITOR *monitor = NULL;
    uint8_t i;

    for (i = 0U; i < CAPTRANS_MAX_NUM_DEVICE_MONITORS; i++)
    {
        if (f_captrans_device_monitor_list[i].device_fd == CAPTRANS_POSIX_ERROR)
        {
            monitor = &f_captrans_device_monitor_list[i];
            break;
        }
    }
    return (monitor);
}

/*===========================================================================*/
/**  @brief Handles the arrival of an event from the drivers pertaining to a
  *  particular device. The device monitor list is scanned to find each stream
  *  associated with the given device fd and for each one the appropriate
  *  action is taken depnding upon the event received.
  *
  *  At this time, there should only be one device per stream (and vice versa)
  *  so more work may be needed to ensure that we don't try to get the same
  *  events multiple times because of duplicate entries in the monitor list.
  *
  *  @param[in] device_fd - the device for which an event has been received
  */
/*===========================================================================*/
void CAPTRANS_INPUT_DevMonHandleDeviceEvent(int device_fd)
{
    CAPTRANS_DEVICE_MONITOR monitor;
    int result;
    int events;
    uint8_t i;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_DevMonHandleDeviceEvent");

    DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Event received for device fd %i", device_fd));

    /* A device event occured, find and handle the device monitor */
    for (i = 0U; i < CAPTRANS_MAX_NUM_DEVICE_MONITORS; i++)
    {
        if (device_fd == f_captrans_device_monitor_list[i].device_fd)
        {
            monitor = f_captrans_device_monitor_list[i];  /* Just to save typing it every time */

            result = IOCTL_PV(monitor.device_fd, (int)DEMUX_GET_EVENTS, &events);
            if (result != CAPTRANS_POSIX_ERROR)
            {
                if ((uint32_t)events & DEMUX_EVENT_DATA_DISCARDED)
                {
                    /* Handle this case first - nothing else matters
                       if we have overflowed */
                    CAPTRANS_INPUT_HandlePesDataDiscarded(monitor.stream_handle);
                }
                else
                {
                    CAPTRANS_INPUT_HandlePesDataReady(monitor.stream_handle);
                }
            }
        }
    }

}

/*===========================================================================*/
/**  @brief Dual purpose thread. Handles events from CDI es filters as well as
  *  internal events used to add devices to the poll devices list.
  */
/*===========================================================================*/
static void * CAPTRANS_INPUT_DevMon_ThreadEntry(void * arg)
{
    int poll_result;
    nfds_t poll_index;
    nfds_t num_current_polls;

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_DevMon_ThreadEntry");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    CAPTRANS_ARG_COULD_BE_CONST(arg);

    (void)SYSTEMITC_API_GetFileDescriptor(CAPTRANS_INPUT_DEVMON_QUEUE, &(f_captrans_device_monitor_poll_list[0].fd));
    f_captrans_device_monitor_poll_list[0].events = POLLIN;
    f_captrans_device_monitor_poll_list[0].revents = 0;
    f_captrans_device_monitor_num_polls = 1;

    while (f_devmon_thread_shutdown == 0U)
    {
        poll_result = POLL(f_captrans_device_monitor_poll_list, f_captrans_device_monitor_num_polls, CAPTRANS_POLL_FOREVER);

        /* f_captrans_device_monitor_num_polls will be changed if we get a CAPTRANS_INPUT_DEVMON_QUEUE event */
        num_current_polls = f_captrans_device_monitor_num_polls;

        if ((poll_result != CAPTRANS_POSIX_ERROR) &&
            (poll_result != CAPTRANS_POLL_TIMED_OUT))
        {
            for (poll_index = 0; poll_index < num_current_polls; poll_index++)
            {
                if ((uint16_t)(f_captrans_device_monitor_poll_list[poll_index].revents) & ((uint16_t)POLLHUP | (uint16_t)POLLERR | (uint16_t)POLLNVAL))
                {
                    /* Wrong events! */
                    DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Poll error, fd %i events 0x%x", f_captrans_device_monitor_poll_list[poll_index].fd, f_captrans_device_monitor_poll_list[poll_index].revents));
                }

                else if (((uint16_t)(f_captrans_device_monitor_poll_list[poll_index].revents) & (uint16_t)POLLIN) ||
                         ((uint16_t)(f_captrans_device_monitor_poll_list[poll_index].revents) & (uint16_t)POLLPRI))
                {
                    int inFd;
                    (void)SYSTEMITC_API_GetFileDescriptor(CAPTRANS_INPUT_DEVMON_QUEUE, &inFd);

                    if (f_captrans_device_monitor_poll_list[poll_index].fd == inFd)
                    {
                        CAPTRANS_INPUT_DevMonHandleInternalEvent();
                    }
                    else
                    {
                        CAPTRANS_INPUT_DevMonHandleDeviceEvent(f_captrans_device_monitor_poll_list[poll_index].fd);
                    }
                }
                else
                {
                    /* Unrecognised event */
                }
            }
        }
        else
        {
            if (poll_result == CAPTRANS_POSIX_ERROR)
            {
                DIAG_LOG_WARN(CAPTRANS_INPUT_LogID, ("Poll return error %i", poll_result));
            }
        }
    }

    DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Shutting down thread"));
    f_devmon_thread_shutdown = 0U;

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, 0);

    SYSTEMUTIL_THR_Exit(NULL);

    return NULL;
}


/*===========================================================================*/
/**  @brief Handles the internal events from the device monitor thread, i.e.
  *  those events which have posted to the CAPTRANS_INPUT_DEVMON_QUEUE.
  */
/*===========================================================================*/
static void CAPTRANS_INPUT_DevMonHandleInternalEvent(void)
{
    uint8_t payload[SYSTEMITC_API_MAX_PAYLOAD_SIZE];
    SYSTEM_STATUS ipc_status;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t event;
    size_t payload_size;
#else
    uint32_t event;
    uint32_t payload_size;
#endif

    DIAG_DECLARE_FUNCTION("CAPTRANS_INPUT_DevMonHandleInternalEvent");
    DIAG_LOG_FN_ENTRY(CAPTRANS_INPUT_LogID);

    /* read event */
    payload_size = SYSTEMITC_API_MAX_PAYLOAD_SIZE;
    ipc_status = SYSTEMITC_API_ReadEvent(CAPTRANS_INPUT_DEVMON_QUEUE, &event, &payload[0], &payload_size);

    if (ipc_status == SYSTEMITC_OK)
    {
        CAPTRANS_EVENT_HANDLER *handler = CAPTRANS_DEVMON_handler;

        /* Find and call handler */
        while (handler->handler != NULL)
        {
            if (handler->event == event)
            {
                DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Got CAPTRANS device monitor event %s (0x%x)", handler->debug_string, event));
                (handler->handler)((void*)payload);
                break;
            }
            else
            {
                handler++;
            }
        }

        if(handler->handler == NULL)
        {
            if(event == CAPTRANS_DEVMON_EV_SHUTDOWN_THREAD)
            {
                f_devmon_thread_shutdown = 1U;
            }
            else if (event == CAPTRANS_DEVMON_EV_TEST_POLL)
            {
                DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("Test harness triggered poll"));
            }
            else
            {
                DIAG_LOG_ERROR(CAPTRANS_INPUT_LogID, ("Event not handled 0x%x", event));
            }
        }
    }
    else
    {
        DIAG_LOG_INFO(CAPTRANS_INPUT_LogID, ("ITC_ReadEvent() ERROR 0x%x", ipc_status));
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_INPUT_LogID, 0);
}




