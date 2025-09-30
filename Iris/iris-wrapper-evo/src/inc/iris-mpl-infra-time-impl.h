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
*  File Name          : iris-mpl-common-types.h
*  Author             :
*  Originated         :
*
*  Description        :
*
******************************************************************************/


#ifndef _IRIS_MPL_TIME_IMPL_H_
#define _IRIS_MPL_TIME_IMPL_H_

/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
#include "iris-mpl-common-types.h"


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */


/******************************************************************************
 *  Function Name : IRIS_MPL_TIME_Init                                         *
 ******************************************************************************/
 /*!
 *  \brief          IRIS MPL Time initializer
 *
 *  \param[in]      void
 *
 *  \return         IRIS_IMPL_STATUS_OK if init successful
 *                  IRIS_IMPL_STATUS_FAILED if any error occurs
 *
 ******************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_TIME_Init(void);

/******************************************************************************
 *  Function Name : IRIS_MPL_TIME_Term                                         *
 ******************************************************************************/
 /*!
 *  \brief          IRIS MPL Time Termination
 *
 *  \param[in]      void
 *
 *  \return         IRIS_IMPL_STATUS_OK if term successful
 *                  IRIS_IMPL_STATUS_FAILURE if any error occurs
 *
 ******************************************************************************/
IRIS_IMPL_STATUS IRIS_MPL_TIME_Term(void);

#ifdef __cplusplus
}
#endif

#endif /* #ifndef _IRIS_MPL_TIME_IMPL_H_ */

