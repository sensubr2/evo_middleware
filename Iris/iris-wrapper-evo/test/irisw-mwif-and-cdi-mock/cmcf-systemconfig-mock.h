/*****************************************************************************
*  Copyright (c) 2022  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : IRIS-IMPL
*  Task/Module Name    : test
*  File Name           : cmcf-systetmconfig-mock.h
*  Author              : Pravin Chenthilkumar
*  Originated          :
*  Description         : This file declares the interface provided by the mock
*                        implementation of CMCF SYSTEMCONFIG.
*
******************************************************************************/

#ifndef IRIS_IMPL_TEST_SYS_TIME_MOCK_H_
#define IRIS_IMPL_TEST_SYS_TIME_MOCK_H_


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
/* standard C library and POSIX includes */

/* External dependencies */


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/

/**
 * @IRIS_IMPL_TEST_XCON_MOCK
 *
 *
 * @{
 */


/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/
#define LIVE_OP_MODE_DEFAULT    "HYBRID"
#define IRIS_IMPL_TEST_STEADY_STATE_TIMER_DEFAULT 1 /* milli second */

/******************************************************************************
 *  FUNCTION PROTOTYPES                                                       *
 ******************************************************************************/

void IRIS_IMPL_TEST_SYSCFG_MOCK_SetLiveOpMode(const char* p_op_mode_str);

void IRIS_IMPL_TEST_SYSCFG_MOCK_SteadyStateTimerValue (uint32_t steady_state_timer_val);

void IRIS_IMPL_TEST_SYSCFG_MOCK_SetDefaultTenantId(bool value,char *tenantid);

void IRIS_IMPL_TEST_SYSCFG_MOCK_SetDefaultDisableIrisService(bool value);
#ifdef __cplusplus
}
#endif

#endif /* #ifndef IRIS_IMPL_TEST_SYS_TIME_MOCK_H_ */
