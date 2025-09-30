/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/** @mainpage atmlib mpl blacklist message

      @date 06/11/2012

    @section Document Information 

        Document Title: atmlib mpl profile message @n
        Document Number:     @n
        Release date:   @n
        Owner: Aharon Mazor  @n
        Writer: Aharon Mazor   @n
        Classification: Confidential    @n
        Restricted to: NDS & Approved Recipients  @n
        © NDS Limited 2007. All rights reserved. @n@n

	@section References
 
	@section Introduction
		This document came to describe the atmlib api to the middleware porting layer to receive massage. @n

	@section Copyright
        This file and the information contained in it is confidential and the property 
	   of NDS Limited. The technologies herein may be the subject of patents 
	   pending and granted or other similar protection. This document must not be 
	   used for commercial purposes other than your own internal discussions, nor 
	   copied, disclosed, reproduced, stored in a retrieval stem, or transmitted in 
	   any form or by any means (electronic, mechanical, photocopying, recording, 
	    or otherwise), or otherwise used, whether in whole or in part except in 
	    accordance with the prior written agreement of NDS Limited. NDS Limited 
         reserves the right to request the return of this document at any time and any 
         copies thereto. NDS Limited standard terms and conditions apply unless 
         specific supply terms have been mutually agreed in writing.
*/

#ifndef ATMLIB_MPL_BLACKLIST_MESSAGE_H
#define ATMLIB_MPL_BLACKLIST_MESSAGE_H

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "stdint.h"
#include "stdbool.h"
#include "system_common.h"

/* project include files */
#include "atmlib_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define ATMLIB_MPL_BLACKLIST_STATUS_OK					SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_BLACKLIST, SEVERITY_NONE, 0) 
#define ATMLIB_MPL_BLACKLIST_STATUS_ERROR				SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_BLACKLIST, SEVERITY_SEVERE, 1)
#define ATMLIB_MPL_BLACKLIST_STATUS_OUT_OF_RESOURCES	SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_BLACKLIST, SEVERITY_SEVERE, 2)
#define ATMLIB_MPL_BLACKLIST_STATUS_NOT_INIT			SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_BLACKLIST, SEVERITY_SEVERE, 3)
#define ATMLIB_MPL_BLACKLIST_STATUS_OUT_OF_BOUND		SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_BLACKLIST, SEVERITY_SEVERE, 4)
#define ATMLIB_MPL_BLACKLIST_STATUS_DATA_NOT_FOUND		SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_BLACKLIST, SEVERITY_SEVERE, 5)


/** @brief Blacklist callback - to be called upon receiveing new Blacklist EMM from VGC */
typedef void (*ATM_MPL_BLACKLIST_CALLBACK)(void);


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Init Blacklist module, the funtion will return when the Blacklist module is ready. 
	@return ATMLIB_STATUS_OK when the profile storage is ready
*/
SYSTEM_STATUS ATMLIB_MPL_Blacklist_Init(MEMMAN_API_MemoryPoolHandle *pMemPool);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Close all the resources used by the blacklist module. 
	@return ATMLIB_STATUS_OK when the module is terminated successfully
*/
SYSTEM_STATUS ATMLIB_MPL_Blacklist_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief . Register callback to be called when Blacklist EMM is received from VGC
    @param[in] callback - registered callback function to be called
    @return ATMLIB_STATUS_OK if ok, ATMLIB_STATUS_ERROR otherwise  
*/
SYSTEM_STATUS ATMLIB_MPL_Blacklist_RegisterCallback(ATM_MPL_BLACKLIST_CALLBACK callback);
/*===========================================================================*/

/*===========================================================================*/
/** @brief . Unegister the previously registered blacklist callback 
    @param[in] callback - callback function to be unregistered
    @return ATMLIB_STATUS_OK if ok, ATMLIB_STATUS_ERROR otherwise  
*/
SYSTEM_STATUS ATMLIB_MPL_Blacklist_UnRegisterCallback(ATM_MPL_BLACKLIST_CALLBACK callback);
/*===========================================================================*/

/*===========================================================================*/
/** @brief update Blacklist Table in RAM and NVRAM (prefs) from received Blacklist EMM
	@return ATMLIB_STATUS_OK when update is completed successfully
*/
SYSTEM_STATUS ATMLIB_MPL_Blacklist_UpdateTable(void);

/*===========================================================================*/
/** @brief Check whether specific campaign is blacklisted (exists in Blacklist Table)
    @param[in] campaignID - ID of the checked campaign 
	@return true when campaign is blacklisted , false otherwise
*/
bool ATMLIB_MPL_Blacklist_IsCampaignBlacklisted(uint32_t campaignID);

/*===========================================================================*/
/** @brief Load Blacklist RAM Table from NVRAM (Prefs)
	@return ATMLIB_STATUS_OK when Blacklist RAM Table is loaded from NVRAM successfully
*/
SYSTEM_STATUS ATMLIB_MPL_Blacklist_Prefs_LoadBlacklistTable(void);

/*===========================================================================*/
/** @brief Store Blacklist Table from RAM to NVRAM (Prefs)
	@return ATMLIB_STATUS_OK when Blacklist RAM Table is stored to NVRAM successfully
*/
SYSTEM_STATUS ATMLIB_MPL_Blacklist_Prefs_StoreBlacklistTable(void);


#ifdef __cplusplus
}
#endif
#endif /* ATMLIB_MPL_BLACKLIST_MESSAGE_H */

