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
*  Project Name        : PPM
*  Task/Module Name    : Task interfaces prototypes
*  File Name           : ppm_task.h
*  Author              : Dilip Kumar
*  Originated          :
*
*  Description         : PPM Task interfaces.prototypes.
*
******************************************************************************/

#ifndef _PPM_TASK_H_
#define _PPM_TASK_H_

typedef PPM_INT_STATUS (*PPM_EVENT_BASE_HANDLER)(
                        uint32_t     event,
                        const void*  payload,
                        uint32_t     payload_length);

/* @brief : This function will create PPM Queue */
PPM_INT_STATUS PPM_CreateQueue(void);

/* @brief : This function will destroy already created PPM Queue */
PPM_INT_STATUS PPM_DestroyQueue(void);

/* @brief : This function will create PPM task. */
PPM_INT_STATUS PPM_CreateTask(void);

/* @brief : This function will destroy already created PPM task. */
PPM_INT_STATUS PPM_DestroyTask(void);

/* @brief : This function will post event to PPM task. */
PPM_INT_STATUS PPM_PostEventToPPMTask(
                                uint32_t                        event,
                                const void*                     payload,
                                uint32_t                        payload_length);

/* @brief : Post an external event to PPM task */
PPM_INT_STATUS PPM_PostExtEvent(uint32_t                        event,
                                const void                     *payload,
                                uint32_t                        pl_length);

/* @brief : This function will register PPM event handlers. */
PPM_INT_STATUS PPM_RegisterEventBaseHandlers(
                                uint32_t                        event_base,
                                PPM_EVENT_BASE_HANDLER          event_base_handler);

#endif /* _PPM_TASK_H_ */
