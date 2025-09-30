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

#ifndef IRIS_IMPL_TEST_CORE_MOCK_H_
#define IRIS_IMPL_TEST_CORE_MOCK_H_


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
/* standard C library and POSIX includes */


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

void IRIS_IMPL_CORE_MOCK_NotifyTimeAvailable(void);


#ifdef __cplusplus
}
#endif

#endif /* #ifndef IRIS_IMPL_TEST_CORE_MOCK_H_ */
