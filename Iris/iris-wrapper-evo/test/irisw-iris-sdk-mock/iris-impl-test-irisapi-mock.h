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
*  Task/Module Name    : iris-impl/test
*  File Name           : iriswrap-test-irisapi-mock.c
*  Author              : Pravin Chenthilkumar
*  Originated          :
*  Description         : This file declares the interface provided by the mock
*                        implementation of IRIS API.
*
******************************************************************************/

#ifndef IRIS_IMPL_TEST_IRISAPI_MOCK_H_
#define IRIS_IMPL_TEST_IRISAPI_MOCK_H_


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
/* standard C library and POSIX includes */
#include <stdbool.h>


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/

/**
 * @IRIS_IMPL_TEST_IRISAPI_MOCK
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

/******************************************************************************
 *!
 *  \brief      Can be used by test to control the return value from
 *              IRIS_API_IsIrisEnabledLiveService.
 *
 *  \param[in]  is_iris_live_service - value returned by further calls to
 *                                     IRIS_API_IsIrisEnabledLiveService
 *
 *  \return     None
 *
 *****************************************************************************/
void IRIS_IMPL_TEST_MOCK_SetIsIrisLiveService(bool is_iris_live_service);


/** @} IRIS_IMPL_TEST_IRISAPI_MOCK */

#ifdef __cplusplus
}
#endif

#endif /* #ifndef IRIS_IMPL_TEST_IRISAPI_MOCK_H_ */
