/*****************************************************************************
* Copyright (c) NDS Limited 2005
*
* P R O P R I E T A R Y  & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with NDS Limited.
* Use of this material without an express licence from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
******************************************************************************
*
* Project Name     : MH Core
* Task/Module Name : Common Middleware Components Framework.
* File Name        : cmcf_systemitc.c
* Author           : SriLakshmiKanthi.S
* Originated       :
*
* Description      : Interface for Inter thread communication.
*
******************************************************************************/
/* ANSI includes */
#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include "stdbool.h"

/* General includes */
#include "type.h"

/* Intramodule includes */
#include "apitype.h"
#include "apixdbg.h"
#include "coredbg.h"
#include "ucos.h"

/* Intermodule includes */
#include "system_common.h"
#include "diag_log.h"
#include "memman_api.h"
#include "mem_defs.h"
#include "memman.h"
#include "systemutil_common.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_common.h"
#include "systemitc_internal.h"
#include "systemitc_api.h"

/* SYSTEMITC Memory pool */
static MEMMAN_API_MemoryPoolHandle* f_SYSTEMITC_pool;
/* Component id for debug logs */
static uint8_t                      f_itc_logging_id;
/* itc initialization should happen only once */
static uint32_t                     f_itc_init_flag = 0;

/* To implement watchdog timer in DSA MOCK */
uint32_t    watchdog_count = 0;

/*******************************STATIC FUNCTIONS*******************************/
static SYSTEM_STATUS SYSTEMITC_InitDiag(void);
static void MemNodePush(FREE_LIST *self, void *linkable);
static void *MemNodePop(FREE_LIST *self);
static void InitQueueNodes(void);
static void InitMsgNodes(void);

/******************************************************************************/

/* free queue nodes list */
FREE_LIST free_queue_nodes =
{
    MemNodePush,
    MemNodePop,
    NULL,
    0U
};

/* free msg nodes list */
FREE_LIST free_msg_nodes =
{
    MemNodePush,
    MemNodePop,
    NULL,
    0U
};

/******************************************************************************/

/*===========================================================================*/
/**
 * \brief SYSTEMITC_InitDiag
 *
 * \param[in] void.
 * \return #DIAG_LOG_STATUS_SUCCESS - Diag registered successfully.
 * \return #DIAG_LOG_STATUS_FAILURE - Failed to register.
 *
 */
/*===========================================================================*/
static SYSTEM_STATUS SYSTEMITC_InitDiag(void)
{
    SYSTEM_STATUS status = DIAG_LOG_STATUS_SUCCESS;
    /* flag to check diag initialization status */
    static bool   itc_diag_initialized = false ;
    uint32_t      itc_logging_id = SYSTEMITC_COMP_ID;
    if( !itc_diag_initialized )
    {
        status = DIAG_LOG_RegisterTraceSegment(
                                        (const char*)"CMCF_Systemitc",
                                        0U,
                                        NULL,
                                        &itc_logging_id );
        if( status == DIAG_LOG_STATUS_SUCCESS )
        {
            itc_diag_initialized = true;
            f_itc_logging_id = (uint8_t)itc_logging_id;
        }
    }
    return (status);
}

/*===========================================================================*/
/**
 * \brief Returns the SYSTEMITC version string.
 * Retrieves the standard component version string, whose length cannot
 * exceed COMPONENT_MAX_VERSION_STRING_LENGTH.
 *
 * \param[out] pStaticVersionString null terminated version string.
 *
 * \retval #SYSTEMITC_OK
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMITC_GetVersionString(char *pStaticVersionString)
{
    SYSTEM_STATUS status = SYSTEMITC_NOT_OK;

    DIAG_DECLARE_FUNCTION("SYSTEMITC_GetVersionString");
    if (pStaticVersionString == NULL )
    {
        DIAG_LOG_ERROR(f_itc_logging_id, ("NULL Pointer passed - Aborting"));
        status = SYSTEMITC_ERR_PARAMETER;
    }
    else
    {
        /* Return the version string constant */
        CREATE_VERSION_STRING(SYSTEMITC_COMPONENT_NAME,__DATE__,
                              SYSTEMITC_VERSION_STR, pStaticVersionString);
        status = SYSTEMITC_OK;
    }
    return (status);
}

