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
*  File Name        : hdi-cdi-shim-mock.h
*  Author           : Pravin Chenthilkumar
*  Originated       :
*  Description      : This file declares the interface provided to control the
*                     behavior of SHIM interfaces.
*
******************************************************************************/

#ifndef HDI_CDI_SHIM_MOCK_H_
#define HDI_CDI_SHIM_MOCK_H_


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
/* standard C library and POSIX includes */

/* External dependencies */

#include "iris-impl-util-pts-utils.h"


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/

/**
 * @HDI_CDI_SHIM_MOCK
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

int SHIM_MOCK_GetOpenFilterCount(void);


#ifdef __cplusplus
}
#endif

#endif /* #ifndef HDI_CDI_SHIM_MOCK_H_ */
