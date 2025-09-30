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

#ifndef _ATMLIB_MPL_PROPERTIES_H_
#define _ATMLIB_MPL_PROPERTIES_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/** @defgroup OBJECT_TYPE ATM MPL CAT Objects Types
	@brief Different objects in ATM MPL */
/** @addtogroup OBJECT_TYPE */
/* @{ */
#define ATMLIB_MPL_CAT_OBJECT_TYPE_UNDEF					0U		/**< @brief First value (UNDEF)	*/
#define ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN					1U		/**< @brief campaigns table */
#define ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS				2U		/**< @brief campaign ads table */
#define ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE				3U		/**< @brief ad instances table */
#define ATMLIB_MPL_CAT_OBJECT_TYPE_CAI						4U		/**< @brief campaigns-ads-instances (CAI) relation table */
#define ATMLIB_MPL_CAT_OBJECT_TYPE_CRD						5U		/**< @brief campaigns recovery table (CAI) */

/* @} */

/** @defgroup FILTER_TYPE ATM MPL CAT Filtes Types
	@brief Possible filtering options for a view */
/** @addtogroup FILTER_TYPE */
/* @{ */
#define ATMLIB_MPL_CAT_FILTER_TYPE_UNDEF					0U		/**< @brief First value (UNDEF)	*/
#define ATMLIB_MPL_CAT_FILTER_TYPE_CAMPAIGNS				1U		/**< @brief Campaigns object, no filter is applied */
#define ATMLIB_MPL_CAT_FILTER_TYPE_ADS						2U		/**< @brief Ads object, no filter is applied */
#define ATMLIB_MPL_CAT_FILTER_TYPE_INSTANCES				3U		/**< @brief Instances object, no filter is applied */
#define ATMLIB_MPL_CAT_FILTER_TYPE_CAI						4U		/**< @brief CAI object, no filter is applied */
#define ATMLIB_MPL_CAT_FILTER_TYPE_JOIN_ADS_CAI_INST		5U		/**< @brief Join of Ads, CAI, and Instances objects, no filter is applied */
#define ATMLIB_MPL_CAT_FILTER_TYPE_CRD              		6U		/**< @brief Campaign recovery data, no filter is applied */

/* @} */

/** @defgroup SORT_TYPE ATM MPL CAT Sorting Types
	@brief Options available for sorting a view */
/** @addtogroup SORT_TYPE */
/* @{ */
#define ATMLIB_MPL_CAT_SORT_TYPE_UNDEF						0U		/**< @brief First value (UNDEF)	*/
#define ATMLIB_MPL_CAT_SORT_TYPE_NONE						1U		/**< @brief  No sort is supplied */
#define ATMLIB_MPL_CAT_SORT_TYPE_CMP_CAMPAIGN_ID			2U		/**< @brief Order by: E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID */
#define ATMLIB_MPL_CAT_SORT_TYPE_CMP_CAMPAIGN_EXPIRATION	3U		/**< @brief Order by: E_ATMLIB_MPL_CAT_PROP_CMP_END_TIME */
#define ATMLIB_MPL_CAT_SORT_TYPE_ADS_ROTATION_ORDER			4U		/**< @brief Order by: E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ORDER */
#define ATMLIB_MPL_CAT_SORT_TYPE_ADS_ROTATION_TIME			5U		/**< @brief Order by: E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID, E_ATMLIB_MPL_CAT_PROP_ADS_START_DATE */
#define ATMLIB_MPL_CAT_SORT_TYPE_ADS_CAMPAIGN				6U		/**< @brief Order by: E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ID */
#define ATMLIB_MPL_CAT_SORT_TYPE_INST_INSTANCE_ID			7U		/**< @brief Order by: E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID */
#define ATMLIB_MPL_CAT_SORT_TYPE_CAI_IDS					8U		/**< @brief Order by: E_ATMLIB_MPL_CAT_PROP_CAI_CAMPAIGN_ID, E_ATMLIB_MPL_CAT_PROP_CAI_AD_ID, E_ATMLIB_MPL_CAT_PROP_CAI_AD_INSTANCE_ID */
#define ATMLIB_MPL_CAT_SORT_TYPE_CRD_EXPIRATION_DATE		9U		/**< @brief Order by: E_ATMLIB_MPL_CAT_PROP_CRD_EXPIRATION_DATE */
/* @} */

