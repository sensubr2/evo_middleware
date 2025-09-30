/*
 * Copyright (c) Cisco Systems, Inc. 2013
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * Cisco and may not be used except in accordance with the terms of
 * the licence that you have entered into with Cisco.  Use of
 * this material without an express licence from Cisco shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

/* VWS task handling
 */

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "system_common.h"
#include "systemitc_api.h"
#include "vws_common.h"

#include "vwss_private.h"
#include "vwss_diag.h"
#include "vws_thread.h"

#include "vws_thr_pool.h"
#include "vws_task.h"
#include "vws_mem.h"

/* Used to terminate event list */ 
#define VWS_EV_DISPATCH_TASK 0xE0000002u

static void VWS_TaskManager_DispatchTask_Handler(const void *payload, uint32_t payload_size);

/** @brief task manager private data, implemented using thread pool
 */
struct vws_task_manager_private
{
    struct vws_thread_pool *thr_pool;
};

#define VWS_MAX_TASK_DATA_SIZE (SYSTEMITC_API_MAX_PAYLOAD_SIZE - sizeof(VWS_TASK_HANDLER))

struct vws_task_priv
{
    VWS_TASK_HANDLER handler;
    unsigned char data[VWS_MAX_TASK_DATA_SIZE];
};

/** @brief event handler registered with thread pool
 */
static struct vws_handler f_vws_handlers[] =  {
  { VWS_EV_DISPATCH_TASK, VWS_TaskManager_DispatchTask_Handler },
  { VWS_EV_LASTVALUE, NULL }
};

/** @brief Thread pool event callback
 */
static void VWS_TaskManager_DispatchTask_Handler(const void *payload, uint32_t payload_size)
{
    VWSS_DECLARE_FN();

    struct vws_task_priv *task = (struct vws_task_priv*)payload;
    if (task->handler)
    {
        task->handler(task->data);
    }
    else
    {
        VWSS_LOG_ERROR(("Error: no handler defined"));
    }
}

//--------------------------------------------
// Exported functions
//--------------------------------------------

/** @brief Initialize task manager
 */
int VWS_TaskManager_Init(struct vws_task_manager *taskMgr)
{
    struct vws_task_manager_private *task_manager_priv;

    VWSS_DECLARE_FN();

    task_manager_priv = (struct vws_task_manager_private*)VWS_alloc(sizeof(struct vws_task_manager_private));
    if (task_manager_priv == NULL)
    {
        VWSS_LOG_ERROR(("Error: fail to allocate task_manager_priv"));
        return VWS_STATUS_FAILED;
    }

    memset(task_manager_priv, 0, sizeof(struct vws_task_manager_private));

    task_manager_priv->thr_pool = (struct vws_thread_pool*)VWS_alloc(sizeof(struct vws_thread_pool));
    if (task_manager_priv->thr_pool == NULL)
    {
        VWS_free(task_manager_priv);
        VWSS_LOG_ERROR(("Error: fail to allocate thread_pool"));
        return VWS_STATUS_FAILED;
    }

    memset(task_manager_priv->thr_pool, 0, sizeof(struct vws_thread_pool));

    task_manager_priv->thr_pool->name = taskMgr->name;
    task_manager_priv->thr_pool->handlers = f_vws_handlers;

    VWS_ThreadPoolInit(task_manager_priv->thr_pool);

    taskMgr->priv = task_manager_priv;

    return VWS_STATUS_OK;
}

/** @brief Terminate task manager
 */
void VWS_TaskManager_Term(struct vws_task_manager *taskMgr)
{
    VWSS_DECLARE_FN();

    if (taskMgr && taskMgr->priv)
    {
        struct vws_task_manager_private *task_manager_priv = (struct vws_task_manager_private*)taskMgr->priv;
        if (task_manager_priv->thr_pool)
        {
            VWS_ThreadPoolTerm(task_manager_priv->thr_pool);
            VWS_free(task_manager_priv->thr_pool);
        }
        else
        {
            VWSS_LOG_ERROR(("Error: invalid thread pool"));
        }
        VWS_free(task_manager_priv);
        taskMgr->priv = NULL;
    }
    else
    {
        VWSS_LOG_ERROR(("Error: invalid task manager"));
    }
}

/** @brief called by client to dispatch task, the handler function will
 *         be called in one of thread in thread pool
 */
int VWS_TaskManager_DispatchTask(struct vws_task_manager *taskMgr,
                                 VWS_TASK_HANDLER handler,
                                 void *taskData,
                                 uint32_t dataSize)
{
    int status = VWS_STATUS_FAILED;

    VWSS_DECLARE_FN();

    if (taskMgr && taskMgr->priv && taskData && handler)
    {
        struct vws_task_manager_private *task_manager_priv = (struct vws_task_manager_private*)taskMgr->priv;

        if (task_manager_priv->thr_pool)
        {
            struct vws_task_priv task;

            task.handler = handler;

            if (dataSize > sizeof(task.data))
            {
                VWSS_LOG_WARN(("Warning: task data is too big %u > %u", dataSize, sizeof(task.data)));
                dataSize = sizeof(task.data);
            }
            memcpy(task.data, taskData, dataSize);
            
            status = VWS_ThreadPoolPost(task_manager_priv->thr_pool, VWS_EV_DISPATCH_TASK, &task, dataSize + sizeof(task.handler));
        }
        else
        {
            VWSS_LOG_ERROR(("Error: thr_pool = %p", task_manager_priv->thr_pool));
        }
    }
    else
    {
        VWSS_LOG_ERROR(("Error: taskMgr = %p, taskMgr->priv = %p, taskData=%p, handler=%p", taskMgr, taskMgr->priv, taskData, handler));
    }

    return status;
}

