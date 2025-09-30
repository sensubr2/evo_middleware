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

#include "systemconfig.h"
/* project include files */
#include "atm_debug.h" 
#include "atmlib_os_wl.h"
#include "atmlib_mpl_blacklist_message.h"


#ifdef FUSION_CA_VIDEOGUARD_SUPPORTED
#error "This file should not be compiled when FUSION_CA_VIDEOGUARD_SUPPORTED is defined"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

#define DEFAULT_BLACKLIST_PROCESSING_ENABLED    false
#define BLACKLIST_CONFIG_FILE_SECTION_NAME	 	  "ATM_MPL_BLACKLIST_CONFIGURATION"

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static bool BlacklistProcessingEnabled = false;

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
SYSTEM_STATUS ATMLIB_MPL_Blacklist_Init(MEMMAN_API_MemoryPoolHandle *pMemPool)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_Blacklist_Init)
    SYSTEM_STATUS		  status = ATM_STATUS_OK;
    SYSTEMCONFIG_HANDLE	  file_handle = SYSTEMCONFIG_HANDLE_INVALID;

    ATM_LOG_LOW_REPORT_0("start");

    /* Open config file */
    status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);
    ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
    
    status = SYSTEMCONFIG_GetBooleanValue(file_handle,
                    BLACKLIST_CONFIG_FILE_SECTION_NAME,
                    "ENABLE_BLACKLIST_PROCESSING",
                    &BlacklistProcessingEnabled);

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        ATM_LOG_ERROR_0("failed to read ENABLE_BLACKLIST_PROCESSING from config, using default ");
        BlacklistProcessingEnabled = DEFAULT_BLACKLIST_PROCESSING_ENABLED;
    }

    ATM_EXIT_POINT

    return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_Blacklist_Term(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_Blacklist_Term)

    ATM_LOG_LOW_REPORT_0("start");

    return ATMLIB_MPL_BLACKLIST_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_Blacklist_RegisterCallback(ATM_MPL_BLACKLIST_CALLBACK callback)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_Blacklist_RegisterCallback)

    ATM_LOG_LOW_REPORT_0("start");

    return ATM_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_Blacklist_UnRegisterCallback(ATM_MPL_BLACKLIST_CALLBACK callback)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_Blacklist_UnRegisterCallback)

    ATM_LOG_LOW_REPORT_0("start");

    return ATM_STATUS_OK;
}
/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_Blacklist_UpdateTable(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_Blacklist_UpdateTable)

    ATM_LOG_LOW_REPORT_0("start");

    return ATMLIB_MPL_BLACKLIST_STATUS_OK;
}
/*===========================================================================*/
bool ATMLIB_MPL_Blacklist_IsCampaignBlacklisted(uint32_t campaignID)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_Blacklist_IsCampaignBlacklisted)

    ATM_LOG_LOW_REPORT_0("start");

    return BlacklistProcessingEnabled;
}
/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_Blacklist_Prefs_StoreBlacklistTable(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_Blacklist_Prefs_StoreBlacklistTable)

    ATM_LOG_LOW_REPORT_0("start");

    return ATMLIB_MPL_BLACKLIST_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_Blacklist_Prefs_LoadBlacklistTable(void)
{
    ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_Blacklist_Prefs_LoadBlacklistTable)

    ATM_LOG_LOW_REPORT_0("start");

    return ATMLIB_MPL_BLACKLIST_STATUS_OK;
}