/*===========================================================================*/
/**
 *  \brief MemNodePush
 *         Pushes current object onto a free list.
 *
 *  \param[in] Free list object and current object pointers.
 *
 *  \retval    Nothing.
 */
/*===========================================================================*/
static void MemNodePush(FREE_LIST *self, void *linkable)
{
    ((LINKABLE *)linkable)->next = self->top;
    self->top = linkable;
    self->item_count += 1U;
    return;
}

/*===========================================================================*/
/**
 *  \brief MemNodePop
 *         Pops top object from a free list
 *
 *  \param[in] Free list object pointer.
 *
 *  \retval    Pointer to popped object.
 */
/*===========================================================================*/
static void *MemNodePop(FREE_LIST *self)
{
    LINKABLE *linkable = NULL;

    DIAG_DECLARE_FUNCTION("MemNodePop");
    DIAG_LOG_FN_ENTRY(f_itc_logging_id);

    if ( self->item_count == 0U )
    {
        DIAG_LOG_WARN(f_itc_logging_id, ("No more memory"));
    }
    else
    {
        linkable = self->top;
        self->top = linkable->next;
        linkable->next = NULL;
        self->item_count -= 1U;
    }
    return (linkable);
}

/*===========================================================================*/
/**
 *  \brief  InitQueueNodes
 *          Initialises the memory node list
 *
 *  \param[in]  None.
 *  \retval     Nothing.
 */
/*===========================================================================*/
static void InitQueueNodes(void)
{
    uint8_t                   cnt = 0U;
    SYSTEMITC_INTERNAL_QUEUE* ITC_QUEUE = NULL;
    MEMMAN_API_Handle*        mem_handle = NULL;

    DIAG_DECLARE_FUNCTION("InitQueueNodes");
    DIAG_LOG_FN_ENTRY(f_itc_logging_id);

    do
    {
        DIAG_LOG_FN_ENTRY(f_itc_logging_id);

        mem_handle = MEMMAN_API_AllocStaticP(f_SYSTEMITC_pool, ITC_QUEUE_PARTITION_SIZE);
        if(NULL == mem_handle)
        {
            DIAG_LOG_ERROR(f_itc_logging_id, ("Memory allocation failed"));
            break;
        }

        ITC_QUEUE = (SYSTEMITC_INTERNAL_QUEUE *)mem_handle;

        for (cnt = 0U; cnt < CMCF_ITC_MAX_NUM_OF_QUEUES; cnt++)
        {
            (*free_queue_nodes.Push)(&free_queue_nodes, &ITC_QUEUE[cnt]);
        }

    }while(false);

    return;
}

/*===========================================================================*/
/**
 *  \brief  InitMsgNodes
 *          Initialises the memory node list
 *
 *  \param[in]  None.
 *  \retval     Nothing.
 */
/*===========================================================================*/
static void InitMsgNodes(void)
{
    uint16_t                     cnt = 0U;
    SYSTEMITC_INTERNAL_MESSAGE*  ITC_MSG = NULL;
    MEMMAN_API_Handle*           mem_handle = NULL;

    DIAG_DECLARE_FUNCTION("InitMsgNodes");
    do
    {
        DIAG_LOG_FN_ENTRY(f_itc_logging_id);

        mem_handle = MEMMAN_API_AllocStaticP(f_SYSTEMITC_pool,
                                                ITC_MSG_PARTITION_SIZE);
        if(NULL == mem_handle)
        {
            DIAG_LOG_ERROR(f_itc_logging_id, ("Memory allocation failed"));
            break;
        }
        ITC_MSG = (SYSTEMITC_INTERNAL_MESSAGE *)mem_handle;

        for (cnt = 0U;
             cnt < (CMCF_ITC_MAX_NUM_OF_QUEUES * CMCF_ITC_MAX_NUM_OF_MSGS_PER_QUEUE);
             cnt++)
        {
            (*free_msg_nodes.Push)(&free_msg_nodes, &ITC_MSG[cnt]);

        }

    }while(false);

    return;
}