/** @defgroup SELECT_TYPE ATM MPL CAT Selects Types
	@brief Options available for select */
/** @addtogroup SELECT_TYPE */
/* @{ */
#define ATMLIB_MPL_CAT_SELECT_TYPE_UNDEF					0U		/**< @brief First value (UNDEF)	*/
#define ATMLIB_MPL_CAT_SELECT_TYPE_ALL						1U		
/**<	@brief Selects all the items from the supplied view. 
		- @b view @b filter: All filters 
		- @b view @b sort: All sorts 
		- @b mandatory_properties: None 
		- @b extension_properties: E_ATMLIB_MPL_CAT_PROP_CMP_IS_OBSOLETE, @n 
									E_ATMLIB_MPL_CAT_PROP_ADS_IS_OBSOLETE, @n
									E_ATMLIB_MPL_CAT_PROP_CAI_IS_OBSOLETE, @n 
									E_ATMLIB_MPL_CAT_PROP_INST_REFERENCE_COUNT @n 
									E_ATMLIB_MPL_CAT_PROP_INST_IN_USE_COUNT @n
									E_ATMLIB_MPL_CAT_PROP_INST_IS_NEW @n
									E_ATMLIB_MPL_CAT_PROP_CMP_LAST_IMPRESSION_DATE
		@note This select type without parameters can be used to affect all 
		the items in a particular object */
#define ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CAMPAIGN				2U		
/**<	@brief Selects campaign data by campaign properties. 
		- @b view @b filter:	ATMLIB_MPL_CAT_FILTER_TYPE_CAMPAIGNS
		- @b view @b sort: ATMLIB_MPL_CAT_SORT_TYPE_CMP_CAMPAIGN_ID
		- @b mandatory_properties: E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID
		- @b extension_properties: None */ 
#define ATMLIB_MPL_CAT_SELECT_TYPE_ADS_CAMPAIGN				3U	
/**<	@brief Selects from campaign ads all the ads for a certain campaign. 
		- @b view @b filter:	ATMLIB_MPL_CAT_FILTER_TYPE_ADS
		- @b view @b sort: ATMLIB_MPL_CAT_SORT_TYPE_ADS_ROTATION_ORDER, @n 
							ATMLIB_MPL_CAT_SORT_TYPE_ADS_ROTATION_TIME, @n 
							ATMLIB_MPL_CAT_SORT_TYPE_ADS_CAMPAIGN
		- @b mandatory_properties: E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID
		- @b extension_properties: E_ATMLIB_MPL_CAT_PROP_ADS_IS_OBSOLETE */ 
#define ATMLIB_MPL_CAT_SELECT_TYPE_ADS_ADS					4U	
/**<	@brief Selects from campaign ads a certain ad (by campaign id, ad id). 
		- @b view @b filter:	ATMLIB_MPL_CAT_FILTER_TYPE_ADS
		- @b view @b sort: ATMLIB_MPL_CAT_SORT_TYPE_ADS_CAMPAIGN
		- @b mandatory_properties: E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID, @n 
									E_ATMLIB_MPL_CAT_PROP_ADS_AD_ID
		- @b extension_properties: None */ 
#define ATMLIB_MPL_CAT_SELECT_TYPE_INST_INSTANCES			5U		
/**<	@brief Selects from instances a instance. 
		- @b view @b filter:	ATMLIB_MPL_CAT_FILTER_TYPE_INSTANCES
		- @b view @b sort: ATMLIB_MPL_CAT_SORT_TYPE_INST_INSTANCE_ID
		- @b mandatory_properties: E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID
		- @b extension_properties: E_ATMLIB_MPL_CAT_PROP_INST_REFERENCE_COUNT	
						    E_ATMLIB_MPL_CAT_PROP_INST_IN_USE_COUNT */
