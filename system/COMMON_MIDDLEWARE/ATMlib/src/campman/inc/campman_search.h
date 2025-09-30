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

#ifndef _CAMPMAN_SEARCH_H_
#define _CAMPMAN_SEARCH_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"

/* project include files */
#include "campman_common.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief 
    @return 
*/
SYSTEM_STATUS CAMPMAN_SEARCH_Init(void); 
/*===========================================================================*/

/*===========================================================================*/
/** @brief 
    @return 
*/
SYSTEM_STATUS CAMPMAN_SEARCH_Term(void); 
/*===========================================================================*/

/*===========================================================================*/
/** @brief 
    @param[in] campaign_id		
    @param[out] campaign_type		
    @param[out] campaign_limitations
    @param[out] is_copy_rotation_campaign		
    @param[out] last_played_ad_id		
    @return 
*/
SYSTEM_STATUS CAMPMAN_SEARCH_GetCampaignType(uint32_t						campaign_id, 
                                                            CAMPMAN_CAMPAIGN_TYPE			*campaign_type,
                                                            CAMPMAN_CAMPAIGN_LIMITATIONS	*campaign_limitations,
                                                            bool                            *is_copy_rotation_campaign,
                                                            uint32_t						*last_played_ad_id,
                                                            int32_t                         *last_played_ad_order); 
/*===========================================================================*/
/*===========================================================================*/
/** @brief 
    @param[in] campaign_id		
    @param[out] operator signaling		
    @return 
*/
SYSTEM_STATUS CAMPMAN_SEARCH_GetCampaignOperatorSignaling(uint32_t			campaign_id, 
											              uint16_t			*operator_signaling); 
/*===========================================================================*/

/*===========================================================================*/
/** @brief 
    @param[in] campaign_id		
    @param[in] encoding_profile		
    @param[in] avail_id		
    @param[out] ads_instances_buff		
    @param[in,out] buff_size			 in - max buff size ; out actual buff size
    @return 

	@note: Only valid instances will be returned by the function
*/
SYSTEM_STATUS CAMPMAN_SEARCH_GetAdInstances(uint32_t	campaign_id,
											uint32_t	encoding_profile,
											uint32_t	avail_id,
											uint32_t	*ads_instances_buff,
											uint32_t	*buff_size);
/*===========================================================================*/

/*===========================================================================*/
/** @brief 
    @param[in]  campaign_id		
    @param[out] crd_limitations		
    @return 

	@note: Only valid instances will be returned by the function
*/
SYSTEM_STATUS CAMPMAN_SEARCH_CampaignRecoveryDataInfo(uint32_t          campaign_id, 
                                                      CAMPMAN_CRD_INFOS *crd_limitations);
/*===========================================================================*/

/*===========================================================================*/
/** @brief 
    @param[in]  campaign_id		
    @param[out] copy_rotation		
    @param[out] buff_size	n - max buff size ; out actual number of rotation instances		
    @return 
	@note: all the requested copy rotation information will be returned by the function
*/
SYSTEM_STATUS CAMPMAN_SEARCH_GetCopyRotationInfo(uint32_t  campaign_id,
                                                              CAMPMAN_CAMPAIGN_COPY_ROTATION_DESCRIPTOR *copy_rotation,
                                                              uint32_t *buff_size);

/*===========================================================================*/

/*===========================================================================*/
/** @brief 
    @param[in] campaign_id		
    @param[in] encoding_profile		
    @param[out] ads_instances_buff		
    @param[in,out] buff_size			 in - max buff size ; out actual buff size
    @return 
    @note: Only valid instances will be returned by the function
*/
SYSTEM_STATUS CAMPMAN_SEARCH_GetAdInstancesIdBasedOnAdOrder(uint32_t campaign_id,
                                                                              uint32_t encoding_profile,
                                                                              uint32_t *ads_instances_buff,
                                                                              uint32_t *buff_size);

/*===========================================================================*/

#endif /*_CAMPMAN_SEARCH_H_*/