/*===========================================================================*/
/**
 * \brief Initialise SYSTEMITC's interface API.
 * Initialises SYSTEMITC's interface API.
 *
 * \retval #SYSTEMITC_OK
 * \retval #SYSTEMITC_NOT_OK
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMITC_API_Init(void)
{
    SYSTEM_STATUS status = SYSTEMITC_OK;
    uint32_t      systemitc_partition_size = ITC_QUEUE_PARTITION_SIZE +
                                             ITC_MSG_PARTITION_SIZE +
                                             ITC_MSG_DATA_PARTITION_SIZE;
    (void)SYSTEMITC_InitDiag();

    if(0 == f_itc_init_flag)
    {
        (void)MEMMAN_API_Init();

        status = MEMMAN_API_MemoryPoolCreateFixedSizeP(&f_SYSTEMITC_pool,
                                                "SYSTEMITC_POOL",
                                                NULL,
                                                systemitc_partition_size);
        if (status == MEMMAN_API_STATUS_OK)
        {
            InitQueueNodes();
            InitMsgNodes();
            f_itc_init_flag++;
            status = SYSTEMITC_OK;
        }
        else
        {
            status = SYSTEMITC_NOT_OK;
        }

    }
    else
    {
        f_itc_init_flag++;
    }
    return (status);
}

/*===========================================================================*/
/**
 * \brief Terminate SYSTEMITC's interface API.
 *
 * \retval #SYSTEMITC_OK
 * \retval #SYSTEMITC_NOT_OK
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMITC_API_Term(void)
{
    if (0 == f_itc_init_flag)
    {
        return (SYSTEMITC_NOT_OK);
    }
    else if(1 == f_itc_init_flag)
    {
        (void)MEMMAN_API_MemoryPoolDestroyP(f_SYSTEMITC_pool);
        (void)MEMMAN_API_Term();
        f_itc_init_flag = 0;
    }
    else
    {
        f_itc_init_flag--;
    }

    return (SYSTEMITC_OK);
}

/*===========================================================================*/
/**
 * \brief Create an event queue.
 *       Initialise an event queue structure with a given name.
 *
 * \param[out] qhandle Pointer to the structure to be used to access the queue.
 *
 * \retval SYSTEMITC_OK, SYSTEMITC_ERR_PARAMETER or SYSTEMITC_NOT_OK.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMITC_API_CreateEventQueue (
                        SYSTEMITC_API_QUEUE *qhandle )
{
    SYSTEM_STATUS             status = SYSTEMITC_NOT_OK;
    SYSTEMITC_INTERNAL_QUEUE* internal_qhandle = NULL;

    DIAG_DECLARE_FUNCTION("SYSTEMITC_API_CreateEventQueue");
    do
    {
        DIAG_LOG_FN_ENTRY(f_itc_logging_id);

        if(0 == f_itc_init_flag)
        {
            DIAG_LOG_INFO(f_itc_logging_id, ("ITC module not initialized"));
            break;
        }

        if(qhandle == NULL)
        {
            status = SYSTEMITC_ERR_PARAMETER;
            DIAG_LOG_ERROR(f_itc_logging_id, ("Invalid input"));
            break;
        }

        internal_qhandle = (*free_queue_nodes.Pop)(&free_queue_nodes);
        if(NULL != internal_qhandle)
        {
            internal_qhandle->first = NULL;
            internal_qhandle->last = NULL;
            internal_qhandle->payload = NULL;
            internal_qhandle->fSem = (void *)OSSemCreate(0U);
            status = SYSTEMUTIL_THR_MutexInit(&(internal_qhandle->fMutex), NULL, NULL);
            if( status == SYSTEMUTIL_STATUS_OK )
            {
                /*
                 * assign internal queue handle to client qhandle->pid.
                 * remaining fields are not used (invalid) for evolution.
                 */

                qhandle->pid = (uint32_t)internal_qhandle;
                status = SYSTEMITC_OK;
            }
        }

        DIAG_LOG_FN_EXIT(f_itc_logging_id, status);

    }while(false);

    return (status);
}

