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
 \Purpose: 
\*****************************************************************************/

#ifndef _CAMPMAN_H_
#define _CAMPMAN_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "system_common.h"

/* project include files */
#include "atmlib_common.h"
#include "atmlib_mpl_disk_man.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define CAMPMAN_STATUS_OK				            SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_CAMPMAN, SEVERITY_NONE, 0)	
#define CAMPMAN_STATUS_ASYNC			            SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_CAMPMAN, SEVERITY_NONE, 1) 
#define CAMPMAN_STATUS_NOT_FOUND		            SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_CAMPMAN, SEVERITY_NONE, 2)	
#define CAMPMAN_STATUS_DELETION_NOT_COMPLETED		SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_CAMPMAN, SEVERITY_NONE, 3)	
#define CAMPMAN_STATUS_UNSUPPORTED_EXTENSION_CLASS_ID SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_CAMPMAN, SEVERITY_NONE, 4)
#define CAMPMAN_STATUS_ERROR			            SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_CAMPMAN, SEVERITY_SEVERE, 5) 
#define CAMPMAN_STATUS_SYNTAX_ERROR		            SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_CAMPMAN, SEVERITY_SEVERE, 6) 
#define CAMPMAN_STATUS_DISABLED			            SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_CAMPMAN, SEVERITY_SEVERE, 7) 
#define CAMPMAN_STATUS_INVALID_PARAMS	            SYSTEM_MAKE_COMPONENT_STATUS(ATM_COMP_ID, E_ATMLIB_IF_INT_ID_CAMPMAN, SEVERITY_SEVERE, 8) 

#define UNLIMITED_MAX_IMPRESSIONS 0u
#define UNLIMITED_DAILY_IMPRESSIONS 0u
#define UNLIMITED_MIN_SPACING 0u
#define ROUND_ROBIN_ROTATION_METHOD  0U
#define CAPPED_ROTATION_METHOD  1U
#define DATE_TIME_ROTATION_METHOD  2U

typedef enum
{
    E_CAMPMAN_CAMPAIGN_TYPE_NONE            = 0,
    E_CAMPMAN_CAMPAIGN_TYPE_SUBSTITUTION    = 1,     /*0x01*/
    E_CAMPMAN_CAMPAIGN_TYPE_LIVE            = 2,     /*0x02*/
    E_CAMPMAN_CAMPAIGN_TYPE_CHILD           = 6,     /*0x06*/
    E_CAMPMAN_CAMPAIGN_TYPE_PARENT          = 7,     /*0x07*/
    E_CAMPMAN_CAMPAIGN_TYPE_LAST
}CAMPMAN_CAMPAIGN_TYPE;

typedef struct CAMPMAN_CAMPAIGN_LIMITATIONS_
{
	uint32_t	max_impressions;
	uint32_t	used_impressions;
	uint32_t	max_impressions_in_time_period;
	uint32_t	time_period_in_days;
	uint32_t	used_daily_impressions;
	uint32_t	last_impression_date;
	uint32_t	min_spacing;
}CAMPMAN_CAMPAIGN_LIMITATIONS;

typedef struct CAMPMAN_CRD_INFOS_
{
	uint32_t	expiration_date;
	uint32_t	deletion_time;
	uint16_t	daily_cap;
	uint16_t	house_hold_cap;
}CAMPMAN_CRD_INFOS;

typedef struct CAMPMAN_CAMPAIGN_COPY_ROTATION_DESCRIPTOR_
{
    SYSTEMTIME_TIMEDATE     m_nStartDateTime;
    SYSTEMTIME_TIMEDATE     m_nEndDateTime;
    uint32_t	            m_nNdsContentId;
    uint16_t                m_nNumImpressions;
    uint16_t                m_nNumUsedImpressions;
    uint8_t	                m_nRotation_Method;
    uint8_t                 m_nOrder;
    bool                    m_nEnforceAllCopy;
}CAMPMAN_CAMPAIGN_COPY_ROTATION_DESCRIPTOR;

