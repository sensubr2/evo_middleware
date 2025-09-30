/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
#include "atm_debug.h" 
#include "atmlib_mpl_profile_message.h"

#ifdef FUSION_TARGETED_MESSAGING_SERVICE_SUPPORTED
#error "This file should not be compiled when FUSION_TARGETED_MESSAGING_SERVICE_SUPPORTED is defined"
#endif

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
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PM_Init(MEMMAN_API_MemoryPoolHandle *pMemPool)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PM_Init)

    ATM_LOG_LOW_REPORT_0("start");

    return ATMLIB_MPL_PM_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PM_Term(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PM_Term)

    ATM_LOG_LOW_REPORT_0("start");

    return ATMLIB_MPL_PM_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PM_RegisterCallback(ATMLIB_MPL_PM_CALLBACK pm_callback)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PM_RegisterCallback)

    ATM_LOG_LOW_REPORT_0("start");

    return ATMLIB_MPL_PM_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PM_UnRegisterCallback(ATMLIB_MPL_PM_CALLBACK pm_callback)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PM_UnRegisterCallback)

    ATM_LOG_LOW_REPORT_0("start");

    return ATMLIB_MPL_PM_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PM_GetProfileMessage(ATMLIB_MPL_PM_HANDLE pm_handle, uint8_t ** data, uint32_t * length)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PM_GetProfileMessage)

    ATM_LOG_LOW_REPORT_0("start");
    *length = 0;

    return ATMLIB_MPL_PM_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PM_ReleaseProfileHandle(ATMLIB_MPL_PM_HANDLE pm_handle)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PM_ReleaseProfileHandle)

    ATM_LOG_LOW_REPORT_0("start");

    return ATMLIB_MPL_PM_STATUS_OK;
}
/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PM_ReleaseMessageHandle(uint32_t msg_handle)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PM_ReleaseMessageHandle)

    ATM_LOG_LOW_REPORT_0("start");

    return ATMLIB_MPL_PM_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PM_SignalProfileUpdateServicesUp()
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PM_SignalProfileUpdateServicesUp)

    ATM_LOG_LOW_REPORT_0("start");

    return ATMLIB_MPL_PM_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_PM_SignalProfileUpdateServicesDown()
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PM_SignalProfileUpdateServicesDown)

    ATM_LOG_LOW_REPORT_0("start");

    return ATMLIB_MPL_PM_STATUS_OK;
}
