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
#include "atmlib_os_wl.h"
#include "atmlib_mpl_blacklist_message.h"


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
SYSTEM_STATUS ATMLIB_MPL_Blacklist_Init(MEMMAN_API_MemoryPoolHandle *pMemPool)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_Blacklist_Init)

	ATM_LOG_LOW_REPORT_0("start");
	
	return ATM_STATUS_OK;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_Blacklist_Term(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_Blacklist_Term)
	
	ATM_LOG_LOW_REPORT_0("start");
	
	return ATM_STATUS_OK;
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
	
	return ATM_STATUS_OK;	
}
/*===========================================================================*/
bool ATMLIB_MPL_Blacklist_IsCampaignBlacklisted(uint32_t campaignID)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_Blacklist_IsCampaignBlacklisted)

	ATM_LOG_LOW_REPORT_0("start");
	
	return true;	
}
/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_Blacklist_Prefs_StoreBlacklistTable(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_Blacklist_Prefs_StoreBlacklistTable)

	ATM_LOG_LOW_REPORT_0("start");
	
	return ATM_STATUS_OK;	
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_Blacklist_Prefs_LoadBlacklistTable(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_Blacklist_Prefs_LoadBlacklistTable)

	ATM_LOG_LOW_REPORT_0("start");
	
	return ATM_STATUS_OK;	
}
