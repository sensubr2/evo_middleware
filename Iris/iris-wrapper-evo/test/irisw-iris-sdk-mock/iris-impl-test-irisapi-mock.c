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
*  File Name           : iris-impl-test-irisapi-mock.c
*  Author              : Pravin Chenthilkumar
*  Originated          :
*  Description         : This file provides mock implementation of IRIS API.
*
******************************************************************************/

/* Interface being mocked */
#ifdef IRIS_CLIENT_PLUGIN_ARCH
#include "iris-client-api.h"
#else
#include "iris/iris-api.h"
#endif

/* MOCK control interfaces */
#include "iris-impl-test-irisapi-mock.h"


/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */


/* ========================================================================= */
/*                            STATIC AND GLOBAL VARIABLES                    */
/* ========================================================================= */
static bool f_is_iris_live_service = true;
static E_IRIS_CLIENT_API_CHANNEL_STATUS f_enabled_live_return_status=E_IRIS_CLIENT_API_CHANNEL_STATUS_LAST;
/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */


/* ========================================================================= */
/*                     MOCKED API FUNCTION DEFINITIONS                       */
/* ========================================================================= */

#ifdef IRIS_CLIENT_PLUGIN_ARCH
/*============================================================================*/
E_IRIS_CLIENT_API_CHANNEL_STATUS IRIS_CLIENT_API_IsIrisEnabledLiveService(
                                                            _in_ uint16_t onid,
                                                            _in_ uint16_t tsid,
                                                            _in_ uint16_t sid)
{
    if(f_enabled_live_return_status == E_IRIS_CLIENT_API_CHANNEL_STATUS_LAST)
    {
        return (f_is_iris_live_service) ? E_IRIS_CLIENT_API_CHANNEL_STATUS_FOUND :
                                        E_IRIS_CLIENT_API_CHANNEL_STATUS_NOT_FOUND;
    }
    else
    {
        return f_enabled_live_return_status;
    }
}
#else
/*============================================================================*/
bool IRIS_API_IsIrisEnabledLiveService(_in_ uint16_t onid,
                                       _in_ uint16_t tsid,
                                       _in_ uint16_t sid)
{
    return f_is_iris_live_service;
}
#endif


/* ========================================================================= */
/*                    MOCK CONTROL FUNCTION DEFINITIONS                      */
/* ========================================================================= */

/*============================================================================*/
void IRIS_IMPL_TEST_MOCK_SetIsIrisLiveService(bool is_iris_live_service)
{
    f_is_iris_live_service = is_iris_live_service;
}

#ifdef IRIS_CLIENT_PLUGIN_ARCH
void IRIS_IMPL_TEST_MOCK_SetCWTStatus(E_IRIS_CLIENT_API_CHANNEL_STATUS cwt_status)
{
    f_enabled_live_return_status = cwt_status;
}
#endif