/*===========================================================================*/
/**
 * \brief Post an event to an event queue.
 *        Posts an event to an event queue and returns immediately.
 *        The event can be retrieved from the queue with SYSTEMITC_API_ReadEvent().
 *
 * \param[in] qhandle     Pointer to a queue structure.
 * \param[in] event       The event tag.
              Reappears as the event parameter to SYSTEMITC_API_ReadEvent().
 * \param[in] payload     The payload of the event.
 * \param[in] payloadsize The length of the payload in bytes.
 *            Must be less than or equal to SYSTEMITC_API_MAX_PAYLOAD_SIZE.
 *
 * \retval SYSTEMITC_OK, SYSTEMITC_NOT_OK or SYSTEMITC_ERR_PARAMETER.
 *
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMITC_API_PostEvent (
                        SYSTEMITC_API_QUEUE *api_qhandle,
                        uint32_t event,
                        const void *payload,
                        uint32_t payloadsize )
{
    SYSTEM_STATUS               status = SYSTEMITC_NOT_OK;
    SYSTEMITC_INTERNAL_QUEUE*   qhandle = NULL;
    SYSTEMITC_INTERNAL_MESSAGE* tempMsgInfo = NULL;
    MEMMAN_API_Handle*          mem_handle = NULL;

    DIAG_DECLARE_FUNCTION("SYSTEMITC_API_PostEvent");
    DIAG_LOG_FN_ENTRY(f_itc_logging_id);

    do
    {
        if(0 == f_itc_init_flag)
        {
            DIAG_LOG_ERROR(f_itc_logging_id, ("ITC module not initialized"));
            break;
        }

        if(api_qhandle == NULL)
        {
            status = SYSTEMITC_ERR_PARAMETER;
            DIAG_LOG_ERROR(f_itc_logging_id, ("Invalid input"));
            break;
        }

        qhandle = (SYSTEMITC_INTERNAL_QUEUE*)api_qhandle->pid;
        tempMsgInfo = (*free_msg_nodes.Pop)(&free_msg_nodes);
        if(tempMsgInfo == NULL)
        {
            DIAG_LOG_ERROR(f_itc_logging_id, ("Memory allocation failed"));
            break;
        }
        tempMsgInfo->msg_ev    = event;
        tempMsgInfo->size = payloadsize;
        tempMsgInfo->next = NULL;
        /*
         * To avoid fragmentation,
         * If msg size is greater than ITC_MIN_MSG_DATA_SIZE
         * go for dynamic memory allocation.
         * Else, use static buffer.
         *
         */
        if(payloadsize > ITC_MIN_MSG_DATA_SIZE)
        {
            mem_handle = MEMMAN_API_AllocStaticP(f_SYSTEMITC_pool, payloadsize);
            if(NULL == mem_handle)
            {
                DIAG_LOG_ERROR(f_itc_logging_id, ("Memory allocation failed"));
                break;
            }

            tempMsgInfo->data = (uint8_t *)mem_handle;
            tempMsgInfo->mem_handle = mem_handle;
        }
        else
        {
            DIAG_LOG_INFO(f_itc_logging_id, ("Using static buffer"));
            tempMsgInfo->data = &tempMsgInfo->data_static[0];
        }

        memcpy(tempMsgInfo->data, payload, payloadsize);
#if 0
        DIAG_LOG_INFO(f_itc_logging_id, ("Event: 0x%X Payload Size: 0x%X Data: 0x%X",
            tempMsgInfo->msg_ev,
            tempMsgInfo->size,
            tempMsgInfo->data));
        while (payloadsize > 0)
        {
            DIAG_LOG_INFO(f_itc_logging_id, ("Payload: 0x%02X ",
            tempMsgInfo->data[payloadsize-1]));
            payloadsize--;
        }
#endif
        (void)SYSTEMUTIL_THR_MutexLock(&(qhandle->fMutex));
        if(qhandle->first == NULL)
        {
            qhandle->first = tempMsgInfo;
            qhandle->last = tempMsgInfo;
        }
        else
        {
            (qhandle->last)->next = tempMsgInfo;
            qhandle->last = tempMsgInfo;
        }
#if 0
        DIAG_LOG_INFO(f_itc_logging_id, ("Event: 0x%X Payload Size: 0x%X Data: 0x%X",
            tempMsgInfo->msg_ev,
            tempMsgInfo->size,
            tempMsgInfo->data));
#endif
        (void)SYSTEMUTIL_THR_MutexUnlock(&(qhandle->fMutex));
        (void)OSSemPost((OS_EVENT *)qhandle->fSem);
        status = SYSTEMITC_OK;

    }while(false);

    DIAG_LOG_FN_EXIT(f_itc_logging_id, status);
    return (status);
}