#define ATMLIB_MPL_CAT_SELECT_TYPE_CAI_CAMPAIGN				6U		
/**<	@brief Selects from CAI all recored for a certain campaign. 
		- @b view @b filter:	ATMLIB_MPL_CAT_FILTER_TYPE_CAI
		- @b view @b sort: ATMLIB_MPL_CAT_SORT_TYPE_CAI_IDS
		- @b mandatory_properties: E_ATMLIB_MPL_CAT_PROP_CAI_CAMPAIGN_ID
		- @b extension_properties: E_ATMLIB_MPL_CAT_PROP_CAI_IS_OBSOLETE */ 
#define ATMLIB_MPL_CAT_SELECT_TYPE_CAI_INSTANCE				7U		
/**<	@brief Selects from CAI a recored with a certain campaign id, ad id, and instance id. 
		- @b view @b filter:	ATMLIB_MPL_CAT_FILTER_TYPE_CAI
		- @b view @b sort: ATMLIB_MPL_CAT_SORT_TYPE_CAI_IDS
		- @b mandatory_properties: E_ATMLIB_MPL_CAT_PROP_CAI_CAMPAIGN_ID, @n 
									E_ATMLIB_MPL_CAT_PROP_CAI_AD_ID, @n 
									E_ATMLIB_MPL_CAT_PROP_CAI_AD_INSTANCE_ID
		- @b extension_properties: None */ 
#define ATMLIB_MPL_CAT_SELECT_TYPE_JOIN_CAMPAIGN			8U		
/**<	@brief Selects from CAI a recored with a certain campaign id, ad id, and instance id. 
		- @b view @b filter:	ATMLIB_MPL_CAT_FILTER_TYPE_JOIN_ADS_CAI_INST
		- @b view @b sort: ATMLIB_MPL_CAT_SORT_TYPE_ADS_CAMPAIGN, @n 
							ATMLIB_MPL_CAT_SORT_TYPE_ADS_ROTATION_ORDER, @n 
							ATMLIB_MPL_CAT_SORT_TYPE_ADS_ROTATION_TIME
		- @b mandatory_properties: E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID
		- @b extension_properties: E_ATMLIB_MPL_CAT_PROP_INST_ENCODING_PROFILE
						   E_ATMLIB_MPL_CAT_PROP_INST_REFERENCE_COUNT
						   E_ATMLIB_MPL_CAT_PROP_INST_AVAILABLE_STATUS						   */
#define ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CRD      			9U		
/**<    @brief Selects from CRD with a certain campaign id.
        - @b view @b filter:    ATMLIB_MPL_CAT_FILTER_TYPE_CAMPAIGNS
        - @b view @b sort: ATMLIB_MPL_CAT_SORT_TYPE_CMP_CAMPAIGN_ID
        - @b mandatory_properties: E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID
        - @b extension_properties: None */ 
#define ATMLIB_MPL_CAT_SELECT_TYPE_EXPIRED_CRD              10U
/**<    @brief Selects from CRD with an expiration date lower than parameter
        - @b view @b filter:    ATMLIB_MPL_CAT_FILTER_TYPE_CAMPAIGNS
        - @b view @b sort: ATMLIB_MPL_CAT_SORT_TYPE_CRD_EXPIRATION_DATE
        - @b mandatory_properties: E_ATMLIB_MPL_CAT_PROP_CRD_CAMPAIGN_ID
        - @b extension_properties: None */ 
/* @} */

#define ATMLIB_MPL_CAT_SELECT_TYPE_CMP_COPY_ROTATION		11U		
/**<    @brief Selects from CMP with an IS_COPY_ROTATION and CAMPAIGN ID
        - @b view @b filter:    ATMLIB_MPL_CAT_FILTER_TYPE_CAMPAIGNS
        - @b view @b sort: ATMLIB_MPL_CAT_SORT_TYPE_NONE
        - @b mandatory_properties: E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID
        - @b mandatory_properties: E_ATMLIB_MPL_CAT_PROP_CMP_IS_COPY_ROTATION
        - @b extension_properties: None */ 
