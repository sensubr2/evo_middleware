/*****************************************************************************\
Copyright (c) NDS Limited 2005

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*****************************************************************************\
 \Purpose: Common internal interfaces in the Campaign Manager component
\*****************************************************************************/

#ifndef _CAMPMAN_DB_UPDATER_H_
#define _CAMPMAN_DB_UPDATER_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "stdint.h"
#include "system_common.h"
#include "systemtime.h"

/* project include files */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Set in_use of all instances to 0
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_InitializeInstancesInUse(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Set ref_counter of all instances to ref_count
    @param[in] ref_count		The reference count 
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_InitializeInstancesRefCount(uint32_t ref_count);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Set is_new of all instances to false
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_SetInstancesToNotNew(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Set in_obsolete of all Campaigns to true
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_SetCampaignsToObsolete(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Set in_obsolete of all Ads to true
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_SetAdsToObsolete(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Set in_obsolete of all CAI entries to true
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_SetCAIToObsolete(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Deletes all Campaigns where is_obsolete == true
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_DeleteObsoleteCampaigns(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Deletes all Ads where is_obsolete == true
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_DeleteObsoleteAds(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Deletes all CAI entries where is_obsolete == true
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_DeleteObsoleteCAI(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Deletes all instances where ref_counter == 0 and in_use == false
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_DeleteNotReferredInstances(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Deletes all instances where is_new == true
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_DeleteAllNewInstances(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @param[in] campaign_id		The Campaign identifier 
    @param[in] version			The Campaign version 
    @param[in] start_time		The Campaign start time
    @param[in] end_time			The Campaign end time
    @param[in] campaign_type	The campaign type 
    @param[in] is_copy_rotation_campaign	To differentiate between normal and copy rotation campaigns 
    @param[out] is_new			true if added a new campaign to the db 
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_InsertOrUpdateCampaign(uint32_t	campaign_id, 
														uint8_t		campaign_type,
														uint8_t		version,
														uint32_t	start_time,
														uint32_t	end_time,
														const CAMPMAN_CAMPAIGN_LIMITATIONS *campman_limitations,
                                                        uint16_t    operator_signaling,
                                                        uint16_t    promo_id,
                                                        bool        is_copy_rotation_campaign,
														bool		*is_new);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .Update capping counts from the CRD if this campaign is present in it
    @param[in] campaign_id		The Campaign identifier 
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_UpdateCappingValuesFromCrd(uint32_t campaign_id);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @param[in] campaign_id		The Campaign identifier 
    @param[in] ad_id			The ad identifier 
    @param[out] is_new			true if added a new ad to the db 
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_InsertOrUpdateAd(uint32_t	campaign_id, 
                                                                uint32_t	ad_id,
                                                                bool		*is_new);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @param[in] campaign_id		The Campaign identifier 
    @param[in] ad_id			The ad identifier 
    @param[in] instance_id		The ad instance identifier 
    @param[out] is_new			true if added a new ad to the db 
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_InsertOrUpdateCAIEntry(uint32_t	campaign_id, 
                                                                        uint32_t	ad_id,
                                                                        uint32_t	instance_id,
                                                                        bool		*is_new);
/*===========================================================================*/

/*===========================================================================*/
/** @brief .
    @param[in] instance_id		The ad instance identifier 
    @param[in] encoding_profile	Encoding profile value
    @param[out] is_new			true if added a new ad to the db 
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_InsertOrUpdateInstance(uint32_t	instance_id,
														uint32_t	encoding_profile,
														bool		*is_new);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Update the CRD table with obsolete campaigns
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_InsertOrUpdateCampaignRecoveryData(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Delete a campaign from the CRD table
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
    SYSTEM_STATUS CAMPMAN_DB_UPDATER_DeleteCampaignFromCrd(uint32_t campaign_id);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Resets daily caps for all campaigns to 0.
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_ResetCampaignsDailyCaps(void);
/*===========================================================================*/


/*===========================================================================*/
/** @brief update the promo ID in the campaign table
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_SetPromoId(uint32_t campaign_id,
                                                 uint16_t promo_id);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Reset the promo ID in the campaign table
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_ResetCampaignsPromoId(void);
/*===========================================================================*/


#endif /*_CAMPMAN_DB_UPDATER_H_*/

