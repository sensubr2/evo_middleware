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
 \Purpose: XTT037 DirecTV project specific section for XTV Services
\*****************************************************************************/

#ifndef _X37_PROJ_H_
#define _X37_PROJ_H_

#ifdef __cplusplus
extern "C" {
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/** @addtogroup x37_catalog_data_operations  */
/* @{ */

#define XCATALOG_PRIVATE_DATA_MAX_LEN (256)   /*!< @brief max length for #E_XCATALOG_PROP_PRIVATE_DATA property */

#ifdef XTVSER_CONFIG_PROJECT_DLA
#define XCATALOG_MAX_TIER_FORMAT_DATA_LEN (23)   /*!< @brief max len of the local currency price format information */
#endif

/* @} */


/** @addtogroup x37_catalog_props  */
/* @{ */
/* Catalog properties. Only DTV properties belong here. */

#define E_XCATALOG_PROP_RATING ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 0))			/*!< @brief @DTV Program's parental rating.
										  @prop_type numeric, size: #XUSHORT */
#define E_XCATALOG_PROP_IS_ADULT ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 1))	   /*!< @brief @DTV The program contains adult content.
										  		@prop_type #XBOOL */
#define E_XCATALOG_PROP_INTERACTIVE_FLAGS ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 2))	/*!< @brief  @DTV The program's interactive flags.
										  		@prop_type numeric, size: #XUSHORT */
#define E_XCATALOG_PROP_EPISODE_TITLE ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 3))		/*!< @brief @DTV The program's episode title (for events belonging to a series).
										  		@prop_type string, max size = #MW_MAX_EVENT_NAME */
#define E_XCATALOG_PROP_CGMS ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 4))	/*!< @brief @DTV  The program's CGMS data.
									@prop_type numeric, size: #XUCHAR */
#define E_XCATALOG_PROP_BUY_WIN_START ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 5))		/*!< @brief @DTV The program's buying window start time.
										  		@prop_type numeric, size: #XULONG */
#define E_XCATALOG_PROP_BUY_WIN_END ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 6))		/*!< @brief @DTV The program's buying window end time.
										  		@prop_type numeric, size: #XULONG */
#define E_XCATALOG_PROP_WIN_PRICE ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 7))		/*!< @brief @DTV The program's event price.
										  		@prop_type numeric, size: #XULONG */
#define E_XCATALOG_PROP_SERIES_ID ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 8))      /*!< @brief @DTV The program's series ID.
										  @prop_type string, max size = #MW_MAX_SERIES_ID_SIZE */
#define E_XCATALOG_PROP_MATERIAL_ID ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 9))	/*!< @brief @DTV The program's Material ID.
										  	@prop_type numeric, size: #XUSHORT */
#define E_XCATALOG_PROP_MATERIAL_ID_VERSION ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 10))  /*!< @brief @DTV The program's Material ID version.
										  	@prop_type numeric, size: #XUCHAR */
#define E_XCATALOG_PROP_PLANNER_VISIBILITY ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 11))  /*!< @brief @DTV_NCU The visibility rules for the play planner.
										  		@prop_type numeric, size: #XULONG */
#define E_XCATALOG_PROP_PLANNER_SORT_ORDER ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 12))  /*!< @brief @DTV_NCU The sort order in the planner screen (for PUSH content).
										  		@prop_type numeric, size: #XUSHORT */
#define E_XCATALOG_PROP_PLANNER_SORT_SUB_ORDER ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 13)) /* @DTV_NCU sort sub order in the planner screen (for PUSH content).
										  		@prop_type numeric, size: #XUSHORT */

#define E_XCATALOG_PROP_CA_ENTITLED ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 14)) 	/*!< @brief @DTV Whether the event is entitled according to CA rules. This property is managed by the application.
										  @prop_type #XBOOL */

#define E_XCATALOG_PROP_CATEGORIES ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 15))		/*!< @brief @DTV The categories for this event.
										  @prop_type #XDATA, max data size = #MW_MAX_CATEGORY_DATA */
#define E_XCATALOG_PROP_CREDIT_NAMES ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 16))		/*!< @brief @DTV The credit name system entries for this event.
										  		@prop_type #XDATA, max size = #MW_MAX_CREDIT_NAME_DATA */
#define E_XCATALOG_PROP_PRIVATE_DATA ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 17))		/*!< @brief @DTV_NCU The private EPG data.
										  		@prop_type #XDATA, max size = #MW_MAX_EVENT_SYNOPSIS */
#define E_XCATALOG_PROP_PRIVATE_DATA_LEN ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 18))	/*!< @brief @DTV_NCU The length of #E_XCATALOG_PROP_PRIVATE_DATA.
										  		@prop_type numeric, size: #XULONG */
#define E_XCATALOG_PROP_OVERRIDE_PARENTAL_STATUS ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 19)) /*!< @brief @PSCLite parental rating status.
										  		@prop_type numeric, size: #XUCHAR */
#define E_XCATALOG_PROP_STRATEGY_AUTOTUNE ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 20))    /*!< @brief @PSCLite whether event is set for auto-tune.
										  		@prop_type #XBOOL*/
#define E_XCATALOG_PROP_PURCHASE_TIME ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 23))     /*!< @brief @DTV Purchase time.
									 		@prop_type numeric, size: #XULONG */

#ifdef  XTVSER_CONFIG_PROJECT_DLA
#define E_XCATALOG_PROP_IS_IPPV_REPORTED ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 21))   /*!< @brief @DLA Whether an IPPV event was reported via callback.
									 		@prop_type #XBOOL */
#define E_XCATALOG_PROP_TIER_NAME ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 22))         /*!< @brief @DLA Event price using tier terms.
									 		@prop_type numeric, size: #XULONG */
#define E_XCATALOG_PROP_TIER_TABLE_DATA ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 24))   /*!< @brief @DLA Tier table data.
									 		@prop_type  #XDATA, max size = #MW_MAX_TIER_TABLE_LEN */
#define E_XCATALOG_PROP_TIER_TABLE_LEN ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 25))    /*!< @brief @DLA Tier table actual length.
									 		@prop_type numeric, size: #XUSHORT */
#define E_XCATALOG_PROP_TIER_TABLE_STATUS ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 26))  /*!< @brief @DLA Whether tier table data is valid, values are define in #MW_TIER_TABLE_STATUS.
									 		 @prop_type numeric, size: #XUCHAR */
#define E_XCATALOG_PROP_TIER_FORMAT_DATA ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 27))       /*!< @brief @DLA Tier table price format data.
									 		@prop_type  #XDATA, max size = #XCATALOG_MAX_TIER_FORMAT_DATA_LEN */
#define E_XCATALOG_PROP_TIER_FORMAT_DATA_LEN ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 28))   /*!< @brief @DLA Tier table price format data  length.
									 		@prop_type numeric, size: #XULONG */
#endif

#define E_XCATALOG_PROP_CA_VIEW_TIME ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 29))     /*!< @brief @DTV CA View time.
									 		@prop_type numeric, size: #XULONG */


#define E_XCATALOG_PROP_CONTENT_ID_FORMAT ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 30))     /*!< @brief @DTV Content identifier.
									 		@prop_type numeric, size: #XULONG */
#define E_XCATALOG_PROP_CONTENT_ID_TYPE ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 31))     /*!< @brief @DTV Content identifier.
									 		@prop_type numeric, size: #XULONG */
#define E_XCATALOG_PROP_CONTENT_PRIMARY_ID_HIGH ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 32))     /*!< @brief @DTV Content identifier.
									 		@prop_type numeric, size: #XULONG */
#define E_XCATALOG_PROP_CONTENT_PRIMARY_ID_LOW ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 33))     /*!< @brief @DTV Content identifier.
									 		@prop_type numeric, size: #XULONG */
#define E_XCATALOG_PROP_CONTENT_SECONDARY_ID_HIGH ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 34))     /*!< @brief @DTV Content identifier.
									 		@prop_type numeric, size: #XULONG */
#define E_XCATALOG_PROP_CONTENT_SECONDARY_ID_LOW ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 35))     /*!< @brief @DTV Content identifier.
									 		@prop_type numeric, size: #XULONG */

/* @} */

/** @addtogroup x37_catalog_filter_sort  */
/* @{ */

/* Possible filtering options for a catalog that are DirecTV specific.  */
#define E_XFILTER_PLANNER_SHOWINGS ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 0))  /*!< @brief Filter all events to be shown in the "Play Showings" DTV screen. */
#define E_XFILTER_PLANNER_DVR_SERVICES ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 1))   /*!< @brief Events to be shown in the "Play DVR Services" DTV screen. */
#define E_XFILTER_HISTORY ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 2))     /*!< @brief Filter all events to be shown in the "History" DTV screen. */
#define E_XFILTER_TODO ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 3))        /*!< @brief Filter all events to be shown in the "TODO" DTV screen. */
#define E_XFILTER_TODO_SEMS ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 4))		/*!< @brief Filter all events in TODO list plus disappeared events that are monitored by SEMS.
									(Used by XPUSH to limit number of bookings.) */
#define E_XFILTER_PLANNER_SHOWINGS_NO_ADULT ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 5)) /*!< @brief events to be shown in the "play showings" DTV screen excluding the adult events*/
#define E_XFILTER_PLANNER_DVR_SERVICES_NO_ADULT ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 6)) /*!< @brief events to be shown in the "play DVR Services" DTV screen excluding the adult events*/
#define E_XFILTER_IPPV_NO_ADULT ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 7)) /*!< @brief IPPV events excluding the adult events */
#define E_XFILTER_HISTORY_NO_ADULT ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 8)) /*!< @brief events to be shown in the "history" DTV screen excluding the adult events */
#define E_XFILTER_TODO_NO_ADULT ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 9))	/*!< @brief events to be shown in the "TODO" DTV screen excluding the adult events*/
#define E_XFILTER_AUTOTUNE ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 10)) 			/*!< @brief All items that are within the auto-tune category (past, present, future). */
#define E_XFILTER_MANUAL_AUTOTUNE ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 11)) /*!< @brief All Items that are marked as manual auto-tune. */

/* Possible sorting options for a catalog that are DirecTV specific.  */
#define E_XSORT_PLANNER_DVR_SERVICES ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 0)) /*!< @brief Sort by display order, they by start time, and then by event name.*/
#define E_XSORT_PLANNER_DVR_SERVICES_GROUP ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 1)) /*!< @brief Sort by group for the above. */
#define E_XSORT_TITLE_AZ ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 2)) /*!< @brief Sort by recording, then by event name (alphabetically), and then by start time. */
#define E_XSORT_TITLE_AZ_GROUP ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 3)) /*!< @brief Sort by group for the above. */
#define E_XSORT_TITLE_ZA ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 4)) /*!< @brief Sort by recording, then by event name (in reverse alphabetical order), and then by start time.*/
#define E_XSORT_TITLE_ZA_GROUP ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 5)) /*!< @brief Sort by group for the above. */
#define E_XSORT_DATE_NEW ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 6)) /*!< @brief Sort by start time, then by event name, and then by channel.*/
#define E_XSORT_DATE_NEW_GROUP ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 7)) /*!< @brief Sort by group for the above. */
#define E_XSORT_DATE_OLD ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 8 )) /*!< @brief Sort by start time ascending, then by event name, and then by channel.*/
#define E_XSORT_DATE_OLD_GROUP ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 9)) /*!< @brief Sort by group for the above. */
#define E_XSORT_DISK_EXPIRATION_FIRST ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 10)) /*!< @brief Sort by recording, and then by immediate disk conflict.*/
#define E_XSORT_DISK_EXPIRATION_FIRST_GROUP ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 11)) /*!< @brief Sort by group for the above */
#define E_XSORT_DISK_EXPIRATION_LAST ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 12)) /*!< @brief Sort by recording, and then by immediate disk conflict reverse.*/
#define E_XSORT_DISK_EXPIRATION_LAST_GROUP ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 13)) /*!< @brief Sort by group for the above.*/
#define E_XSORT_CHANNEL_HIGH ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 14)) /*!< @brief Sort by recording, then by channel, and then by event name.*/
#define E_XSORT_CHANNEL_HIGH_GROUP ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 15)) /*!< @brief Sort by group for the above.*/
#define E_XSORT_CHANNEL_LOW ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 16)) /*!< @brief Sort by recording, then by channel in ascending order, and then by event name.*/
#define E_XSORT_CHANNEL_LOW_GROUP ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 17)) /*!< @brief Sort by group for the above. */
#define E_XSORT_PRICE_HIGH ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 18)) /*!< @brief Sort by recording, then by price, and then by event name.*/
#define E_XSORT_PRICE_HIGH_GROUP ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 19)) /*!< @brief Sort by group for the above. */
#define E_XSORT_PRICE_LOW ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 20)) /*!< @brief Sort by recording, then by price in descending order, and then by event name.*/
#define E_XSORT_PRICE_LOW_GROUP ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 21)) /*!< @brief Sort by group for the above */

/* @} */

#ifdef __cplusplus
}
#endif

#endif      /* #ifndef _X37_PROJ_H_ */