/* @} */

#define ATMLIB_MPL_CAT_SELECT_TYPE_CAI_CAMPAIGN_ADS		    12U		
/**<    @brief Selects from CAI with an CAI_CAMPAIGN ID and CAI_AD_ID
        - @b view @b filter:    ATMLIB_MPL_CAT_FILTER_TYPE_CAI
        - @b view @b sort: ATMLIB_MPL_CAT_SORT_TYPE_NONE
        - @b mandatory_properties: E_ATMLIB_MPL_CAT_PROP_CAI_CAMPAIGN_ID
        - @b mandatory_properties: E_ATMLIB_MPL_CAT_PROP_CAI_AD_ID
        - @b extension_properties: None */ 
/* @} */

#define ATMLIB_MPL_CAT_SELECT_TYPE_CAI_CAMPAIGN_INSTANCE    13U		
/**<    @brief Selects from CAI with an CAI_CAMPAIGN ID and CAI_AD_INSTANCE_ID
        - @b view @b filter:    ATMLIB_MPL_CAT_FILTER_TYPE_CAI
        - @b view @b sort: ATMLIB_MPL_CAT_SORT_TYPE_NONE
        - @b mandatory_properties: E_ATMLIB_MPL_CAT_PROP_CAI_CAMPAIGN_ID
        - @b mandatory_properties: E_ATMLIB_MPL_CAT_PROP_CAI_AD_INSTANCE_ID
        - @b extension_properties: None */ 
/* @} */

/** @defgroup CAT_PROPERTIES ATM MPL Catalog Properties
	@brief ATMLIB MPL Catalog Properties */
/** @addtogroup CAT_PROPERTIES */
/* @{ */

/** @defgroup PROP_RANGE Properties ranges
	@brief The Properties possible ranges */
/** @addtogroup PROP_RANGE */
/* @{ */
#define ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL	1U			/**< @brief  Start Range for Campaign object type (table) */
#define ATMLIB_MPL_CAT_PROP_RANGE_END_CAMPAIGN_TBL		100U			/**< @brief  End Range for Campaign object type (table) */

#define ATMLIB_MPL_CAT_PROP_RANGE_START_ADS_TBL			101U			/**< @brief  Start Range for Campaign ads object type (table) */
#define ATMLIB_MPL_CAT_PROP_RANGE_END_ADS_TBL			200U			/**< @brief  End Range for Campaign ads object type (table) */

#define ATMLIB_MPL_CAT_PROP_RANGE_START_INSTANCE_TBL	201U			/**< @brief  Start Range for Instance object type (table)*/
#define ATMLIB_MPL_CAT_PROP_RANGE_END_INSTANCE_TBL		300U			/**< @brief  End Range for Instance object type (table)*/

#define ATMLIB_MPL_CAT_PROP_RANGE_START_CAI_TBL			301U			/**< @brief  Start Range for CAI object type (table)*/
#define ATMLIB_MPL_CAT_PROP_RANGE_END_CAI_TBL			400U			/**< @brief  End Range for CAI object type (table)*/

#define ATMLIB_MPL_CAT_PROP_RANGE_START_CRD_TBL			401U			/**< @brief  Start Range for CRD object type (table)*/
#define ATMLIB_MPL_CAT_PROP_RANGE_END_CRD_TBL			500U			/**< @brief  End Range for CRD object type (table)*/

/* @} */

#define	E_ATMLIB_MPL_CAT_PROP_UNDEF					0U		/**< @brief First value (UNDEF)	*/

/** @defgroup CAT_PROP_CMP Campaign Table
	@brief Campaign Table */
/** @addtogroup CAT_PROP_CMP */
/* @{ */
#define	E_ATMLIB_MPL_CAT_PROP_CMP_ENTRY_ID 				(ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL)			/*!< @brief 
														@generic Unique sequential id (generated by the DB)	
														@prop_type numeric, size: #uint32_t */
