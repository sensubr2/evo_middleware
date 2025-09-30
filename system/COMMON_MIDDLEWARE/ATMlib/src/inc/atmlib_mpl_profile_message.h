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

/** @mainpage atmlib mpl profile message

      @author Aharon Mazor
      @date 03/1/2010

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

#ifndef ATMLIB_MPL_PROFILE_MESSAGE_H
#define ATMLIB_MPL_PROFILE_MESSAGE_H

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "system_common.h"

/* project include files */
#include "atmlib_common.h"
#include "memman_api.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/** @brief The API status defines */
#define ATMLIB_MPL_PM_STATUS_OK					SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_PM, SEVERITY_NONE, 0) 
												/*!< @brief Success status for ATMLIB_MPL_PM */
#define ATMLIB_MPL_PM_STATUS_ERROR				SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_PM, SEVERITY_SEVERE, 3)
												/*!< @brief General error status for ATMLIB_MPL_PM */
#define ATMLIB_MPL_PM_STATUS_NOT_INIT			SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_PM, SEVERITY_SEVERE, 5)
												/*!< @brief The ATMLIB_MPL_PM is not initialized */
#define ATMLIB_MPL_PM_STATUS_OUT_OF_RESOURCES	SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_MPL_PM, SEVERITY_SEVERE, 8)
												/*!< @brief The ATMLIB_MPL_PM is out of resources */

#define PM_CONFIG_FILE_SECTION_NAME "ATM_MPL_PROFILE_MESSAGE_CONFIGURATION"
#define DEFAULT_MAX_PAM_SIZE  256

/** @brief Profile message handle*/
typedef uint32_t ATMLIB_MPL_PM_HANDLE;
#define ATMLIB_MPL_PM_H_ILLEGAL ((ATMLIB_MPL_PM_HANDLE)0xffffffff)/*!< @brief illegal value for ATMLIB_MPL_PM_HANDLE*/
												
/** @brief Profile message callback - to be called when a new profile message arrives*/
typedef void (*ATMLIB_MPL_PM_CALLBACK)(ATMLIB_MPL_PM_HANDLE pm_handle, uint32_t msg_handle);

typedef enum SIGNAL_ATM_PROFILE_UPDATE_SERVICES_STATUS_
{
	SIGNAL_ATM_PROFILE_UPDATE_SERVICES_NONE,
    SIGNAL_ATM_PROFILE_UPDATE_SERVICES_UP,
    SIGNAL_ATM_PROFILE_UPDATE_SERVICES_DOWN,
    SIGNAL_ATM_PROFILE_UPDATE_SERVICES_LAST
} SIGNAL_ATM_PROFILE_UPDATE_SERVICES_STATUS;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Init this module, the funtion will return when the profile storage is ready. 
	@param[in] pMemPool		Pointer to memory pool for dynamic allocations
	@return ATMLIB_MPL_PM_STATUS_OK when the profile storage is ready
*/
SYSTEM_STATUS ATMLIB_MPL_PM_Init(MEMMAN_API_MemoryPoolHandle *pMemPool);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Close all the resoses used be the  profile storage module. 
	@return ATMLIB_MPL_PM_STATUS_OK when the profile storage is ready
*/
SYSTEM_STATUS ATMLIB_MPL_PM_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Register to get notifications when a new Profile message arrives. 
    @param[in] 
    @return ATMLIB_MPL_PM_STATUS_OK if ok, ATMLIB_MPL_PM_STATUS_ERROR otherwise  
*/
SYSTEM_STATUS ATMLIB_MPL_PM_RegisterCallback(ATMLIB_MPL_PM_CALLBACK pm_callback);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Unregister. 
    @param[in] 
    @return ATMLIB_MPL_PM_STATUS_OK if ok, ATMLIB_MPL_PM_STATUS_ERROR otherwise  
*/
SYSTEM_STATUS ATMLIB_MPL_PM_UnRegisterCallback(ATMLIB_MPL_PM_CALLBACK pm_callback);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Get Profile message. 
    @param[in]  pm_handle  PAM handle
    @param[out]  data          pointer to PAM buffer (MPL allocates buffer)
    @param[out]  length       size of PAM buffer (MPL allocates buffer)
	
    @return ATMLIB_MPL_PM_STATUS_OK if ok, ATMLIB_MPL_PM_STATUS_ERROR otherwise  
*/
SYSTEM_STATUS ATMLIB_MPL_PM_GetProfileMessage(ATMLIB_MPL_PM_HANDLE pm_handle, uint8_t ** data, uint32_t * length);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Release Profile message and free all resources. 
	       To be called when done with the PAM buffer, after calling ATMLIB_MPL_PM_GetProfileMessage()
    @param[in] 	pm_handle
    @return ATMLIB_MPL_PM_STATUS_OK if ok, ATMLIB_MPL_PM_STATUS_ERROR otherwise  
*/
SYSTEM_STATUS ATMLIB_MPL_PM_ReleaseProfileHandle(ATMLIB_MPL_PM_HANDLE pm_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Release Profile Message Handle - called when messages buffer is full
    @param[in] 	msg_handle - incoming message handle (RNC message handle)
    @return ATMLIB_MPL_PM_STATUS_OK if ok, ATMLIB_MPL_PM_STATUS_NOT_INIT if MPL is not initialized, ATMLIB_MPL_PM_STATUS_ERROR otherwise  
*/
SYSTEM_STATUS ATMLIB_MPL_PM_ReleaseMessageHandle(uint32_t msg_handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Signal to RNC that ATM is ready for it to register/unregister for profile update cb services
    @return ATMLIB_MPL_PM_STATUS_OK   
*/
SYSTEM_STATUS ATMLIB_MPL_PM_SignalProfileUpdateServicesUp(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Signal to RNC that ATM is no longer ready for it to register/unregister for profile update cb services
    @return ATMLIB_MPL_PM_STATUS_OK   
*/
SYSTEM_STATUS ATMLIB_MPL_PM_SignalProfileUpdateServicesDown(void);
/*===========================================================================*/

#ifdef __cplusplus
}
#endif
#endif /* ATMLIB_MPL_PROFILE_MESSAGE_H */

