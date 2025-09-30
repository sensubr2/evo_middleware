/*****************************************************************************
*  Copyright (c) 2011  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     		: Evolution
*  Task/Module Name 		: Remote UI Manager
*  File Name        		: rum.h
*  Author           		: Sujit P
*  Originated       		:
*
*  Description      		:  Header file with data structures and calls internal to Remote Ui Manager
*
******************************************************************************/
/** @addtogroup RUM_API
  * @{
  */

#ifndef RUM_H
#define RUM_H

#include <stdint.h>
#include "system_common.h"

#define RUM_API 0U

#ifndef RUM_COMP_ID
#define RUM_COMP_ID 0x64
#endif



/******************************************************************************
###############################################################################
#                               Enumerations Section.                         #
###############################################################################
******************************************************************************/
/*! \ingroup api rum_enums
 * @{
 */

/*!
 *  \brief  This enumerates the run levels of RUM.
 */
typedef enum RUM_RUN_LEVEL_Tag
{
    RUM_RUN_LEVEL_START = 	0,      /*!< Not to be used by client, It's only to
                                      				validate the user input. */

    RUM_RUN_LEVEL_INITIALISE = 1, /*!< 1. This run level initializes the
                                      internal data structures of the RUM
                                      component. */

    RUM_RUN_LEVEL_PREPARE = 2,    /*!< 2. This run level will create the required
                                      resources for RUM like semaphores, queues
                                      and task. */

    RUM_RUN_LEVEL_ACTIVE = 3,     /*!< 3. In this run level, RUM start the service */

    RUM_RUN_LEVEL_PVR = 4,        /*!< 4. To enable XTV File System . Not used*/

    RUM_RUN_LEVEL_STANDBY = 5,    /*!< 5. Not in use. Reserved for future. */

    RUM_RUN_LEVEL_SHUTDOWN = 6,   /*!< 6. This will terminate the RUM and free all resources. Not applicable for evoltuion where we cant
    									kll threads, but providing support*/

    RUM_RUN_LEVEL_END = 0xffff    /*!< Not be used by client, It's only to
                                      validate the user input. */
} RUM_RUN_LEVEL;

/* WARNING SYSTEM_STATUS warning codes */
/** @brief Status returned when the function completed successfully but
  * a non fatal problem has been detected.
  */
/******************************************************************************
     RUM Status codes either return as interface call or posted to client    
******************************************************************************/
#define RUM_API_STATUS_OK (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_API_ID,SEVERITY_NONE,0))
		/*!< @brief Success status for RUM_API */
#define RUM_API_STATUS_PENDING (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_API_ID,SEVERITY_NONE,1))
		/*!< @brief An asynchronous RUM_API action has been started */
#define RUM_API_STATUS_NOT_OK (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_API_ID, SEVERITY_SEVERE,2))
		/*!< @brief Failure status for RUM_API - Generic */
#define RUM_API_STATUS_NOT_INITIALISED (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_API_ID, SEVERITY_SEVERE,3))
		/*!< @brief Failure status for RUM_API - Component not initialised */
#define RUM_API_STATUS_NOT_IMPLEMENTED (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_API_ID, SEVERITY_SEVERE,4))
		/*!< @brief Failure status for RUM_API - not implemented*/
#define RUM_API_STATUS_INVALID_STATE (SYSTEM_MAKE_COMPONENT_STATUS(RUM_COMP_ID, RUM_API_ID, SEVERITY_SEVERE,5))
		/*!< @brief Failure status for RUM_API - Generic */       

/** @brief Function to change the state of the SPM server
  * @param[in] newstate The run level state that the client should change to
  * @param[in] handle An identifier unique to the component being addressed
  * @retval SYSINIT_STATUS_OK RunLevel request was performed correctly.
  * @retval SYSINIT_STATUS_ACTION_NOT_ALLOWED The runlevel newstate is not allowed for the current state.
  * @retval SYSINIT_STATUS_NOT_OK An internal error caused the runLevel to fail.
  */
/******************************************************************************
 *  Function Name : RUM_API_RunLevelRequest
 *****************************************************************************/
/** @brief Function to change the state of the SPM server
  * @param[in] newstate The run level state that the client should change to
  * @param[in] handle An identifier unique to the component being addressed
  * @retval RUM_STATUS_OK RunLevel request was performed correctly.
  * @retval RUM_STATUS_INVALID_STATE The runlevel newstate is not allowed for the current state.
  * @retval RUM_STATUS_NOT_OK An internal error caused the runLevel to fail.
 *****************************************************************************/

SYSTEM_STATUS RUM_API_RunLevelRequest(RUM_RUN_LEVEL   new_run_level,
                        uint32_t        component_handle);


/** @brief Funciton To get the Version String
  * @param[out] NULL Terminated String
  * @retval RUM_API_STATUS_OK
  */
SYSTEM_STATUS RUM_GetVersionString(char* pStaticVersionString);

/******************************************************************************
*  Function Name : RUM_PostEventToRUM
*****************************************************************************/
/*!
*  \brief          This function shall post event to the RUM task, which in turn
*                  would call the event handler registered by RUM during task
*                  create.
*                  This is a synchronous call.
*
*  \param[in]      event - Message event.
*  \param[in]      payload - Payload of the event. This is variable length
*                  parameter size should be specified by payload_size parameter.
*  \param[in]      payload_size - Size of the payload in bytes.
*
*  \return         Returns the status of the request as RUM_STATUS.
*                  Possible values are
*                     RUM_TASK_STATUS_OK - Request executed successfully.
*                     RUM_TASK_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            RUM task was created successfully..
*
*  \post           Middleware shall post event to RUM task along with
*                  given payload.
*
*****************************************************************************/
SYSTEM_STATUS RUM_API_PostEventToRUM (
                    uint32_t    event,
                    void *      payload,
                    uint32_t    payload_size );

#endif /* SPM_H */
