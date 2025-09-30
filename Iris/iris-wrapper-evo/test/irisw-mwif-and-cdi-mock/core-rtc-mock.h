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
*  File Name        : core-rtc-mock.h
*  Author           : Pravin Chenthilkumar
*  Originated       :
*  Description      : This file declares the interface provided to control the
*                     behavior of mock CORE RTC implementation.
*
******************************************************************************/

#ifndef IRIS_IMPL_TEST_CORE_RTC_MOCK_H_
#define IRIS_IMPL_TEST_CORE_RTC_MOCK_H_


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
 * @IRIS_IMPL_TEST_CORE_RTC_MOCK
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

void CORE_RTC_MOCK_WaitAndTriggerTimer(void);


#ifdef __cplusplus
}
#endif

#endif /* #ifndef IRIS_IMPL_TEST_CORE_RTC_MOCK_H_ */