/*===========================================================================*/
/**
 * \brief Wait for an event to be posted onto an event queue.
 *        Waits until an event appears on the event queue or
 *        an optional timeout occurs.
 *
 * \param[in] qhandle Pointer to a queue structure.
 * \param[in] timeout The length of time in millisec to wait before timing out.
 *            Use #SYSTEMITC_API_PEND_FOREVER to wait indefinitely.
 *
 * \retval #SYSTEMITC_OK
 * \retval #SYSTEMITC_TIMEOUT
 * \retval #SYSTEMITC_NOT_OK
 * \retval #SYSTEMITC_ERR_PARAMETER
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMITC_API_PendEvent (
                        SYSTEMITC_API_QUEUE *api_qhandle,
                        int32_t timeout )
{
    SYSTEM_STATUS             status = SYSTEMITC_NOT_OK;
    SYSTEMITC_INTERNAL_QUEUE* qhandle = NULL;
    uint8_t                   err = 0U;
    uint16_t                  ucos_timeout = (uint16_t)timeout;

    DIAG_DECLARE_FUNCTION("SYSTEMITC_API_PendEvent");
    do
    {
        DIAG_LOG_FN_ENTRY(f_itc_logging_id);

        if(0 == f_itc_init_flag)
        {
            DIAG_LOG_INFO(f_itc_logging_id, ("ITC module not initialized"));
            break;
        }

        if(api_qhandle == NULL)
        {
            status = SYSTEMITC_ERR_PARAMETER;
            DIAG_LOG_ERROR(f_itc_logging_id, ("Invalid input"));
            break;
        }

        qhandle =(SYSTEMITC_INTERNAL_QUEUE *) api_qhandle->pid;
        if(timeout == SYSTEMITC_API_PEND_FOREVER)
        {
            /* In ucos if timeout is 0, the task will wait
             * until the resource becomes available or the event occurs.
             * so, SYSTEMITC_API_PEND_FOREVER is mapped to OS_NO_TIMEOUT.
             */
            ucos_timeout = OS_NO_TIMEOUT;
        }
        OSSemPend((OS_EVENT *)qhandle->fSem, ucos_timeout, &err);
        if (err != OS_NO_ERR)
        {
            DIAG_LOG_FATAL(f_itc_logging_id, ("OSSemPend failed"));
            break;
        }
        (void)SYSTEMUTIL_THR_MutexLock(&(qhandle->fMutex));
        if(qhandle->payload != NULL)
        {
            if(qhandle->payload->size > ITC_MIN_MSG_DATA_SIZE)
            {
                if(MEMMAN_API_FreeStaticP(f_SYSTEMITC_pool,
                      qhandle->payload->mem_handle) != MEMMAN_API_STATUS_OK)
                {
                    DIAG_LOG_WARN(f_itc_logging_id,
                                ("Failed to free payload structure 0x%X",
                                 qhandle->payload->mem_handle));
                }

            }
            memset(qhandle->payload, 0, sizeof(SYSTEMITC_INTERNAL_MESSAGE));
            (*free_msg_nodes.Push)(&free_msg_nodes, qhandle->payload);
            qhandle->payload = NULL;
        }
        if(qhandle->first != NULL)
        {
            qhandle->payload = qhandle->first;
            qhandle->first =(qhandle->first)->next;
        }

        /* Incresase the watchdog timer */
        watchdog_count++;

        (void)SYSTEMUTIL_THR_MutexUnlock(&(qhandle->fMutex));
        status = SYSTEMITC_OK;

        DIAG_LOG_FN_EXIT(f_itc_logging_id, status);

    }while(false);

    return (status);
}

