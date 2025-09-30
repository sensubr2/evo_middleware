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
*  File Name          : iris-impl-util-time-utils.h
*  Author             : Pravin Chenthilkumar
*  Originated         :
*  Description        : This file provides some time util function interfaces.
*
******************************************************************************/

#ifndef IRIS_IMPL_TIME_UTILS_H__
#define IRIS_IMPL_TIME_UTILS_H__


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
 * @IRIS_IMPL_TIME_UTILS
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

/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_GetMonotonicTimeInMs
 ****************************************************************************/
 /*!
 *  \brief      Helper function which returns monotonic time in milli second
 *              units as a 32bit integer. This is helpful to calculate relative
 *              time between two points in time which are not more than 49 days
 *              apart.
 *
 *  \param[in]  None.
 *  \param[out] None.
 *
 *  \return     monotonic time in milli second units as a 32bit integer
 *
 *****************************************************************************/
uint32_t IRIS_IMPL_UTIL_GetMonotonicTimeInMs(void);

/*****************************************************************************
 *  Function Name : IRIS_IMPL_UTIL_GetMonotonicTimeInMicroSec
 ****************************************************************************/
 /*!
 *  \brief      Helper function which returns monotonic time in micro second
 *              units as a 32bit integer. This is helpful to calculate relative
 *              time between two points in time which are not more than 71
 *              minutes apart.
 *
 *  \param[in]  None.
 *  \param[out] None.
 *
 *  \return     monotonic time in milli second units as a 32bit integer
 *
 *****************************************************************************/
uint32_t IRIS_IMPL_UTIL_GetMonotonicTimeInMicroSec(void);


/** @} IRIS_IMPL_TIME_UTILS */

#ifdef __cplusplus
}
#endif

#endif /* #ifndef IRIS_IMPL_TIME_UTILS_H__ */