#define	E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID 			(ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL + 1U)		/*!< @brief 
														@generic Campaign identifier						
														@prop_type numeric, size: #uint32_t */
#define	E_ATMLIB_MPL_CAT_PROP_CMP_VERSION				(ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL + 2U)		/*!< @brief 
														@generic Campaign version.							
														@prop_type numeric, size: #uint8_t */
#define	E_ATMLIB_MPL_CAT_PROP_CMP_TYPE					(ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL + 3U)		/*!< @brief
														@generic The Campaign type.	
														@prop_type numeric, size: #uint8_t */
#define E_ATMLIB_MPL_CAT_PROP_CMP_ROTATION_METHOD		(ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL + 4U)		/*!< @brief
														@generic The Campaign is obsolete.	
														@prop_type byte, size: #uint8_t */
#define	E_ATMLIB_MPL_CAT_PROP_CMP_START_TIME			(ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL + 5U)		/*!< @brief
														@generic The Campaign start time.	      
														@prop_type numeric, size: #uint32_t */
#define	E_ATMLIB_MPL_CAT_PROP_CMP_END_TIME				(ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL + 6U)		/*!< @brief 
														@generic The Campaign end time.
														@prop_type numeric, size: #uint32_t */
#define	E_ATMLIB_MPL_CAT_PROP_CMP_MAX_IMPRESSIONS		(ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL + 7U)		/*!< @brief 
														@generic The Campaign Max number of impressions.
														@prop_type numeric, size: #uint16_t */
#define	E_ATMLIB_MPL_CAT_PROP_CMP_NUM_USED_IMPRESSIONS	(ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL + 8U)		/*!< @brief 
														@generic The number the Campaign was viewed.
														@prop_type numeric, size: #uint16_t */
#define E_ATMLIB_MPL_CAT_PROP_CMP_LAST_IMPRESSION_DATE	(ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL + 9U)		/*!< @brief 
														@generic The last date the Campaign was viewed.	
														@prop_type numeric, size: #uint32_t */
#define E_ATMLIB_MPL_CAT_PROP_CMP_LAST_PLAYED_AD_ID		(ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL + 10U)		/*!< @brief
														@generic The last viewed ad id.				
														@prop_type numeric, size: #uint32_t */
#define E_ATMLIB_MPL_CAT_PROP_CMP_SPACING				(ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL + 11U)		/*!< @brief
														@generic The required spacing between two impressions of the same campaign.				
														@prop_type numeric, size: #uint32_t */
#define E_ATMLIB_MPL_CAT_PROP_CMP_FREQUENCY_CAP			(ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL + 12U)		/*!< @brief
														@generic The maximum number of impressions for a specified period (a day)				
														@prop_type numeric, size: #uint32_t */
#define E_ATMLIB_MPL_CAT_PROP_CMP_NUM_SHOWN_IMPRESSIONS_IN_CAP	(ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL + 13U)	/*!< @brief
																@generic The shown number of impressions for a specified period (a day)				
																@prop_type numeric, size: #uint32_t */
#define E_ATMLIB_MPL_CAT_PROP_CMP_IS_OBSOLETE			(ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL + 14U)		/*!< @brief
														@generic The Campaign is obsolete.	
														@prop_type boolean, size: #bool */
#define E_ATMLIB_MPL_CAT_PROP_CMP_OPERATOR_SIGNALING    (ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL + 15U)/*!< @brief
														@generic operator signaling info				
														@prop_type numeric, size: #uint32_t */
#define E_ATMLIB_MPL_CAT_PROP_CMP_PROMO_ID              (ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL + 16U)/*!< @brief
                                                        @generic promo associated with this campaign                
                                                        @prop_type numeric, size: #uint32_t */
																
#define E_ATMLIB_MPL_CAT_PROP_CMP_IS_COPY_ROTATION_CAMPAIGN  (ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL + 17U)		/*!< @brief
														@generic The Campaign is obsolete.	
														@prop_type boolean, size: #bool */