/*===========================================================================*/
/**
 * \brief Retrieve an event and its payload from the event queue,
 *        return status #SYSTEMITC_NOT_OK if the queue is empty.
 *        When an event has been posted to a queue with
 *        #SYSTEMITC_API_PostEvent() the event identifier posted
 *        and the attached payload can be retrieved with this function.
 *
 * \param[in]  qhandle  Pointer to the queue structure.
 * \param[out] event   The tag of the event that was posted.
 *             Can be used to differentiate between different event types.
 * \param[out] payload Should point to a buffer of up to
 *            #SYSTEMITC_API_MAX_PAYLOAD_SIZE bytes where the payload will be placed.
 *
 * \param[in,out] payloadsize Input the maximum length of the payload;
 *                Returns the actual length of the payload.
 *                If the message is longer than the specified length it will
 *                be discarded and #SYSTEMITC_ERR_PARAMETER will be returned.
 * \retval #SYSTEMITC_OK
 * \retval #SYSTEMITC_ERR_PARAMETER
 * \retval #SYSTEMITC_NOT_OK
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMITC_API_ReadEvent (
                        SYSTEMITC_API_QUEUE *api_qhandle,
                        uint32_t *event,
                        void *payload,
                        uint32_t *payloadsize )
{
    SYSTEM_STATUS               status = SYSTEMITC_ERR_PARAMETER;
    SYSTEMITC_INTERNAL_QUEUE*   qhandle = NULL;
    SYSTEMITC_INTERNAL_MESSAGE* tempMsgInfo = NULL;

    DIAG_DECLARE_FUNCTION("SYSTEMITC_API_ReadEvent");
    do
    {
        DIAG_LOG_FN_ENTRY(f_itc_logging_id);

        if(0 == f_itc_init_flag)
        {
            DIAG_LOG_INFO(f_itc_logging_id, ("ITC module not initialized"));
            break;
        }

        if((api_qhandle == NULL)||(event == NULL)||
           (payload == NULL)||(payloadsize == NULL))
        {
            DIAG_LOG_ERROR(f_itc_logging_id, ("Invalid input"));
            break;
        }

        qhandle =(SYSTEMITC_INTERNAL_QUEUE *) api_qhandle->pid;
        (void)SYSTEMUTIL_THR_MutexLock(&(qhandle->fMutex));

        tempMsgInfo = qhandle->payload;
#if 0
        DIAG_LOG_INFO(f_itc_logging_id, ("Event: 0x%X Payload Size: 0x%X Data: 0x%X",
            tempMsgInfo->msg_ev,
            tempMsgInfo->size,
            tempMsgInfo->data));
#endif
        if(tempMsgInfo == NULL)
        {
            DIAG_LOG_FATAL(f_itc_logging_id, ("Failed to read"));
            break;
        }
        if(tempMsgInfo->size > *payloadsize)
        {
            memcpy(payload, tempMsgInfo->data, *payloadsize);
        }
        else
        {
            memcpy(payload, tempMsgInfo->data, tempMsgInfo->size);
        }
        *payloadsize = tempMsgInfo->size;
        *event = tempMsgInfo->msg_ev;

        if(tempMsgInfo->size > ITC_MIN_MSG_DATA_SIZE)
        {
            {
                if(MEMMAN_API_FreeStaticP(f_SYSTEMITC_pool,
                   tempMsgInfo->mem_handle) != MEMMAN_API_STATUS_OK)
                {
                    DIAG_LOG_WARN(f_itc_logging_id,
                    ("Failed to free payload structure 0x%X",
                    tempMsgInfo->mem_handle));
                }
            }
        }
#if 0
        DIAG_LOG_INFO(f_itc_logging_id, ("Event: 0x%X Payload Size: 0x%X Data: 0x%X",
            *event,
            *payloadsize,
            tempMsgInfo->data));
        while (tempMsgInfo->size > 0)
        {
            DIAG_LOG_INFO(f_itc_logging_id, ("Payload: 0x%02X ",
            ((uint8_t *)payload)[tempMsgInfo->size-1]));
            DIAG_LOG_INFO(f_itc_logging_id, ("Static Payload: 0x%02X ",
            tempMsgInfo->data_static[tempMsgInfo->size-1]));
            tempMsgInfo->size--;
        }
#endif
        memset(tempMsgInfo, 0, sizeof(SYSTEMITC_INTERNAL_MESSAGE));
        (*free_msg_nodes.Push)(&free_msg_nodes, tempMsgInfo);
        tempMsgInfo = NULL;
        qhandle->payload = NULL;
        status = SYSTEMITC_OK;
        (void)SYSTEMUTIL_THR_MutexUnlock(&(qhandle->fMutex));

        DIAG_LOG_FN_EXIT(f_itc_logging_id, status);

    }while(false);

    return (status);
}

/*===========================================================================*/
/** \brief Destroy an event queue. stub for evolution.
 * \param[in] qhandle Pointer to the structure to be destroyed.
 * \retval #SYSTEMITC_OK
 */
/*===========================================================================*/
SYSTEM_STATUS SYSTEMITC_API_DeleteEventQueue(const SYSTEMITC_API_QUEUE *qhandle)
{
    return(SYSTEMITC_OK);
}


