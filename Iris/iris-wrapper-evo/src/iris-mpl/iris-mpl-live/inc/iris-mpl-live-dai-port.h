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
*  Task/Module Name   : IRIS-MPL implementation
*  File Name          : iris-mpl-live-dai-port.h
*  Author             :
*  Originated         :
*
*  Description        : IRIS-IMPL Internal (package scope) APIs provided by
*                       iris-mpl-live-tspush-impl module.
*
******************************************************************************/

#ifndef _IRIS_MPL_LIVE_DAI_PORT_H_
#define _IRIS_MPL_LIVE_DAI_PORT_H_

/**
* @addtogroup  IRIS_IMPL
*  @{
*/

/*****************************************************************************\
Include files
\*****************************************************************************/
#include "iris-impl-types.h"
#include "iris-impl-common.h"


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
Definitions
\*****************************************************************************/

/* TODO: change to IRIS IMPL types after initial porting */
typedef IRIS_IMPL_STATUS DAI_SYSTEM_STATUS;
typedef IRIS_IMPL_STATUS DAI_PLAYER_STATUS;
typedef IRIS_IMPL_STATUS DAIUTIL_STATUS;

#define DAI_SYSTEM_STATUS_IS_OK             IRIS_SYSTEM_STATUS_IS_OK

#define DAI_PLAYER_STATUS_OK                IRIS_IMPL_STATUS_OK
#define DAI_PLAYER_STATUS_FAILURE           IRIS_IMPL_STATUS_FAILED
#define DAI_PLAYER_STATUS_NOT_READY         IRIS_IMPL_STATUS_INTERNAL_ERROR
#define DAI_PLAYER_STATUS_INVALID_PARAM     IRIS_IMPL_STATUS_INVALID_PARAM
#define DAI_PLAYER_STATUS_NOT_IMPLEMENTED   IRIS_IMPL_STATUS_NOT_SUPPORTED

#define DAI_SYSTEM_STATUS_OK                IRIS_IMPL_STATUS_OK
#define DAI_SYSTEM_STATUS_NOT_OK            IRIS_IMPL_STATUS_FAILED

#define DAIUTIL_STATUS_OK                   IRIS_IMPL_STATUS_OK
#define DAIUTIL_STATUS_FAILED               IRIS_IMPL_STATUS_FAILED


#define PLAYER_EXIT_POINT                   EXIT_POINT
#define GOTO_PLAYER_EXIT_LABEL              GOTO_EXIT_LABEL

#define PLAYER_XERR_AB                      IRIS_XERR_GO
#define PLAYER_CHECK_STATUS_AB              IRIS_CHECK_STATUS_AB
#define PLAYER_CHECK_STATUS_E               IRIS_CHECK_STATUS_E
#define PLAYER_ASSERT                       IRIS_ASSERT


#define DAI_PROBE_SET_THREAD_STATE(current_event,event_state,comp_id,tid_index)

/*********************************************************************************/
/* Own macro added purposefully to avoid using the logging id in each debug line */
/* So that debug message will be short and clean                                 */
/*********************************************************************************/
#define PLAYER_DECLARE_FUNCTION(function)           IRIS_LOG_DECLARE_FUNC(function)
#define PLAYER_LOG_FN_ENTRY(function)               IRIS_LOG_FN_ENTRY(function)
#define PLAYER_LOG_FN_EXIT(status)                  IRIS_LOG_FN_EXIT(status)
#define PLAYER_LOG_CB_ENTRY()                       IRIS_LOG_CB_ENTRY()
#define PLAYER_LOG_CB_EXIT(status)                  IRIS_LOG_CB_EXIT(status)
#define PLAYER_LOG_PARAMS(message)                  IRIS_LOG_PARAMS(message)
#define PLAYER_LOG_RETURN(message)                  IRIS_LOG_RETURN(message)
#define PLAYER_LOG_EVENT(message)                   IRIS_LOG_EVENT(message)
#define PLAYER_LOG_INFO(message)                    IRIS_LOG_INFO(message)
#define PLAYER_LOG_WARN(message)                    IRIS_LOG_WARN(message)
#define PLAYER_LOG_MIL(message)                     IRIS_LOG_MIL(message)
#define PLAYER_LOG_ERROR(message)                   IRIS_LOG_ERROR(message)
#define PLAYER_LOG_FATAL(message)                   IRIS_LOG_FATAL(message)
#define PLAYER_LOG_ASSERT_EQUAL(actual, expected)   IRIS_LOG_ASSERT_EQUAL(actual, expected);
#define PLAYER_LOG_VERBOSE(message)                 IRIS_LOG_VERBOSE(message)


#ifdef __cplusplus
}
#endif

#endif /* _IRIS_MPL_LIVE_DAI_PORT_H_ */
