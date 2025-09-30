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

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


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
    SYSTEM_STATUS   status  = ATMLIB_MPL_CAR_STATUS_OK;
    ATM_LOG_FN_ENTRY();

    ATM_LOG_FN_EXIT(status);
    return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CAR_Term(void *data)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAR_Term);
    SYSTEM_STATUS   status  = ATMLIB_MPL_CAR_STATUS_OK;
    ATM_LOG_FN_ENTRY();

    ATM_LOG_FN_EXIT(status);
    return(status);
}

/*===========================================================================*/
MHC_API_STATUS ATMLIB_MPL_CAR_CLIENT_CreateClient (
                      MHC_API_CLIENT_INFO * client_info,
                      MHC_API_HANDLE *      client_handle )
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAR_CLIENT_CreateClient);

    ATM_LOG_FN_ENTRY();
    ATMLIB_MPL_CAR_STATUS   mhc_status;

    mhc_status = MHC_API_CLIENT_CreateClient(client_info,client_handle);
    ATM_LOG_FN_EXIT(mhc_status);
    return mhc_status;
}

SYSTEM_STATUS ATMLIB_MPL_CAR_RegisterSignalStatusCallback(ATMLIB_MPL_CAR_SIGNAL_STATUS_LISTENER cb_fn)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAR_RegisterSignalStatusCallback);
    SYSTEM_STATUS   status  = ATMLIB_MPL_CAR_STATUS_OK;
    ATM_LOG_FN_ENTRY();

    ATM_LOG_FN_EXIT(status);
    return(status);
}

SYSTEM_STATUS ATMLIB_MPL_CAR_RegisterXConnCallback(ATMLIB_MPL_CAR_CONNECTION_CHANGE_LISTENER cb_fn)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CAR_RegisterXConnCallback);
    SYSTEM_STATUS   status  = ATMLIB_MPL_CAR_STATUS_OK;
    ATM_LOG_FN_ENTRY();

    ATM_LOG_FN_EXIT(status);
    return(status);
}

/*****************************************************************************/
/***********************        Private functions      ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/

