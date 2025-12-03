/*****************************************************************************
*  Copyright (c) 2024  : SYNAMEDIA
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
*  File Name        : storageutil-mock.h
*  Author           : Manoharan Anbazhagan
*  Originated       :
*  Description      : This file declares the interface provided to control the
*                     behavior of mock storage util implementation.
*
******************************************************************************/

#ifndef IRIS_IMPL_TEST_STORAGE_UTIL_MOCK_H_
#define IRIS_IMPL_TEST_STORAGE_UTIL_MOCK_H_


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
 * @IRIS_IMPL_TEST_STORAGE_UTIL_MOCK_H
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

void STORAGE_UTIL_MOCK_PersistentStorageTestRunning (int is_ps_running);


#ifdef __cplusplus
}
#endif

#endif /* #ifndef IRIS_IMPL_TEST_STORAGE_UTIL_MOCK_H_ */
