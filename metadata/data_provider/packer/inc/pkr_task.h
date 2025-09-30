/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider
*  Task/Module Name    : Task Interfaces Implementation
*  File Name           : pkr_task.h
*  Author              : Anoop Samar
*  Originated          :
*
*  Description         : Implementation of Task interfaces.
*
******************************************************************************/

#ifndef _DP_TASK_H_
#define _DP_TASK_H_

typedef SYSTEM_STATUS (*DP_EVENT_BASE_HANDLER)(
                        uint32_t     event,
                        const void*  payload,
                        uint32_t     payload_length);

/* @brief : Prototype is caller defined to execute in PKR context */
typedef void (*DP_CALLER_HANDLER)(
                        uint32_t     event,
                        const void*  payload,
                        uint32_t     payload_length);

/* @brief : Payload to process in PKR context */
typedef struct _DP_PKR_PAYLOAD_
{
    DP_CALLER_HANDLER caller_handler;
    void *request_param;
    void *response_param;
} DP_PKR_PAYLOAD;

SYSTEM_STATUS DP_TaskInit(void);

/* @brief : This function will create DP Queue */
SYSTEM_STATUS DP_CreateQueue(void);

/* @brief : This function will destroy already created DP Queue */
SYSTEM_STATUS DP_DestroyQueue(void);

/* @brief : This function will create DP task. */
SYSTEM_STATUS DP_CreateTask(void);

/* @brief : This function will destroy already created DP task. */
SYSTEM_STATUS DP_DestroyTask(void);

/* @brief : This function will post event to DP task. */
SYSTEM_STATUS DP_PostEventToDPTask(
                                uint32_t                        event,
                                const void*                     payload,
                                uint32_t                        payload_length);

/* @brief : This function will register DP event handlers. */
SYSTEM_STATUS DP_RegisterEventBaseHandlers(
                                uint32_t                        event_base,
                                DP_EVENT_BASE_HANDLER          event_base_handler);

#endif /* _DP_TASK_H_ */