typedef struct COPY_ROTATION_INTERNAL_CAMP_LIST_
{
    uint32_t                        internal_last_played_ad_id;
    uint32_t                        internal_number_of_copy_rotation_desc;
    uint32_t                        campaign_id;
    uint32_t                        last_selected_campaign_id;
    uint32_t                        internal_number_of_ad_instances_elements;
    uint32_t                        *ad_instances_array;
    CAMPMAN_CAMPAIGN_COPY_ROTATION_DESCRIPTOR   *copy_rotation;
    int32_t                         internal_last_played_ad_order;
}COPY_ROTATION_INTERNAL_CAMP_LIST; 

typedef struct PARENT_CAMPAIGN_DESCRIPTOR_STORAGE_
{
    CAMPMAN_CAMPAIGN_LIMITATIONS     parent_campaign_limitation;
    CAMPMAN_CAMPAIGN_TYPE            campaign_type;
    uint16_t                         promoId;
    uint16_t                         operatorSignaling;
}PARENT_CAMPAIGN_DESCRIPTOR_STORAGE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/** @brief Initialize and termenite the DPE module.
    @param[in] new_state		The new requested state 
    @param[in] handle		request handle
    @return CAMPMAN_STATUS_OK - for synchronous successes
		    CAMPMAN_STATUS_ASYNC - for asynchronous successes

	@note: E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN is allways synchronous
*/
SYSTEM_STATUS CAMPMAN_RunLevelRequest(ATM_RUN_LEVEL_REQUEST_STATE new_state, uint8_t handle);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Change the campman Enable/Disable state.
    @param[in] is_enabled		Ture to set the campman to enable, and false for disable
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_ChangeEnableState(bool is_enabled);
/*===========================================================================*/

/*===========================================================================*/
/**	@brief Send Viewing Report to UAM (and prevent impression for viewing less than 1 second of SA)
	@param[in] asset_type				Either Main or SA
	@param[in] ad_info					The identifier of the SA
	@param[in] viewing_event_type		the event type (start play, stop play, change speed)
	@param[in] report_session_type		live or playback
	@param[in] playback_info			Always sent(should never be NULL), 
										contains reported event time (seconds and milliseconds)
										and speed and position in milliseconds within SA (for playback only)
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS CAMPMAN_ViewingReport(ATM_COMMON_ASSET_TYPE				asset_type,
									 const ATM_COMMON_AD_INFO			*ad_info,
									 ATM_COMMON_VIEWING_EVENT_TYPE		viewing_event_type,
									 ATM_COMMON_REPORT_SESSION_TYPE		report_session_type,
									 const ATM_COMMON_AD_PLAYBACK_INFO	*playback_info);
/*===========================================================================*/

/*===========================================================================*/
/** @brief 
    @param[in] campaign_id		
    @param[out] campaign_type		
    @param[out] campaign_limitations		
    @return 
*/
SYSTEM_STATUS CAMPMAN_GetCampaignInfo(uint32_t						campaign_id, 
                                               CAMPMAN_CAMPAIGN_TYPE			*campaign_type,
                                               CAMPMAN_CAMPAIGN_LIMITATIONS	*campaign_limitations,
                                               bool                         *is_copy_rotation_campaign,
                                               uint32_t						*last_played_ad_id,
                                               int32_t                         *last_played_ad_order);
/*===========================================================================*/

/*===========================================================================*/
/** @brief 
    @param[out] campaign_recovery_enabled		
    @return 
*/
SYSTEM_STATUS CAMPMAN_GetCampaignRecoveryEnabled(bool *campaign_recovery_enabled);


/*===========================================================================*/
/** @brief 
    @param[out] campaign_recoverable_period		
    @return 
*/
SYSTEM_STATUS CAMPMAN_GetCampaignRecoveryPeriod(uint32_t *campaign_recoverable_period);

/*===========================================================================*/

/*===========================================================================*/
/** @brief 
    @param[out] max_ecovery_campaigns		
    @return 
*/
SYSTEM_STATUS CAMPMAN_GetMaxRecoveryCampaigns(uint32_t *max_recovery_campaigns);

/*===========================================================================*/
/** @brief 
    @param[in] campaign_id		
    @param[out] crd limitations		
    @return 
*/
SYSTEM_STATUS CAMPMAN_GetCrdInfo(uint32_t						campaign_id, 
								  CAMPMAN_CRD_INFOS	*campaign_limitations);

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
SYSTEM_STATUS CAMPMAN_GetAdInstances(uint32_t campaign_id,
									 uint32_t encoding_profile,
									 uint32_t avail_id,
									 uint32_t *ads_instances_buff,
									 uint32_t *buff_size);
