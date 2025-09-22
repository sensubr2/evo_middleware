/*
Copyright (c) NDS Limited 2006

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the license that you have entered into with NDS Limited.
Use of this material without an express license from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

/*
*********************************************************************
Revision Properties:
--------------------
$User:$
$Revision:$
$Date:$
$Activity:$
$Comments:$
*********************************************************************
*/

#ifndef MSL_SRV_H_
#define MSL_SRV_H_

/*****************************************************************************\
Include files
\*****************************************************************************/
#include "system_common_avds.h"
#include "systemutil_ctx.h"
#include <time.h>

/*****************************************************************************\
Definition
\*****************************************************************************/
#define MSL_COMP_ID		(451)
#define MSL_IF_COMMON	(1)

/** @brief MSL SRV return statuses */
#define MSL_SRV_STATUS_OK			  (SYSTEM_MAKE_COMPONENT_STATUS(MSL_COMP_ID, MSL_IF_COMMON, SEVERITY_NONE, 0)) /*!< @brief Success */
#define MSL_SRV_STATUS_NOT_OK		  (SYSTEM_MAKE_COMPONENT_STATUS(MSL_COMP_ID, MSL_IF_COMMON, SEVERITY_SEVERE, 1)) /*!< @brief fail */
#define MSL_SRV_STATUS_NOT_INITED	  (SYSTEM_MAKE_COMPONENT_STATUS(MSL_COMP_ID, MSL_IF_COMMON, SEVERITY_SEVERE, 2)) /*!< @brief not initialized  */
#define MSL_SRV_STATUS_ALREADY_INITED (SYSTEM_MAKE_COMPONENT_STATUS(MSL_COMP_ID, MSL_IF_COMMON, SEVERITY_SEVERE, 3)) /*!< @brief Already initialized  */

#define MSL_SRV_DEFAULT_TIME_RANGE	(60)
#define MSL_SRV_DEFAULT_TIME_OUT	(60)

#define MSL_PROFILER(FUNC_NAME) MSL_SRV_Profiler(FUNC_NAME)

extern SYSTEMUTIL_CTX_Context g_MSL_Context;


#define MSL_CHECK_STATUS(MslSrvDiagSeg,msg,status)  \
    if (! SYSTEM_STATUS_IS_OK(status) ) { \
        DIAG_LOG_ERROR(MslSrvDiagSeg, msg); \
        return MSL_SRV_STATUS_NOT_OK; \
	} \
/*****************************************************************************\
Functions prototypes
\*****************************************************************************/
/*===========================================================================*/
/**  @brief Initialize the service.
*
*
*  @return MSL_SRV_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS MSL_SRV_Init(void);


/*===========================================================================*/
/**  @brief Terminate the service.
*  
*
*  @return MSL_SRV_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS MSL_SRV_Terminate(void);

/*===========================================================================*/
/**  @brief Terminate the service.
*  
*
*  @return MSL_SRV_STATUS_OK if completed successfully, other status value if an error occurred.
*/
SYSTEM_STATUS MSL_SRV_RequestDataReset(void);


#endif /* MSL_SRV_H_ */

