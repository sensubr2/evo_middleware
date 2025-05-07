/*****************************************************************************
*  Copyright (c) 2023  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : [IRIS-SDK][IRIS-2.0]
*  File Name        : xcon_iris_null.h
*
*  Description      : This file implements extensions to CORE for supporting
*                     NULL connection related functionality
*
*****************************************************************************/

#ifndef _XCON_IRIS_NULL_H_
#define _XCON_IRIS_NULL_H_

/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/
/* Ansi includes */


/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================= */
/*                       FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
STATUS XCONN_RegisterNullConnectionCallback(XCONN_DAI_SESSION_CLBK callback);

#ifdef __cplusplus
}
#endif

#endif

