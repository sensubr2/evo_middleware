/*****************************************************************************
*  Copyright (c) 2023  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name       : IRIS-IMPL
*  Task/Module Name   : IRIS-IMPL utils
*  File Name          : iris-impl-util-watchdog.h
*  Author             : Pravin Chenthilkumar
*  Originated         :
*  Description        : This file declares the interface of IRIS-WATCHDOG which
*                       provides a simple watchdog mechanism.
*                       This is derived based on mediastreamer watchdog.cpp
*
******************************************************************************/

#ifndef IRIS_WATCHDOG_H_
#define IRIS_WATCHDOG_H_


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
#include "iris-impl-types.h"


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/

/**
 * @IRIS_WATCHDOG
 *
 *
 * @{
 */


/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/
/*
 * \brief INVALID value for WATCHDOG handle
 */
#define IRIS_IMPL_UTIL_WATCHDOG_HANDLE_INVALID           (-1)

/*
 * \brief WATCHDOG handle
 */
typedef int IRIS_IMPL_UTIL_WATCHDOG_HANDLE;


/******************************************************************************
 *  FUNCTION PROTOTYPES                                                       *
 ******************************************************************************/

/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_WATCHDOG_Init
 ****************************************************************************/
 /*!
 *  \brief          Allocate and initialise resources needed by DAI_WATCHDOG
 *
 *  \param[in]      None
 *  \param[out]     None.
 *
 *  \return         IRIS_IMPL_STATUS_OK if successful
 *                  IRIS_IMPL_STATUS_FAILED for any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_WATCHDOG_Init(void);


/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_WATCHDOG_Term
 ****************************************************************************/
 /*!
 *  \brief          Terminate DAI_WATCHDOG and free all resources
 *
 *  \param[in]      None
 *  \param[out]     None.
 *
 *  \return         IRIS_IMPL_STATUS_OK if successful
 *                  IRIS_IMPL_STATUS_FAILED for any errors
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_WATCHDOG_Term(void);


/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_WATCHDOG_Register
 ****************************************************************************/
 /*!
 *  \brief          Registers a new WATCHDOG
 *
 *  \param[in]      p_watchdog_name  - name to print in WATCHDOG warning/error
 *  \param[in]      op_warn_timeout  - time from BeginOp after which a WARN
 *                                     is printed if EndOp not called.
 *  \param[in]      op_error_timeout - time from BeginOp after which a ERROR
 *                                     is printed if EndOp not called.
 *
 *  \param[out]     p_handle         - handle of registered watchdog if success
 *
 *  \return         IRIS_IMPL_STATUS_OK if successful
 *                  IRIS_IMPL_STATUS_NO_SPACE if max watchdogs reached
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_WATCHDOG_Register(const char* p_watchdog_name,
                                        int op_warn_timeout,
                                        int op_error_timeout,
                                        IRIS_IMPL_UTIL_WATCHDOG_HANDLE *p_handle);


/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_WATCHDOG_UnRegister
 ****************************************************************************/
 /*!
 *  \brief          Unregister previously registered WATCHDOG
 *
 *  \param[in]      handle - watchdog handle returned by IRIS_IMPL_UTIL_WATCHDOG_Register
 *  \param[out]     None.
 *
 *  \return         IRIS_IMPL_STATUS_OK if successful
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_IMPL_UTIL_WATCHDOG_UnRegister(IRIS_IMPL_UTIL_WATCHDOG_HANDLE handle);


/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_WATCHDOG_BeginOp
 ****************************************************************************/
 /*!
 *  \brief          Called by client before starting a blocking operation.
 *                  If EndOp is not called before warn
 *
 *  \param[in]      handle - watchdog handle returned by IRIS_IMPL_UTIL_WATCHDOG_Register
 *  \param[out]     None.
 *
 *  \return         None.
 *
 *****************************************************************************/
void IRIS_IMPL_UTIL_WATCHDOG_BeginOp(IRIS_IMPL_UTIL_WATCHDOG_HANDLE handle, const char* p_op_name);


/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_WATCHDOG_EndOp
 ****************************************************************************/
 /*!
 *  \brief          Called by client once the blocking operation started after
 *                  the call to BeginOp has completed.
 *
 *  \param[in]      handle - watchdog handle returned by IRIS_IMPL_UTIL_WATCHDOG_Register
 *  \param[out]     None.
 *
 *  \return         None.
 *
 *****************************************************************************/
void IRIS_IMPL_UTIL_WATCHDOG_EndOp(IRIS_IMPL_UTIL_WATCHDOG_HANDLE handle);


/** @} IRIS_WATCHDOG */

#ifdef __cplusplus
}
#endif

#endif /* #ifndef IRIS_WATCHDOG_H_ */
