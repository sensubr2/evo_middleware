/******************************************************************************
*                    Copyright (c) Synamedia Limited 2019                     *
*                                                                             *
*             P R O P R I E T A R Y & C O N F I D E N T I A L                 *
*******************************************************************************
    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    Synamedia Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with Synamedia Limited.
    Use of this material without an express license from Synamedia Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*******************************************************************************
*                                                                             *
*  Project Name        :  Vc                                           *
*  Task/Module Name    :  Vc API's
*  File Name           :  VC_api.h
*  Description         :  API's for accessing the module                      *
*..Author              :  Rajesh Siriguppa
*                      :                                                      *
*                                                                             *
*******************************************************************************/

#ifndef _VC_API_H
#define _VC_API_H

#ifdef __cplusplus
extern "C" {            /* Assume C declarations for C++ */
#endif  /* __cplusplus */

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/
#define VC_CFG_FILE_NAME                            "VC.cfg"
#define VC_CONTEXT_PRIORITY                         178
#define VC_CONTEXT_STACK_SIZE                       (8*1024)
#define VAC_DBUS_S_PROXY_TASK_NAME                  "vacDBusTask_srv"
#define VAC_DBUS_C_PROXY_TASK_NAME                  "vacDBusTask_cli"
#define VC_CLI_CONTEXT_THREAD_NAME                  "VC-CLIENT"
#define VC_SER_CONTEXT_THREAD_NAME                  "VC-SERVER"
#define VC_SDK_SER_CONTEXT_THREAD_NAME              "VC-SDK-SERVER"
#define VC_TASK_CONTEXT_THREAD_NAME                 "VC-TASK"



#include "system_common.h"
#include "systemutil_json.h"

#define VC_COMP_ID                           (0xAB)

/* currently byte 1&2 not used, shall be used if required in future */
#define VC_MAKE_ERR_CODE(ERR_VALUE)         ((VC_COMP_ID << 24) | (ERR_VALUE & 0xFF))

#define     VC_STATUS_SUCCESS               (uint32_t)(VC_MAKE_ERR_CODE(0))
#define     VC_STATUS_FAILED                (uint32_t)(VC_MAKE_ERR_CODE(1))
#define     VC_STATUS_INVALID_PARAMS        (uint32_t)(VC_MAKE_ERR_CODE(2))
#define     VC_STATUS_NOT_SUPPORTED         (uint32_t)(VC_MAKE_ERR_CODE(3))
#define     VC_STATUS_NO_MEMORY             (uint32_t)(VC_MAKE_ERR_CODE(4))
#define     VC_STATUS_UNKNOWN_EVENT         (uint32_t)(VC_MAKE_ERR_CODE(5))

#ifdef __cplusplus
 #define EXTERNC extern "C"
 #else
 #define EXTERNC
 #endif


/*******************************************************************************
 *                               typedefs                                      *
 ******************************************************************************/
/* in future, if required change STATUS to uint32_t or uint16_t */
typedef uint32_t VC_STATUS;


/*******************************************************************************
 *  Function Name : Vc_Init
 *  Description   : creates the logging , memory pool , Event queue and Vac task
 *  Parameters    : None
 *  Returns       : VC_STATUS
 ******************************************************************************/
VC_STATUS VC_Init(void);

/*******************************************************************************
*  Function Name : VC_API_Terminate
*  Description   : disables the Vac and deletes the event queue
*                  (as of now Vac_Terminate not used,
*                    so when it is being used need to care of all edge scenarios)
*  Parameters    : none
*  Returns       : VC_STATUS
******************************************************************************/
VC_STATUS Vc_Terminate(void);



#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif /* _VC_API_H */

