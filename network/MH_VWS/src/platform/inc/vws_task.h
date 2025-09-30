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

#ifndef VWS_TASK_H
#define VWS_TASK_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

/** @cond PRIVATE_API */

/** @defgroup VWS_TASK Generic task handler
 * @ingroup VWS_COMMON
 *
 * Provides a generic task handling mechanism
 */

/** @addtogroup VWS_TASK
 * @{
 */

/** @brief VWS task handler function
 *
 *  This is function prototype for VWS task handler that to be
 *  called within multi-thread context
 */
typedef void (*VWS_TASK_HANDLER)(void *data);

/** @brief VWS task manager
 */
struct vws_task_manager
{
    const char *name;   ///< task manager name, must be uniquely defined
    void *priv;         ///< private data for task manager, implementation specific
};

/** @brief Initialize VWS Task Manager
 *
 *  @retval VWS_STATUS_OK
 */
int VWS_TaskManager_Init(struct vws_task_manager *taskMgr);

/** @brief Terminatge VWS Task Manager
 */
void VWS_TaskManager_Term(struct vws_task_manager *taskMgr);

/** @brief Dispatch Task
 *
 *  @param taskMgr     - task manager
 *  @param handler     - handler to be called (in a different thread) to handle task
 *  @param taskData    - task data
 *  @param dataSize    - task data size
 */
int VWS_TaskManager_DispatchTask(struct vws_task_manager *taskMgr,
                                 VWS_TASK_HANDLER handler,
                                 void *taskData,
                                 uint32_t dataSize);

/** @} */

/** @endcond */

#endif /* VWS_TASK_H */
