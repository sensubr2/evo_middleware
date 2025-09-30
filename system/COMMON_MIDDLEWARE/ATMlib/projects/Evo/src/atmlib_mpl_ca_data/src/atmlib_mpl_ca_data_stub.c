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
#include "atmlib_mpl_ca_data.h"

#ifdef FUSION_CA_VIDEOGUARD_SUPPORTED
#error "This file should not be compiled when FUSION_CA_VIDEOGUARD_SUPPORTED is defined"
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
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_Init(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_Init)
    ATM_LOG_LOW_REPORT_0("start");
    return(ATM_STATUS_OK);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_Term(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_Term)
    ATM_LOG_LOW_REPORT_0("start");
    return(ATM_STATUS_OK);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_Register(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_Register)
    ATM_LOG_LOW_REPORT_0("start");
    return(ATM_STATUS_OK);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_Unregister(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_Unregister)
    ATM_LOG_LOW_REPORT_0("start");
    return(ATM_STATUS_OK);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_RegisterCallback(ATMLIB_MPL_CA_DATA_CALLBACK callback)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_RegisterCallback)
    SYSTEM_STATUS   status  = ATM_STATUS_OK;
    ATM_LOG_FN_ENTRY();

    ATM_LOG_LOW_REPORT_0("start: send CA Region bits changed notification to Atmlib");

    /*Send either E_ATMLIB_MPL_CA_DATA_NOTIFY_TYPE_REGION_BITS_CHANGED or
      E_ATMLIB_MPL_CA_DATA_NOTIFY_TYPE_CARD_CHANGED to enabled the Dynamic Bit*/
    callback(E_ATMLIB_MPL_CA_DATA_NOTIFY_TYPE_REGION_BITS_CHANGED);

    ATM_LOG_LOW_REPORT_0("CA Region bits Notification sent successfully");

    ATM_LOG_FN_EXIT(status);
    return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_UnRegisterCallback(ATMLIB_MPL_CA_DATA_CALLBACK callback)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_UnRegisterCallback)
    ATM_LOG_LOW_REPORT_0("start");
    return(ATM_STATUS_OK);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_GetCARegionBits(uint16_t start_location, uint8_t length, uint32_t *region_bits)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_GetCARegionBits)
    SYSTEM_STATUS   status  = ATM_STATUS_OK;
    ATM_LOG_FN_ENTRY();

    ATM_LOG_LOW_REPORT_2("start: GetCARegionBits,start, start_location: %d, length: %d", start_location, length);

    /****************************************************************************************************/

    /*The following bit values are set based on the EVO Headend stream configurations
      Note : values may be changed for other streams based on the stream configurations*/
    if(start_location == 896 && length == 8)
    {
        /*Required for ATM Test*/
        *region_bits = 4;
    }
    else if(start_location = 144 && length == 5)
    {
         /*Required for matching the profiles and selecting the campaigns*/
        *region_bits = 10;
    }
#if 0
    else if(( start_location == 905 || start_location == 906 || start_location == 907 ) && length == 1)
    {
        /*Required for ATM Test*/
        *region_bits = 1;
    }
#endif
    else
    {
        /*Required to process DB requests,1U - Enable Dynamic and 0U - Disable Dynamic*/
        *region_bits = 1U;
    }
    /****************************************************************************************************/

    ATM_LOG_LOW_REPORT_1("return Region bits value = %d",*region_bits);

    ATM_LOG_FN_EXIT(status);
    return(status);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_GetSubscriptionStatus(ATMLIB_SUBSCRIPTION_STATUS* peSubscriptionStatus)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_GetSubscriptionStatus)
    ATM_LOG_LOW_REPORT_0("start");
    *peSubscriptionStatus = E_ATMLIB_SUBSCRIPTION_STATUS_ENABLED;
    return(ATM_STATUS_OK);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_GetCaServiceBoundaries(uint32_t *min_service_id, uint32_t *max_service_id)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_GetCaServiceBoundaries)
    ATM_LOG_LOW_REPORT_0("start");
    *min_service_id = 0;
    *max_service_id = 0xffffffffU;
    return(ATM_STATUS_OK);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_CheckExistsServiceId(uint32_t ca_service_id, bool *is_exists)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_CheckExistsServiceId)
    ATM_LOG_LOW_REPORT_0("start");
    *is_exists = false;
    return(ATM_STATUS_OK);
}


/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_IsPairedCacheAvailable(bool *pIsValidCache)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_IsPairedCacheAvailable)
    ATM_LOG_LOW_REPORT_0("start");
    *pIsValidCache = true;
    return(ATM_STATUS_OK);
}
