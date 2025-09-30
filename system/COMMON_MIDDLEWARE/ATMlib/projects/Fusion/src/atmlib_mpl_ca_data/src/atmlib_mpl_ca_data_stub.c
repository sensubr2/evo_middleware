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
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PM_Init)
	ATM_LOG_LOW_REPORT_0("start");
	return(ATM_STATUS_OK);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_Term(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PM_Term)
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
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PM_RegisterCallback)
	ATM_LOG_LOW_REPORT_0("start");
	return(ATM_STATUS_OK);
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_UnRegisterCallback(ATMLIB_MPL_CA_DATA_CALLBACK callback)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_PM_UnRegisterCallback)
	ATM_LOG_LOW_REPORT_0("start");
	return(ATM_STATUS_OK);	
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_GetCARegionBits(uint16_t start_location, uint8_t length, uint32_t *region_bits)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_GetCARegionBits)
	ATM_LOG_LOW_REPORT_0("start");
	return(ATM_STATUS_OK);	
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_GetCaServiceBoundaries(uint32_t *min_service_id, uint32_t *max_service_id)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_CaServiceBoundaries)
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
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CA_DATA_CheckExistsServiceId)
	ATM_LOG_LOW_REPORT_0("start");
	*pIsValidCache = false;
	return(ATM_STATUS_OK);	
}
