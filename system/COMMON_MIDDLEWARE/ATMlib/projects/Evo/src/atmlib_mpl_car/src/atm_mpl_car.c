/*****************************************************************************
*  Copyright (c) 2020  : SYNAMEDIA
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in SYNAMEDIA Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  LDAI
*  File Name           :  svmldai.h
*
*  Description         :  This interface provides interface to register callbacks
*                      :  for common xconn and signal status notification
*                      :
*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"

/* project include files */
#include "atm_debug.h"
#include "atmlib_mpl_carousel.h"
#include "fusionsafec.h"
#include "svmldai.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static bool                                         IsAtmMplMhcInit = false;
static MHC_API_CLIENT_LISTENER                      mhc_listener = NULL;
static ATMLIB_MPL_CAR_SIGNAL_STATUS_LISTENER        signal_state_cb_fn = NULL;
static ATMLIB_MPL_CAR_CONNECTION_CHANGE_LISTENER    connection_cb_fn = NULL;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void ATM_MPL_CAR_SignalStatus(uint32_t xconn, SVM_LDAI_SIGNAL_STATUS signal_status);
static void ATM_MPL_CAR_UpdateCommonXConnection(uint32_t common_xconn);

static void Mpl_Car_Listener(uint32_t                   user_context,
                            ATMLIB_MPL_CAR_HANDLE_TYPE  handle_type,
                            ATMLIB_MPL_CAR_HANDLE       handle,
                            ATMLIB_MPL_CAR_EVENT        event,
                            ATMLIB_MPL_CAR_TAG          payload);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************        API functions          ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAR_Init(void *data)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAR_Init);
    SYSTEM_STATUS status = ATMLIB_MPL_CAR_STATUS_OK;
    SVM_LDAI_CLASS callbacks = {0};

    ATM_LOG_FN_ENTRY();
    ATM_LOG_LOW_REPORT_0("Start");
    ATM_XERR_CHECK_RAISE_P(IsAtmMplMhcInit, false, status, ATMLIB_MPL_CAR_STATUS_NOT_OK);

    callbacks.state_cb_fn = ATM_MPL_CAR_SignalStatus;
    callbacks.connection_cb_fn = ATM_MPL_CAR_UpdateCommonXConnection;
    APIRegisterLDAICallbacks(callbacks);

    IsAtmMplMhcInit = true;
    status = ATMLIB_MPL_CAR_STATUS_OK;

ATM_EXIT_POINT
    ATM_LOG_FN_EXIT(status);
    return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAR_Term(void *data)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAR_Term);
    SYSTEM_STATUS status=ATMLIB_MPL_CAR_STATUS_OK;
    SVM_LDAI_CLASS callbacks = {0};

    ATM_LOG_FN_ENTRY();
    ATM_LOG_LOW_REPORT_0("Start");
    ATM_XERR_CHECK_RAISE_P(IsAtmMplMhcInit, true, status, ATMLIB_MPL_CAR_STATUS_NOT_OK);

    callbacks.state_cb_fn = NULL;
    callbacks.connection_cb_fn = NULL;
    APIRegisterLDAICallbacks(callbacks);

    IsAtmMplMhcInit = false;
    status = ATMLIB_MPL_CAR_STATUS_OK;

ATM_EXIT_POINT
    ATM_LOG_FN_EXIT(status);
    return(status);
}

/*===========================================================================*/
MHC_API_STATUS ATMLIB_MPL_CAR_CLIENT_CreateClient (
                      MHC_API_CLIENT_INFO * client_info,
                      MHC_API_HANDLE *      client_handle )
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAR_CLIENT_CreateClient);

    MHC_API_CLIENT_INFO     mpl_client_info;
    ATMLIB_MPL_CAR_STATUS	mhc_status;
    mhc_listener = client_info->listener;

    ATM_LOG_FN_ENTRY();
    ATM_LOG_MIL_1("Creating MHC client, app_name=%s",client_info->app_name);
    mpl_client_info.listener = Mpl_Car_Listener;
    memcpy_s(mpl_client_info.app_name,MHC_API_MAX_APPLICATION_NAME_LENGTH, client_info->app_name, MHC_API_MAX_APPLICATION_NAME_LENGTH);
    mpl_client_info.user_context = client_info->user_context;

    mhc_status = MHC_API_CLIENT_CreateClient(&mpl_client_info,client_handle);
    if(SYSTEM_STATUS_IS_OK(mhc_status))
    {
        ATM_LOG_HIGH_REPORT_1("Client created, mpl_client_handle=0x%x",*client_handle);
    }
    else
    {
        ATM_LOG_ERROR_1("Create client failed, mhc_status=0x%x", mhc_status);
    }
    ATM_LOG_FN_EXIT(mhc_status);
    return mhc_status;
}