/*===========================================================================*/

/*===========================================================================*/
/** @brief Notifies campman that the ADs are in use
    @param[in] ad_instance_id		
    @return 
*/
SYSTEM_STATUS CAMPMAN_NotifyAdInstanceInUse(uint32_t ad_instance_id);    
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Notifies campman that the ADs are not in use any more
    @param[in] ads_instance_id		
    @return 
*/
SYSTEM_STATUS CAMPMAN_NotifyAdInstanceNotInUse(uint32_t	ad_instance_id);    
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Notifies campman that the disk state has changed
    @param[in] ads_instance_id		
    @return 
*/
SYSTEM_STATUS CAMPMAN_HandleDiskStateChange(ATMLIB_MPL_DISK_MAN_STATE disk_state);    
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Is Live-Campaigns processing enabled by configuration
    @return true/false
*/
bool CAMPMAN_IsLiveCampaignProcessingEnabled(void);

/*===========================================================================*/

/*===========================================================================*/
/** @brief  Is Copy rotation child campaign enabled by configuration
    @return true/false
*/
bool CAMPMAN_IsCopyrotationChildcampaignFeatureEnabled(void);

/*===========================================================================*/

/*===========================================================================*/
/** @brief   Rename temp promo file to non temp name
	@retval  #ATM_STATUS_OK					The function has successfully returned
    @retval  #ATM_STATUS_ERROR              Rename failed
*/
SYSTEM_STATUS CAMPMAN_RenameTempPromoFile(void);
/*===========================================================================*/

/*===========================================================================*/
/** @brief   Retrieve temp promo file name
	@retval  #ATM_STATUS_OK					The function has successfully returned
    @retval  #ATM_STATUS_ERROR              Rename failed
*/
SYSTEM_STATUS CAMPMAN_GetPromoTempFileName(char *promo_file_name);
/*===========================================================================*/


/*===========================================================================*/
/**	@brief  Get the promo data associated with a campaign
            If there isn't any promo associated with this campaign then 0 is written
            in promo_data_length.
    @param[in]      campaign_id             Campaign id for which to retrieve the promo data	
	@param[in, out] promo_data 	            Buffer allocated by the client
	@param[in, out] promo_data_length 		In: Length of buffer allocated by clien,out length written into the buffer
	@retval  #ATM_STATUS_OK					The function has successfully returned
	@retval  #ATM_STATUS_BUFFER_TOO_SMALL	Buffer allocated by the client is too small for promo data
	@retval  #ATM_STATUS_NOT_FOUND	        No promo found		
	@retval  #ATM_STATUS_ERROR       		general error
*/
SYSTEM_STATUS CAMPMAN_GetPromoData(uint32_t    campaign_id,
                                   uint8_t    *promo_data,
                                   uint32_t   *promo_data_length);
/*===========================================================================*/

SYSTEM_STATUS CAMPMAN_MANAGER_GetPromoIndexTable(void);

/*===========================================================================*/
/** @brief   Retrieve Copy Rotation Properties from Ads table
    @param[in]  campaign_id		
    @param[out] pcopy_rotation		
    @param[out] buff_size	n - max buff size ; out actual number of rotation instances	
    @retval  #ATM_STATUS_OK					The function has successfully returned
    @retval  #ATM_STATUS_ERROR              Rename failed
*/
SYSTEM_STATUS CAMPMAN_GetCopyRotationInfo(uint32_t	campaign_id,
                                                   CAMPMAN_CAMPAIGN_COPY_ROTATION_DESCRIPTOR *pcopy_rotation,
                                                   uint32_t *buff_size);
/*===========================================================================*/
/** @brief   Retrieve Instances information based on Ads order sort type
    @param[in] campaign_id		
    @param[in] encoding_profile		
    @param[out] ads_instances_buff		
    @param[in,out] buff_size			 in - max buff size ; out actual buff size
    @retval  #ATM_STATUS_OK					The function has successfully returned
    @retval  #ATM_STATUS_ERROR              Rename failed
*/
SYSTEM_STATUS CAMPMAN_GetAdInstancesIdBasedOnAdOrder(uint32_t campaign_id,
                                                                   uint32_t encoding_profile,
                                                                   uint32_t *ads_instances_buff,
                                                                   uint32_t *buff_size);
