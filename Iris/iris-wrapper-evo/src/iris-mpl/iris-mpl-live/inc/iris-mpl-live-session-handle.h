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
*  Project Name        : IRIS-IMPL
*  Task/Module Name    : IRIS-MPL-LIVE
*  File Name           : iris-mpl-live-session-handle.h
*  Author              : Pravin Chenthilkumar
*  Originated          :
*  Description         :
*
******************************************************************************/

#ifndef IRIS_MPL_LIVE_SESSION_HANDLE_H_
#define IRIS_MPL_LIVE_SESSION_HANDLE_H_


/******************************************************************************
 *  INCLUDES                                                                  *
 ******************************************************************************/


/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************/

/**
 * @IRIS_MPL_LIVE_SESSION_HANDLE
 *
 *
 * @{
 */


/******************************************************************************
 *  TYPEDEFS AND MACROS                                                       *
 ******************************************************************************/

/*!< @brief Invalid session handle.*/
#define DAI_SESSION_INVALID_HANDLE      NULL
/*
 * \brief DAI session handle
 */
typedef void *DAI_SESSION_HANDLE;


/******************************************************************************
 *  FUNCTION PROTOTYPES                                                       *
 ******************************************************************************/



/** @} IRIS_MPL_LIVE_SESSION_HANDLE */

#ifdef __cplusplus
}
#endif


#endif /* #ifndef IRIS_MPL_LIVE_SESSION_HANDLE_H_ */

