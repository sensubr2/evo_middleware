/*****************************************************************************
*  Copyright (c) 2021  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  dai-sdk
*  Task/Module Name    :  dai-sdk-player/test
*  File Name           :  player-test-session-mock.h
*  Author              :  Pravin Chenthilkumar
*  Originated          :
*  Description         : This file declares the interface provided by the mock
*                        implementation of DAI-SESSION.
*
******************************************************************************/

#ifndef IRIS_IMPL_TEST_SYS_TIME_MOCK_H_
#define IRIS_IMPL_TEST_SYS_TIME_MOCK_H_


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
/* standard C library and POSIX includes */
#include <sys/time.h>   /* For 'struct timeval' used in 'ucos.h' */

/* External dependencies */
#if 0
#include "ucos.h"
#include "hditype.h"
#include "hdievent.h"
#include "apitype.h"
#include "apisvm.h"
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
#include "api_dai_sdk.h"
#include "dvb.h"

#include "diag_log.h"
#endif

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


/******************************************************************************
 *  FUNCTION PROTOTYPES                                                       *
 ******************************************************************************/

void IRIS_SYSTIME_MOCK_GetTime_SetRetVal(SYSTEM_STATUS ret_stat);


#ifdef __cplusplus
}
#endif

#endif /* #ifndef IRIS_IMPL_TEST_SYS_TIME_MOCK_H_ */
