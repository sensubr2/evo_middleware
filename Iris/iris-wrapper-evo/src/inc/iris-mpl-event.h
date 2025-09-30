/*****************************************************************************
*  Copyright (c) 2020  : SYNAMEDIA
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    iris-mw
*  Task/Module Name    :    iris-impl
*  File Name           :    iris-mpl-event.h
*  Author              :
*  Originated          :
*
*  Description         :    Implementation of xconnection event generic API's
*
*
******************************************************************************/
#ifndef __IRIS_MPL_EVENT_H__
#define __IRIS_MPL_EVENT_H__
#include "type.h"
#include "hditype.h"
#include "apitype.h"
#include "device.h"         /* For SCART_PIN8_LEVELS used by apisvm.h */
#include "xt_t048.h"
#include "apisvm.h"         /* For COMPONENT_TYPE, CT_VIDEO, CT_AUDIO ... */
#include "database.h"       /* For DB_ACCESS_CONTROL used by xconn.h */
#include "xconn.h"
#include "api_dai_sdk.h"    /* For XCONN_RegisterDAISessionCallback() */
#include "iris-impl-types.h"

/* Add C Linkage if compiling with a C++ compiler */
#ifdef __cplusplus
extern "C" {
#endif

/******************************************************************************
 *  Function Name : IrisMplEvent_InitXconnEventCB
 *****************************************************************************/
 /*!
 *  \brief         Registers Xconn event CB with MW
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if Init succeed
 *                      IRIS_IMPL_STATUS_FAILED - if Init fails
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IrisMplEvent_InitXconnEventCB(void);

/******************************************************************************
 *  Function Name : IrisMplEvent_FreeXconnEventCB
 *****************************************************************************/
 /*!
 *  \brief         UnRegisters Xconn event CB with MW
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if Init succeed
 *                      IRIS_IMPL_STATUS_FAILED - if Init fails
 *
 *****************************************************************************/
IRIS_IMPL_STATUS IrisMplEvent_FreeXconnEventCB(void);

/******************************************************************************
 *  Function Name : IrisMplEvent_RegisterXconEventClientCB
 *****************************************************************************/
 /*!
 *  \brief         Registers callback and notifies for xconnection events
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if Init succeed
 *                      IRIS_IMPL_STATUS_FAILED - if Init fails
 *
 *****************************************************************************/

IRIS_IMPL_STATUS IrisMplEvent_RegisterXconEventClientCB(XCONN_DAI_SESSION_CLBK callback);

/******************************************************************************
 *  Function Name : IrisMplEvent_UnRegisterXconEventClientCB
 *****************************************************************************/
 /*!
 *  \brief         UnRegisters callback for xconn events
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if Init succeed
 *                      IRIS_IMPL_STATUS_FAILED - if Init fails
 *
 *****************************************************************************/

IRIS_IMPL_STATUS IrisMplEvent_UnRegisterXconEventClientCB(XCONN_DAI_SESSION_CLBK callback);

#ifdef __cplusplus
    }
#endif

#endif

