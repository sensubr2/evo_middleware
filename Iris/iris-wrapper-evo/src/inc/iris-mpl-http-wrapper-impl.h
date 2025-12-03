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
*  Project Name       : IRIS-SDK
*  Task/Module Name   : IRIS-MPL
*  File Name          : iris-mpl-http-wrapper-impl.h
*  Author             :
*  Originated         :
*
*  Description        :
*
******************************************************************************/


#ifndef _IRIS_MPL_HTTP_WRAPPER_IMPL_H_
#define _IRIS_MPL_HTTP_WRAPPER_IMPL_H_

/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
#include "iris-mpl-common-types.h"
#include "iris-impl-api.h"

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */

#ifdef IRIS_HTTP_USE_SSL
#define IS_IRIS_STR_EQ(str1,str2)       (!strncmp( str1, str2, strlen(str2) ))
#define IRIS_HTTPS_PREFIX_LOWER_CASE    "https:"
#define IRIS_HTTPS_PREFIX_UPPER_CASE    "HTTPS:"
#endif /* IRIS_HTTP_USE_SSL */


/******************************************************************************
 *  Function Name : IRIS_MPL_HTTP_WRAPPER_Init
 *****************************************************************************/
 /*!
 *  \brief      brief Initializes the MPL HTTP wrapper interface.
 *              All clients should call this before any further HTTP wrapper calls
 *
 *  \params     None
 *
 *  \retval     #IRIS_IMPL_STATUS_OK If successful
 *  \retval     #IRIS_IMPL_STATUS_FAILED in case of failure
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_HTTP_WRAPPER_Init (void);

/******************************************************************************
 *  Function Name : IRIS_MPL_HTTP_WRAPPER_Term
 *****************************************************************************/
 /*!
 *  \brief      brief Terminates the MPL HTTP wrapper interface.
 *              No other HTTP wrapper calls is allowed after this call.
 *
 *  \params     None
 *
 *  \retval     #IRIS_IMPL_STATUS_OK If successful
 *  \retval     #IRIS_IMPL_STATUS_FAILED in case of failure
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_HTTP_WRAPPER_Term (void);


#ifdef __cplusplus
}
#endif

#endif /* #ifndef _IRIS_MPL_HTTP_WRAPPER_IMPL_H_ */

