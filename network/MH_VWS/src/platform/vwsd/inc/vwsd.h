/*****************************************************************************
*  Copyright (c) 2015  : CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     		: Evolution
*  Task/Module Name 		: VSOAPI device
*  File Name        		: vwsd.h
*  Author           		: Senthil Nathan D
*  Originated       		:
*
*  Description      		:  Header file with data structures and calls internal to VSO API device
*
******************************************************************************/
/** @addtogroup VWSD_API
  * @{
  */

#ifndef __VWSD_H__
#define __VWSD_H__

#include <stdint.h>
#include "system_common.h"

#define VWSD_API 0U

#ifndef VWSD_COMP_ID
#define VWSD_COMP_ID 103
#endif



/******************************************************************************
###############################################################################
#                               Enumerations Section.                         #
###############################################################################
******************************************************************************/
/*! \ingroup api vwsd_enums
 * @{
 */

/*!
 *  \brief  This enumerates the run levels of VWSD.
 */
typedef enum VWSD_RUN_LEVEL_Tag
{
    VWSD_RUN_LEVEL_START = 	0,      /*!< Not to be used by client, It's only to
                                      				validate the user input. */

    VWSD_RUN_LEVEL_INITIALISE = 1, /*!< 1. This run level initializes the
                                      internal data structures of the VWSD
                                      component. */

    VWSD_RUN_LEVEL_PREPARE = 2,    /*!< 2. This run level will create the required
                                      resources for VWSD like semaphores, queues
                                      and task. */

    VWSD_RUN_LEVEL_ACTIVE = 3,     /*!< 3. In this run level, VWSD start the service */

    VWSD_RUN_LEVEL_PVR = 4,        /*!< 4. To enable XTV File System . Not used*/

    VWSD_RUN_LEVEL_STANDBY = 5,    /*!< 5. Not in use. Reserved for future. */

    VWSD_RUN_LEVEL_SHUTDOWN = 6,   /*!< 6. This will terminate the VWSD and free all resources. Not applicable for evoltuion where we cant
    									kll threads, but providing support*/

    VWSD_RUN_LEVEL_END = 0xffff    /*!< Not be used by client, It's only to
                                      validate the user input. */
} VWSD_RUN_LEVEL;

/* WARNING SYSTEM_STATUS warning codes */
/** @brief Status returned when the function completed successfully but
  * a non fatal problem has been detected.
  */
/******************************************************************************
     VWSD Status codes either return as interface call or posted to client    
******************************************************************************/
#define VWSD_API_STATUS_OK (SYSTEM_MAKE_COMPONENT_STATUS(VWSD_COMP_ID, VWSD_API_ID,SEVERITY_NONE,0))
		/*!< @brief Success status for VWSD_API */
#define VWSD_API_STATUS_PENDING (SYSTEM_MAKE_COMPONENT_STATUS(VWSD_COMP_ID, VWSD_API_ID,SEVERITY_NONE,1))
		/*!< @brief An asynchronous VWSD_API action has been started */
#define VWSD_API_STATUS_NOT_OK (SYSTEM_MAKE_COMPONENT_STATUS(VWSD_COMP_ID, VWSD_API_ID, SEVERITY_SEVERE,2))
		/*!< @brief Failure status for VWSD_API - Generic */
#define VWSD_API_STATUS_NOT_INITIALISED (SYSTEM_MAKE_COMPONENT_STATUS(VWSD_COMP_ID, VWSD_API_ID, SEVERITY_SEVERE,3))
		/*!< @brief Failure status for VWSD_API - Component not initialised */
#define VWSD_API_STATUS_NOT_IMPLEMENTED (SYSTEM_MAKE_COMPONENT_STATUS(VWSD_COMP_ID, VWSD_API_ID, SEVERITY_SEVERE,4))
		/*!< @brief Failure status for VWSD_API - not implemented*/
#define VWSD_API_STATUS_INVALID_STATE (SYSTEM_MAKE_COMPONENT_STATUS(VWSD_COMP_ID, VWSD_API_ID, SEVERITY_SEVERE,5))
		/*!< @brief Failure status for VWSD_API - Generic */       

/******************************************************************************
 *  Function Name : VWSD_API_RunLevelRequest
 *****************************************************************************/
/** @brief Function to change the state of the VWS Device
  * @param[in] newstate The run level state that the client should change to
  * @param[in] handle An identifier unique to the component being addressed
  * @retval VWSD_STATUS_OK RunLevel request was performed correctly.
  * @retval VWSD_STATUS_INVALID_STATE The runlevel newstate is not allowed for the current state.
  * @retval VWSD_STATUS_NOT_OK An internal error caused the runLevel to fail.
 *****************************************************************************/

SYSTEM_STATUS VWSD_API_RunLevelRequest(VWSD_RUN_LEVEL   new_run_level,
                        uint32_t        component_handle);


/** @brief Funciton To get the Version String
  * @param[out] NULL Terminated String
  * @retval VWSD_API_STATUS_OK
  */
SYSTEM_STATUS VWSD_GetVersionString(char* pStaticVersionString);

/******************************************************************************
*  Function Name : VWSD_PostEventToVWSD
*****************************************************************************/
/*!
*  \brief          This function shall post event to the VWSD task, which in turn
*                  would call the event handler registered by VWSD during task
*                  create.
*                  This is a synchronous call.
*
*  \param[in]      event - Message event.
*  \param[in]      payload - Payload of the event. This is variable length
*                  parameter size should be specified by payload_size parameter.
*  \param[in]      payload_size - Size of the payload in bytes.
*
*  \return         Returns the status of the request as VWSD_STATUS.
*                  Possible values are
*                     VWSD_TASK_STATUS_OK - Request executed successfully.
*                     VWSD_TASK_STATUS_NOT_OK - Unknown error occurred
*
*  \pre            VWSD task was created successfully..
*
*  \post           Middleware shall post event to VWSD task along with
*                  given payload.
*
*****************************************************************************/
SYSTEM_STATUS VWSD_API_PostEventToVWSD (
                    uint32_t    event,
                    void *      payload,
                    uint32_t    payload_size );

SYSTEM_STATUS VWSD_API_SetVideoScapeURL(void);


#endif /* __VWSD_H__ */
