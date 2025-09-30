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
*  Project Name     : IRIS-IMPL
*  Task/Module Name : test
*  File Name        : core-xcon-resmon-mock.h
*  Author           : Pravin Chenthilkumar
*  Originated       :
*  Description      : This file declares the interface provided to control the
*                     behavior of mock XCONN and RESMON interfaces
*
******************************************************************************/

#ifndef IRIS_IMPL_TEST_CORE_XCON_RESMON_MOCK_H_
#define IRIS_IMPL_TEST_CORE_XCON_RESMON_MOCK_H_


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
/* standard C library and POSIX includes */

/* External dependencies */
#include "iris-impl-types.h"

/* General includes for Evo middleware types */
#include "xtvtypes.h"   /* For XCONNECTION */

#include "xt_t048.h"   /* For XCONN_STOP_RESULT */

#include "svm_xcon_resmon.h"


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/

/**
 * @IRIS_IMPL_TEST_CORE_XCON_RESMON_MOCK
 *
 *
 * @{
 */


/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/


/******************************************************************************
 *  FUNCTION PROTOTYPES                                                       *
 ******************************************************************************/

void CORE_XCON_MOCK_TriggerResmonRelease(void);

void CORE_XCON_MOCK_TriggerResmonOpportunity(void);

void CORE_XCON_MOCK_XconNotifyStopped(XCONN_STOP_RESULT stop_result);

void CORE_XCON_MOCK_SetOpportunities(uint32_t num_of_opportunities,
                            SVM_XCON_RESMON_OPPORTUNITY* p_xcon_opportunities);

void CORE_XCON_MOCK_SetConnectResult(XCONN_CONNECT_RESULT reason);

IRIS_IMPL_STATUS CORE_XCON_MOCK_WaitForScdConfigure(void);

IRIS_IMPL_STATUS CORE_XCON_MOCK_WaitForScdRunning(void);

IRIS_IMPL_STATUS CORE_XCON_MOCK_WaitForScdStop(void);

IRIS_IMPL_STATUS CORE_XCON_MOCK_WaitForScdFree(void);

IRIS_IMPL_STATUS CORE_XCON_MOCK_Init(void);

IRIS_IMPL_STATUS CORE_XCON_MOCK_Term(void);


#ifdef __cplusplus
}
#endif

#endif /* #ifndef IRIS_IMPL_TEST_CORE_XCON_RESMON_MOCK_H_ */