#define E_ATMLIB_MPL_CAT_PROP_CMP_LAST_PLAYED_AD_ORDER		(ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL + 18U)		/*!< @brief
														@generic The last viewed ad order.				
														@prop_type numeric, size: #int32_t */

#define	E_ATMLIB_MPL_CAT_PROP_CMP_LAST					(ATMLIB_MPL_CAT_PROP_RANGE_START_CAMPAIGN_TBL + 19U)	/* Dummy last property */

#if (E_ATMLIB_MPL_CAT_PROP_CMP_LAST > ATMLIB_MPL_CAT_PROP_RANGE_END_CAMPAIGN_TBL)
#error "Campaign Table exceed its range"
#endif
/* @} */

/** @defgroup CAT_PROP_ADS Campaign Ads Table
	@brief Campaign Ads Table */
/** @addtogroup CAT_PROP_ADS */
/* @{ */
#define E_ATMLIB_MPL_CAT_PROP_ADS_ENTRY_ID 				(ATMLIB_MPL_CAT_PROP_RANGE_START_ADS_TBL)		/*!< @brief 
														@generic Unique sequential id (generated by the DB)
														@prop_type numeric, size: #uint32_t */
#define E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID 			(ATMLIB_MPL_CAT_PROP_RANGE_START_ADS_TBL + 1U)	/*!< @brief 
														@generic Campaign identifier
														@prop_type numeric, size: #uint32_t */
#define E_ATMLIB_MPL_CAT_PROP_ADS_AD_ID					(ATMLIB_MPL_CAT_PROP_RANGE_START_ADS_TBL + 2U)	/*!< @brief 
														@generic Ad identifier.
														@prop_type numeric, size: #uint32_t */
#define E_ATMLIB_MPL_CAT_PROP_ADS_AD_ORDER				(ATMLIB_MPL_CAT_PROP_RANGE_START_ADS_TBL + 3U)	/*!< @brief 
														@generic The ad presentation order.
														@prop_type numeric, size: #uint8_t */
#define E_ATMLIB_MPL_CAT_PROP_ADS_MAX_IMPRESSIONS		(ATMLIB_MPL_CAT_PROP_RANGE_START_ADS_TBL + 4U)	/*!< @brief
														@generic The Ad Max number of impressions.
														@prop_type numeric, size: #uint16_t */
#define E_ATMLIB_MPL_CAT_PROP_ADS_NUM_USED_IMPRESSIONS	(ATMLIB_MPL_CAT_PROP_RANGE_START_ADS_TBL + 5U)	/*!< @brief
														@generic The number the Ad was viewed.
														@prop_type numeric, size: #uint16_t */
#define	E_ATMLIB_MPL_CAT_PROP_ADS_START_DATE			(ATMLIB_MPL_CAT_PROP_RANGE_START_ADS_TBL + 6U)	/*!< @brief 
														@generic The Ad start time.
														@prop_type numeric, size: #uint32_t */
#define	E_ATMLIB_MPL_CAT_PROP_ADS_IS_OBSOLETE			(ATMLIB_MPL_CAT_PROP_RANGE_START_ADS_TBL + 7U)	/*!< @brief 
														@generic The Ad is obsolete.
														@prop_type boolean, size: #bool */
#define	E_ATMLIB_MPL_CAT_PROP_ADS_END_DATE			    (ATMLIB_MPL_CAT_PROP_RANGE_START_ADS_TBL + 8U)	/*!< @brief 
														@generic The Ad End time.
														@prop_type numeric, size: #uint32_t */
#define E_ATMLIB_MPL_CAT_PROP_ADS_AD_ROTATION_METHOD	(ATMLIB_MPL_CAT_PROP_RANGE_START_ADS_TBL + 9U)	/*!< @brief 
														@generic The ad presentation order.
														@prop_type numeric, size: #uint8_t */
#define	E_ATMLIB_MPL_CAT_PROP_ADS_ENFORCE_ALL_COPY		(ATMLIB_MPL_CAT_PROP_RANGE_START_ADS_TBL + 10U)	/*!< @brief 
														@generic The Enforce All Copy Flag.
														@prop_type boolean, size: #bool */
