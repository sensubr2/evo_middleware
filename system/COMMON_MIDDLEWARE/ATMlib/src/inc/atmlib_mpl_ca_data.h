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

#ifndef ATMLIB_MPL_CA_DATA_H
#define ATMLIB_MPL_CA_DATA_H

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

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef enum _ATMLIB_MPL_CA_DATA_NOTIFY_TYPE 
{
	E_ATMLIB_MPL_CA_DATA_NOTIFY_TYPE_CA_SERVICE_ID_CHANGED,
	E_ATMLIB_MPL_CA_DATA_NOTIFY_TYPE_REGION_BITS_CHANGED,
	E_ATMLIB_MPL_CA_DATA_NOTIFY_TYPE_CARD_CHANGED,
} ATMLIB_MPL_CA_DATA_NOTIFY_TYPE;

typedef enum __ATMLIB_SUBSCRIPTION_STATUS
{
	E_ATMLIB_SUBSCRIPTION_STATUS_UNKNOWN,

	E_ATMLIB_SUBSCRIPTION_STATUS_DISABLED,
	E_ATMLIB_SUBSCRIPTION_STATUS_ENABLED,

	E_ATMLIB_SUBSCRIPTION_STATUS_LAST

}ATMLIB_SUBSCRIPTION_STATUS;

/** @brief ATM sub component callback - to be called upon CA data change */
typedef void (*ATMLIB_MPL_CA_DATA_CALLBACK)(ATMLIB_MPL_CA_DATA_NOTIFY_TYPE notify_type);

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Init this module
    @param[in] msg_callback 
	@return ATM_STATUS_OK if ok, ATM_STATUS_ERROR otherwise 
*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_Init(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Porting layer termination
	@return ATM_STATUS_OK if ok, ATM_STATUS_ERROR otherwise 
*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_Term(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Porting layer registration 
	@return ATM_STATUS_OK if ok, ATM_STATUS_ERROR otherwise 
*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_Register(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Unregister porting layer, before termination.
	@return ATM_STATUS_OK if ok, ATM_STATUS_ERROR otherwise 
*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_Unregister(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief . 
    @param[in] callback
    @return ATMLIB_STATUS_OK if ok, ATM_STATUS_ERROR otherwise  
*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_RegisterCallback(ATMLIB_MPL_CA_DATA_CALLBACK callback);
/*===========================================================================*/

/*===========================================================================*/
/** @brief . 
    @param[in] callback
    @return ATM_STATUS_OK if ok, ATM_STATUS_ERROR otherwise  
*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_UnRegisterCallback(ATMLIB_MPL_CA_DATA_CALLBACK callback);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Returns LDAI subscription status.
    @param[out] peSubscriptionStatus - LDAI subscription status
    @return ATM_STATUS_OK if ok, ATM_STATUS_ERROR otherwise
*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_GetSubscriptionStatus(ATMLIB_SUBSCRIPTION_STATUS* peSubscriptionStatus);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Returns subset bitmap of one region block.
    @param[in] start_location - start bit, 0 to 1024 
    @param[in] length	- bits length, < 256
    @param[out] region_bits - the returned requested bitmap
    @return ATM_STATUS_OK if ok, ATM_STATUS_ERROR otherwise

	@note Currently, in case non paired card is inserted, region_bits will return 0
		  TBD: Add new ATM state for which carousel will be closed but DB resources
		  will not be deleted.
	*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_GetCARegionBits(uint16_t start_location, uint8_t length, uint32_t *region_bits);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Returns min and max ca service ids
    @param[in] min_service_id
    @param[in] max_service_id
    @return ATM_STATUS_OK if ok, ATMLIB_STATUS_ERROR otherwise  
*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_GetCaServiceBoundaries(uint32_t *min_service_id, uint32_t *max_service_id);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Returns existance of a certain service id
    @param[in] ca_service_id
    @param[out] is_exists - whether the ca_service_id is enabled or not
	@return  
*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_CheckExistsServiceId(uint32_t ca_service_id, bool *is_exists);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Returns whether the current cached CA data is of a paired card 
	@param[out] pIsCache - true if valid paired cache is available
						   false if cache is not yet available or is available 
						   from a non-paired card
	@return ATMLIB_STATUS_OK if ok, ATM_STATUS_ERROR otherwise 
*/
SYSTEM_STATUS ATMLIB_MPL_CA_DATA_IsPairedCacheAvailable(bool *pIsValidCache);
/*===========================================================================*/


#ifdef __cplusplus
}
#endif
#endif /* ATMLIB_MPL_CA_DATA_H */