SYSTEM_STATUS ATMLIB_MPL_CAR_RegisterSignalStatusCallback(ATMLIB_MPL_CAR_SIGNAL_STATUS_LISTENER cb_fn)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAR_RegisterSignalStatusCallback);

    ATM_LOG_FN_ENTRY();
    ATM_LOG_LOW_REPORT_1("cb_fn=%p",cb_fn);

    signal_state_cb_fn = cb_fn;

    ATM_LOG_FN_EXIT(ATMLIB_MPL_CAR_STATUS_OK);
    return ATMLIB_MPL_CAR_STATUS_OK;
}

SYSTEM_STATUS ATMLIB_MPL_CAR_RegisterXConnCallback(ATMLIB_MPL_CAR_CONNECTION_CHANGE_LISTENER cb_fn)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAR_RegisterXConnCallback);

    ATM_LOG_FN_ENTRY();
    ATM_LOG_LOW_REPORT_1("cb_fn=%p",cb_fn);

    connection_cb_fn = cb_fn;

    ATM_LOG_FN_EXIT(ATMLIB_MPL_CAR_STATUS_OK);
    return ATMLIB_MPL_CAR_STATUS_OK;
}

/*****************************************************************************/
/***********************        Private functions      ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/	

void ATM_MPL_CAR_SignalStatus(uint32_t xconn, SVM_LDAI_SIGNAL_STATUS signal_status)
{
    ATM_DEBUG_DEFINE_FUNC(ATM_MPL_CAR_SignalStatus);

    ATM_LOG_LOW_REPORT_2("xconn=%d signal_status=%d",xconn,signal_status);
    if(signal_state_cb_fn != NULL)
    {
        (signal_state_cb_fn)(xconn, signal_status);
    }
}

void ATM_MPL_CAR_UpdateCommonXConnection(uint32_t xconn)
{
    ATM_DEBUG_DEFINE_FUNC(ATM_MPL_CAR_UpdateCommonXConnection);

    ATM_LOG_LOW_REPORT_1("xconn=%d",xconn);
    if(connection_cb_fn != NULL)
    {
        (connection_cb_fn)(xconn);
    }
}

static void Mpl_Car_Listener(uint32_t               user_context,
                        ATMLIB_MPL_CAR_HANDLE_TYPE  handle_type,
                        ATMLIB_MPL_CAR_HANDLE       handle,
                        ATMLIB_MPL_CAR_EVENT        event,
                        ATMLIB_MPL_CAR_TAG          payload)
{
    ATM_DEBUG_DEFINE_FUNC(Mpl_Car_Listener);

    ATM_LOG_LOW_REPORT_2("handle_type=%d event=0x%x",handle_type,event);

    /*  ToDo
        Handle ATMLIB_MPL_CAR_EVENT_CLIENT_APPLICATION_NOT_FOUND from MHC
        and resume sessions if necessary
     */
    if(mhc_listener != NULL)
    {
        if( (handle_type == MHC_API_HANDLE_TYPE_CLIENT) &&
            ( (event == ATMLIB_MPL_CAR_EVENT_CLIENT_APPLICATION_FOUND) || (event == ATMLIB_MPL_CAR_EVENT_CLIENT_APPLICATION_NOT_FOUND))
          )
        {
            ATM_LOG_LOW_REPORT_1("Ignore received event=0x%x",event);
            /* Ignore */
        }
        else
        {
            (mhc_listener)(user_context,
                            handle_type,
                            handle,
                            event,
                            payload);
        }
    }
}
/*---------------------------------------------------------------------------*/