/*===========================================================================*/
/** @brief   Retrieve Instances and Copy rotation information
    @param[in] campaign_id		
    @param[in] encoding_profile		
    @param[out] ads_instances_buff		
    @param[out] pcopy_rotation		
    @param[out] num_copy_rotation_desc		
    @param[out] num_ad_instances		
    @param[out] last_played_ad_id		
    @retval  #ATM_STATUS_OK	The function has successfully returned
    @retval  #ATM_STATUS_ERROR              Rename failed
*/
SYSTEM_STATUS CAMPMAN_GetAdInstancesAndCopyRotationInfo_cache(uint32_t   campaign_id,
                                                                             CAMPMAN_CAMPAIGN_COPY_ROTATION_DESCRIPTOR **pcopy_rotation,
                                                                             uint32_t *num_copy_rotation_desc,
                                                                             uint32_t encoding_profile,
                                                                             uint32_t **ads_instances_buff,
                                                                             uint32_t *num_ad_instances,
                                                                             uint32_t    *last_played_ad_id,
                                                                             int32_t    *last_played_ad_order);
/*===========================================================================*/
/** @brief  Updates internal used impression count and last played ad id
    @param[in] campaign_id		
    @param[in] internal_selected_ad_id		
    @param[in] internal_selected_instance_id		
    @retval  #ATM_STATUS_OK               The function has successfully returned
    @retval  #ATM_STATUS_ERROR              Rename failed
*/
SYSTEM_STATUS CAMPMAN_UpdateLocalImpressionsAndLastPlayedAdIdAndAdOrder(uint32_t  campaign_id,
                                                                                           uint32_t  internal_selected_ad_id,
                                                                                           uint32_t  internal_selected_instance_id,
                                                                                           int32_t   internal_selected_ad_order);

/*===========================================================================*/
/** @brief  Get selected ad instances ids associated with the campaign id and ad id, if any
     @param[in]     campaign_id 
     @param[in]     ad_id 
     @param[out]    ad_instances_id_buffer 
     @param[out]    buffer size      
    @return None
*/
SYSTEM_STATUS GetselectedAdInstancesId(uint32_t ad_id,uint32_t campaign_id,uint32_t *ad_instance_id_buff,uint32_t *buff_size);
/*===========================================================================*/
/** @brief   Retrieve Instances and Copy rotation information on Live and Recording
    @param[in] campaign_id		
    @param[in] encoding_profile		
    @param[out] ads_instances_buff		
    @param[out] pcopy_rotation		
    @param[out] num_copy_rotation_desc		
    @param[out] num_ad_instances		
    @param[out] last_played_ad_id		
    @retval  #ATM_STATUS_OK	The function has successfully returned
    @retval  #ATM_STATUS_ERROR              Rename failed
*/
SYSTEM_STATUS CAMPMAN_GetAdInstancesAndCopyRotationInfo_cache_Live(uint32_t	campaign_id,
   	                                                                               CAMPMAN_CAMPAIGN_COPY_ROTATION_DESCRIPTOR **pcopy_rotation,
   	                                                                               uint32_t *num_copy_rotation_desc,
   	                                                                               uint32_t encoding_profile,
   	                                                                               uint32_t **ads_instances_buff,
   	                                                                               uint32_t *num_ad_instances,
   	                                                                               uint32_t    *last_played_ad_id,
   	                                                                               int32_t    *last_played_ad_order);
/*===========================================================================*/
/** @brief  Get selected ad nds content id associated with the campaign id and ad id, if any
     @param[in]     campaign_id 
     @param[in]     ad_instance_id 
     @param[out]    nds_content_id 
    @return None
*/
SYSTEM_STATUS GetselectedAdId(uint32_t campaign_id,uint32_t ad_instance_id,uint32_t *selected_ad_id);
/*===========================================================================*/

/*===========================================================================*/
/** @brief  Freeing the avail id array and the reset the spotcount,and the replay flag on playback stop
    @return None
*/
SYSTEM_STATUS CAMPMAN_Free_avail_cache(void);

#endif /*_CAMPMAN_H_*/