#define	E_ATMLIB_MPL_CAT_PROP_ADS_LAST                 (ATMLIB_MPL_CAT_PROP_RANGE_START_ADS_TBL + 11U)	/* Dummy last property */

#if (E_ATMLIB_MPL_CAT_PROP_ADS_LAST > ATMLIB_MPL_CAT_PROP_RANGE_END_ADS_TBL)
#error "Campaign Ads Table exceed its range"
#endif
/* @} */

/** @defgroup CAT_PROP_INST Instance Table
	@brief Instance Table */
/** @addtogroup CAT_PROP_INST */
/* @{ */
#define	E_ATMLIB_MPL_CAT_PROP_INST_ENTRY_ID 			(ATMLIB_MPL_CAT_PROP_RANGE_START_INSTANCE_TBL)		/*!< @brief 
														@generic Unique sequential id (generated by the DB)
														@prop_type numeric, size: #uint32_t */

#define	E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID		(ATMLIB_MPL_CAT_PROP_RANGE_START_INSTANCE_TBL + 1U)	/*!< @brief 
														@generic The ad Instance id value - generated by the Headend for a specific content instance (UPID)
														@prop_type numeric, size: #uint32_t */

#define	E_ATMLIB_MPL_CAT_PROP_INST_ENCODING_PROFILE		(ATMLIB_MPL_CAT_PROP_RANGE_START_INSTANCE_TBL + 2U)	/*!< @brief 
														@generic Encoding profile value (generated by the Headend)
														@prop_type numeric, size: #uint32_t */

#define	E_ATMLIB_MPL_CAT_PROP_INST_REFERENCE_COUNT		(ATMLIB_MPL_CAT_PROP_RANGE_START_INSTANCE_TBL + 3U)	/*!< @brief 
														@generic Reference count
														@prop_type numeric, size: #uint32_t */
														
#define	E_ATMLIB_MPL_CAT_PROP_INST_IN_USE_COUNT		    (ATMLIB_MPL_CAT_PROP_RANGE_START_INSTANCE_TBL + 4U)	/*!< @brief 
														@generic In use count
														@prop_type numeric, size: #uint32_t */
														
#define	E_ATMLIB_MPL_CAT_PROP_INST_AVAILABLE_STATUS	    (ATMLIB_MPL_CAT_PROP_RANGE_START_INSTANCE_TBL + 5U)	/*!< @brief 
														@generic Availability status
														@prop_type numeric, size: #uint8_t */

#define	E_ATMLIB_MPL_CAT_PROP_INST_IS_NEW			    (ATMLIB_MPL_CAT_PROP_RANGE_START_INSTANCE_TBL + 6U)	/*!< @brief 
														@generic Is new instance in update menifest process
														@prop_type boolean, size: #bool */

#define	E_ATMLIB_MPL_CAT_PROP_INST_LAST					(ATMLIB_MPL_CAT_PROP_RANGE_START_INSTANCE_TBL + 7U)	/* Dummy last property */

#if (E_ATMLIB_MPL_CAT_PROP_INST_LAST > ATMLIB_MPL_CAT_PROP_RANGE_END_INSTANCE_TBL)
#error "Instance Table exceed its range"
#endif
/* @} */

/** @defgroup CAT_PROP_CAI CAI Table
	@brief Campaigns-ads-instances (CAI) Table */
/** @addtogroup CAT_PROP_CAI */
/* @{ */
#define	E_ATMLIB_MPL_CAT_PROP_CAI_ENTRY_ID 				(ATMLIB_MPL_CAT_PROP_RANGE_START_CAI_TBL)		/*!< @brief 
														@generic Unique sequential id (generated by the DB)
														@prop_type numeric, size: #uint32_t */

#define	E_ATMLIB_MPL_CAT_PROP_CAI_CAMPAIGN_ID 			(ATMLIB_MPL_CAT_PROP_RANGE_START_CAI_TBL + 1U)	/*!< @brief 
														@generic Campaign id 
														@prop_type numeric, size: #uint32_t */

