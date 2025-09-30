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
*  Task/Module Name    : IRIS-MPL-DATA
*  File Name           : iris-mpl-events.c
*  Author              : Suresh Kumar
*  Originated          :
*
*  Description         : Implementation of IRIS-MPL-DATA Event layer.
*
******************************************************************************/

/* ========================================================================= */
/*                                INCLUDE FILES                              */
/* ========================================================================= */
/* standard C library and POSIX includes */
#include "iris-mpl-event.h"
#include "xcon_iris_null.h"
/* ========================================================================= */
/*                            TYPEDEFS AND MACROS                            */
/* ========================================================================= */
#define IRIS_MAX_XCONN_CLIENT_CALLBACK_SUPPORTED   2 /*For live and NULL*/
static XCONN_DAI_SESSION_CLBK f_Xconn_event_client_callback[IRIS_MAX_XCONN_CLIENT_CALLBACK_SUPPORTED] = {NULL,NULL};
/* ========================================================================= */
/*                       LOCAL FUNCTIONS PROTOTYPES                          */
/* ========================================================================= */
static void IrisMplEvent_XconEventCb(E_XCONN_DAI_SESSION_EVENT event,
                                            XCONN_DAI_SESSION_EVENT_DATA data);

/*============================================================================*/

/* ========================================================================= */
/*                            LOCAL FUNCTIONS                                */
/* ========================================================================= */

/*---------------------------------------------------------------------------*/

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
IRIS_IMPL_STATUS IrisMplEvent_InitXconnEventCB(void)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;

    if( OK != XCONN_RegisterDAISessionCallback(IrisMplEvent_XconEventCb))
    {
        status = IRIS_IMPL_STATUS_FAILED;
    }
    else if( OK != XCONN_RegisterNullConnectionCallback(IrisMplEvent_XconEventCb))
    {
        status = IRIS_IMPL_STATUS_FAILED;
    }

    return status;
}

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
IRIS_IMPL_STATUS IrisMplEvent_FreeXconnEventCB()
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_OK;

    if( OK != XCONN_RegisterDAISessionCallback(NULL))
    {
        status = IRIS_IMPL_STATUS_FAILED;
    }
    else if( OK != XCONN_RegisterNullConnectionCallback(NULL))
    {
        status = IRIS_IMPL_STATUS_FAILED;
    }

    return status;
}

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

IRIS_IMPL_STATUS IrisMplEvent_RegisterXconEventClientCB(XCONN_DAI_SESSION_CLBK callback)
{
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_FAILED;

    uint16_t loop_count =0;

    if(NULL != callback)
    {
        for(loop_count =0;loop_count<IRIS_MAX_XCONN_CLIENT_CALLBACK_SUPPORTED;++loop_count)
        {
            if(f_Xconn_event_client_callback[loop_count] == NULL)
            {
                f_Xconn_event_client_callback[loop_count] = callback;
                status = IRIS_IMPL_STATUS_OK;
                break;
            }
        }
    }
    return status;
}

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

IRIS_IMPL_STATUS IrisMplEvent_UnRegisterXconEventClientCB(XCONN_DAI_SESSION_CLBK callback)
{
    uint16_t loop_count =0;
    IRIS_IMPL_STATUS status = IRIS_IMPL_STATUS_FAILED;

    if(NULL != callback)
    {
        for(loop_count =0;loop_count<IRIS_MAX_XCONN_CLIENT_CALLBACK_SUPPORTED;++loop_count)
        {
            if(f_Xconn_event_client_callback[loop_count] == callback)
            {
                f_Xconn_event_client_callback[loop_count] = NULL;
                status = IRIS_IMPL_STATUS_OK;
                break;
            }
        }
    }
    return status;
}

/******************************************************************************
 *  Function Name : IrisMplEvent_XconEventCb
 *****************************************************************************/
 /*!
 *  \brief         Notifies all the clients registered about xconn events
 *
 *
 *  \return        Returns IRIS_IMPL_STATUS.
 *                      IRIS_IMPL_STATUS_OK - if Init succeed
 *                      IRIS_IMPL_STATUS_FAILED - if Init fails
 *
 *****************************************************************************/
static void IrisMplEvent_XconEventCb(E_XCONN_DAI_SESSION_EVENT event,
                                            XCONN_DAI_SESSION_EVENT_DATA data)
{
    uint16_t loop_count =0;

    for(loop_count =0;loop_count<IRIS_MAX_XCONN_CLIENT_CALLBACK_SUPPORTED;++loop_count)
    {
        if(f_Xconn_event_client_callback[loop_count]!= NULL)
        {
            f_Xconn_event_client_callback[loop_count](event,data);
        }
    }
}