#define	E_ATMLIB_MPL_CAT_PROP_CAI_AD_ID					(ATMLIB_MPL_CAT_PROP_RANGE_START_CAI_TBL + 2U)	/*!< @brief 
														@generic Ad ID
														@prop_type numeric, size: #uint32_t */

#define E_ATMLIB_MPL_CAT_PROP_CAI_AD_INSTANCE_ID		(ATMLIB_MPL_CAT_PROP_RANGE_START_CAI_TBL + 3U)	/*!< @brief 
														@generic Ad Instance ID (UPID)
														@prop_type numeric, size: #uint32_t */

#define	E_ATMLIB_MPL_CAT_PROP_CAI_IS_OBSOLETE			(ATMLIB_MPL_CAT_PROP_RANGE_START_CAI_TBL + 4U)	/*!< @brief 
														@generic The entry is obsolete.
														@prop_type boolean, size: #bool */

#define E_ATMLIB_MPL_CAT_PROP_CAI_LAST					(ATMLIB_MPL_CAT_PROP_RANGE_START_CAI_TBL + 5U)	/* Dummy last property */

#if (E_ATMLIB_MPL_CAT_PROP_INST_LAST > ATMLIB_MPL_CAT_PROP_RANGE_END_CAI_TBL)
#error "Campaigns-ads-instances (CAI) table exceed its range"
#endif
/** @defgroup CAT_PROP_CRD Campaign Recovery Data Table
	@brief Campaign Recovery Data Table */
/** @addtogroup CAT_PROP_CMP */
/* @{ */
#define	E_ATMLIB_MPL_CAT_PROP_CRD_ENTRY_ID 				(ATMLIB_MPL_CAT_PROP_RANGE_START_CRD_TBL)			/*!< @brief 
														@generic Unique sequential id (generated by the DB)	
														@prop_type numeric, size: #uint32_t */
#define	E_ATMLIB_MPL_CAT_PROP_CRD_CAMPAIGN_ID 			(ATMLIB_MPL_CAT_PROP_RANGE_START_CRD_TBL + 1U)		/*!< @brief 
														@generic Campaign identifier						
														@prop_type numeric, size: #uint32_t */
#define	E_ATMLIB_MPL_CAT_PROP_CRD_EXPIRATION_DATE		(ATMLIB_MPL_CAT_PROP_RANGE_START_CRD_TBL + 2U)		/*!< @brief 
														@generic campaign expiration date.							
														@prop_type numeric, size: #uint32_t */

#define	E_ATMLIB_MPL_CAT_PROP_CRD_DELETION_TIME 		(ATMLIB_MPL_CAT_PROP_RANGE_START_CRD_TBL + 3U)		/*!< @brief 
														@generic campaign expiration date.							
														@prop_type numeric, size: #uint32_t */

#define	E_ATMLIB_MPL_CAT_PROP_CRD_DAILY_CAP				(ATMLIB_MPL_CAT_PROP_RANGE_START_CRD_TBL + 4U)		/*!< @brief
														@generic The Campaign type.	
														@prop_type numeric, size: #uint16_t */
														
#define E_ATMLIB_MPL_CAT_PROP_CRD_HOUSEHOLD_CAP 		(ATMLIB_MPL_CAT_PROP_RANGE_START_CRD_TBL + 5U)		/*!< @brief
														@generic The Campaign is obsolete.	
														@prop_type byte, size: #uint16_t */
#define	E_ATMLIB_MPL_CAT_PROP_CRD_LAST					(ATMLIB_MPL_CAT_PROP_RANGE_START_CRD_TBL + 6U)	/* Dummy last property */

#if (E_ATMLIB_MPL_CAT_PROP_CRD_LAST > ATMLIB_MPL_CAT_PROP_RANGE_END_CRD_TBL)
#error "Campaign Table exceed its range"
#endif

/* @} */
/* @} */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

#endif      /* _ATMLIB_MPL_PROPERTIES_H_ */

