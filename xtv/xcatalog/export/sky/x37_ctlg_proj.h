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
 \Purpose: XTT037 BSkyB project specific section for XTV Services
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

/** @brief Asset type */
typedef enum E_XIPVOD_ASSET_TYPE_ {
	E_XIPVOD_ASSET_TYPE_NONE = 0,     /*!< @brief  Undefined value */
	E_XIPVOD_ASSET_TYPE_STANDALONE,   /*!< @brief  Standalone asset */
	E_XIPVOD_ASSET_TYPE_COLLECTION_HEADER,  /*!< @brief A pull-VOD collection header entry. */
	E_XIPVOD_ASSET_TYPE_COLLECTION_MEMBER   /*!< @brief Asset which is a memeber of a collection. */
} E_XIPVOD_ASSET_TYPE;

typedef XUCHAR      XIPVOD_ASSET_TYPE; /*!< @brief one of the #E_XIPVOD_ASSET_TYPE values */

/** @brief Collapse category of event*/
typedef enum E_COLLAPSE_CATEGORY_ {
	E_COLLAPSE_CATEGORY_NONE = 0,  /*!< @brief  Undefined value */
	E_COLLAPSE_CATEGORY_STANDALONE,  /*!< @brief  Standalone catalog entry */
	E_COLLAPSE_CATEGORY_HEADER,    /*!< @brief An entry which is also a collapse header. */
	E_COLLAPSE_CATEGORY_MEMBER     /*!< @brief An entry which is also a member of a collapse group. */
} E_COLLAPSE_CATEGORY;

typedef XUCHAR      COLLAPSE_CATEGORY; /*!< @brief one of the #E_COLLAPSE_CATEGORY values */

/* @} */


/** @addtogroup x37_catalog_props  */
/* @{ */
/* Catalog properties. Only Sky+ properties belong here. */

#define 	   	E_XCATALOG_PROP_RATING ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 0))			/*!< @brief @SKY Program's parental rating.
										  @prop_type numeric, size: #XUSHORT */
#define 	   	E_XCATALOG_PROP_GENRE ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 1))			/*!< @brief @SKY Program's genre.
										  @prop_type numeric, size: #XUCHAR */
#define 	   	E_XCATALOG_PROP_VIDEO_PLUS_CODE ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 2))	/*!< @brief @SKY Program's video plus code.
										  		@prop_type string, max size = #MW_MAX_EVENT_SYNOPSIS */
#define 	   	E_XCATALOG_PROP_SPECIAL_MSG ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 3))		/*!< @brief @SKY Program's special message.
										  		@prop_type string, max size = #MW_MAX_EVENT_SYNOPSIS */

#define 	   	E_XCATALOG_PROP_SERIES_ID ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 4))		/*!< @brief @SKY The ID of the series to which this event belongs.
										  @prop_type numeric, size: #XULONG */

#define 	   	E_XCATALOG_PROP_PARENT_EVENT_VALID ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 5))	/*!< @brief @SKY Whether the parent event channel key is valid.
										  		@prop_type #XBOOL*/
#define 	   	E_XCATALOG_PROP_PARENT_CHANNEL_KEY ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 6))	/*!< @brief @SKY The channel key of the parent event.
										  		@prop_type numeric, size: #XUSHORT */

#define 	   	E_XCATALOG_PROP_BUY_WIN_START ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 7))		/*!< @brief @SKY The program's buying window start time.
										  		@prop_type numeric, size: #XULONG */
#define 	   	E_XCATALOG_PROP_BUY_WIN_END ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 8))		/*!< @brief @SKY The program's buying window end time.
										  		@prop_type numeric, size: #XULONG */
#define 	   	E_XCATALOG_PROP_WIN_PRICE ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 9))		/*!< @brief @SKY The program's event price.
										  @prop_type numeric, size: #XULONG */

#define 	   	E_XCATALOG_PROP_FECM_ID ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 10))		/*!< @brief @SKY The program's key to FECM.
										  @prop_type numeric, size: #XUSHORT */
#define 	   	E_XCATALOG_PROP_FLAGS ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 11))			/*!< @brief @SKY The event flags that are obtained from the schedule information.
										  @prop_type numeric, size: #XULONG */
#define 	   	E_XCATALOG_PROP_CA_FLAGS ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 12))		/*!< @brief @SKY The event's CA related flags that are obtained from the schedule information.
										  @prop_type numeric, size: #XUCHAR */
#define 	   	E_XCATALOG_PROP_PVOD_EXPIRY_WINDOW_START_TIME ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 13)) /*!< @brief @SKY The pVOD event expiry window start time (seconds in UTC).
										  @prop_type numeric, size: #XULONG */
#define 	   	E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 14))   /*!< @brief @SKY Whether event is in its pVOD expiry window.
										  @prop_type #XBOOL */
#define 	   	E_XCATALOG_PROP_TRAILER_DURATION ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 15))        /*!< @brief @SKY The duration of the event trailer.
										  @prop_type numeric, size: #XULONG */
#define 	   	E_XCATALOG_PROP_XPUSH_PRIORITY ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 16)) /*!< @brief @SKY The "inherited" priority of the XPUSH item from its signup.
									 		@prop_type numeric, size: #XULONG */
#define 	E_XCATALOG_PROP_IPVOD_ASSET_TYPE ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 17)) /*!< @brief @SKY IPVOD asset type. One of the #E_XIPVOD_ASSET_TYPE values.
									 @prop_type numeric, size: #XUCHAR */
#define 	E_XCATALOG_PROP_IS_PRIMARY_VIEWED ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 18)) /*!< @brief @SKY Whether primary part of the event was viewed.
												@prop_type #XBOOL*/
#define     E_XCATALOG_PROP_IS_TRAILER_EXISTS ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 19))  /*!< @brief @SKY Whether trailer exist for this event.
												@prop_type #XBOOL*/

#define     E_XCATALOG_PROP_OFFER_NUMBER ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 20)) /*!< @brief @SKY offer number of the event.
											   @prop_type numeric, size: #XULONG*/

#define     E_XCATALOG_PROP_MEMBERS_NUM ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 21)) /*!< @brief @SKY number of members associated with this event.
												@prop_type #XUSHORT*/

#define 	E_XCATALOG_PROP_MEMBERS_NOT_VIEWED ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 22)) /*!< @brief @SKY number of members associated with this event, that are not viewed.
												@prop_type numeric, size: #XUSHORT*/
#define 	E_XCATALOG_PROP_IS_ADULT ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 23))	   /*!< @brief @SKY The program contains adult content.
										  		@prop_type #XBOOL */

#ifdef CATALOG_SIM_EXPOSE_FILE_NAME
/* Expose E_XCATALOG_PROP_FILE_NAME on x37 only for PULLVOD simulation using Hard Disk */
#define 	E_XCATALOG_PROP_FILE_NAME ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 23)) /*!< @brief @SKY Program's file name.
												@prop_type string, max size = #XFILE_NAME_MAX_LEN*/
#endif /* CATALOG_SIM_EXPOSE_FILE_NAME */

#define 	E_XCATALOG_PROP_IS_EPG_VIEWED ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 24))  /*!< @brief @generic Whether event is considered viewed by EPG.
												@prop_type #XBOOL*/

#define 	E_XCATALOG_PROP_COLLAPSE_CATEGORY ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 25)) /*!< @brief @SKY Collapse type of event on current filter.
											Implemented for those filters: #E_XFILTER_HIDDEN, #E_XFILTER_VIEWED, #E_XFILTER_RECORDED, #E_XFILTER_ON_DEMAND values are define in #E_COLLAPSE_CATEGORY.
										  	@prop_type numeric, size: #XUCHAR */

#define		E_XCATALOG_PROP_SUBS_UPGRADE_CHANNEL_KEY      ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 26)) /*!< @brief @generic Subscription upgrade channel key
                                                                                @prop_type numeric, size: #XUSHORT */
#define		E_XCATALOG_PROP_SUBS_UPGRADE_TRACK_TAG        ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 27)) /*!< @brief @generic Subscription upgrade Track Tag
                                                                                @prop_type data, size: #XCATALOG_SUBS_UPGRADE_TRACK_TAG_LEN */
#define		E_XCATALOG_PROP_HEADEND_PVOD_EXPIRATION_TIME  ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 28)) /*!< @brief @generic pVOD expiration time received from head-end
                                                                                @prop_type numeric, size: #XULONG */
#define		E_XCATALOG_PROP_REMOVED_FROM_ANYTIME          ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 29)) /*!< @brief @generic Markes asset as deleted from anytime planner
                                                                                @prop_type #XBOOL */
#define		E_XCATALOG_PROP_SAVE_TO_PLANNER_ALLOWED       ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 30)) /*!< @brief @generic Anytime asset may be saved to planner
                                                                                @prop_type #XBOOL */
#define		E_XCATALOG_PROP_EXPIRE_AFTER_SAVE             ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 31)) /*!< @brief @generic if set then headend pVOD expiration policy should be used
                                                                                @prop_type #XBOOL */
#define 	E_XCATALOG_PROP_CGMS_A_DATA                   ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 32)) /*!< @brief @generic CGMS-A Data
                                                                                @prop_type numeric, size: #XUCHAR */
#define     E_XCATALOG_PROP_IS_COLLAPSE_HEADER_INCLUDE_RECORDING_MEMBER ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 33)) /*!< @brief @SKY Whether a collapse header has a member which is currently RECORDING
											Implemented for those filters: #E_XFILTER_HIDDEN, #E_XFILTER_VIEWED, #E_XFILTER_RECORDED, #E_XFILTER_ON_DEMAND, #E_XCATALOG_PROP_COLLAPSE_ON_DEMAND_BOX_OFFICE.
										  	@prop_type #XBOOL */


/* @} */

/*****************************************************************************/
/* various catalog properties sizes and default defines */

#define XCATALOG_SUBS_UPGRADE_TRACK_TAG_LEN  (4) /*!< @brief Length of #E_XCATALOG_PROP_SUBS_UPGRADE_TRACK_TAG property. */

/* Default value for E_XCATALOG_PROP_CGMS_A_DATA property as defined in PR7 architecture */
#define CGMS_A_COPY_PERMITTED ((XUCHAR)0x03)
#define CGMS_A_DEFAULT_VALUE CGMS_A_COPY_PERMITTED


/*****************************************************************************/

/** @addtogroup x37_catalog_filter_sort  */
/* @{ */

#define E_XFILTER_ON_DEMAND_BOX_OFFICE ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 0)) /*!< @brief @SKY Contain ON_DEMAND events to be shown in box office screens.
									In order to filter according to specific subgenre, set the subgenre by calling XCATALOG_SetFilterData().
									  (0 = all subgenres) */
#define E_XFILTER_ON_DEMAND ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 1)) /*!< @brief @SKY Contain events to be shown in ON_DEMAND planner.
						 In order to filter according to specific genre, set the by calling XCATALOG_SetFilterData(). (0 = all genres) */
#define E_XFILTER_PULLVOD_AUTO_DEL ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 3))  /*!< @brief @SKY Filters in programs which are candidate for PullVOD auto-deletion  */
#define	E_XFILTER_NO_FOREGROUND ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 4))	/*!< @brief @SKY Filter only background recording programs that are not marked as hidden. */
#define	E_XFILTER_NO_OTHER_FOREGROUND ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 5))	/*!< @brief @SKY Filter all programs except for foreground recordings belonging to clients other than
									 the client owning the catalog. */
#define	E_XFILTER_HIDDEN_NO_OTHER_FG ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 6))		/*!< @brief @SKY Filter programs not marked as hidden except for temporary and foreground recordings
										 belonging to clients other than the client owning the catalog. */
#define	E_XFILTER_RECORDED_NO_OTHER_FG ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 7))		/*!< @brief @SKY Filter programs that are within the record category (#E_XFILTER_RECORDED) except for
										  temporary and foreground recordings belonging to clients other than the client owning
										 	the catalog. */
#define	E_XFILTER_VIEWED_NO_OTHER_FG ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 8))		/*!< @brief @SKY Filter all viewed programs (#E_XFILTER_VIEWED) except for temporary and foreground
										 recordings belonging to clients other than the client owning the catalog. */
#define E_XFILTER_NO_RECORDED ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 9))		/*!< @brief @SKY Filter in current and future programs */

#define E_XFILTER_HIDDEN_NO_FUTURE		((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 10))		/*!< @brief @SKY Filter only programs that are not marked as hidden and are not future events. */
#define	E_XFILTER_TEMP ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 11))		/*!< @brief @SKY Filter in temporary programs. */



#define    	E_XSORT_BOX_OFFICE_AZ ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 0)) /*!< @brief @SKY Sort by event name according to Sky+ Box Office screens rules and then by visibility time. */
#define    	E_XSORT_PULLVOD_AUTO_DEL ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 1))  /*!< @brief @SKY Sort programs according PullVOD auto-deletion policy */
#define		E_XSORT_VISIBILITY_WINDOW ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 2)) /*!< @brief @SKY Sort according to visibility window start, from latest to earliest. */
#define		E_XSORT_ALPHABETICALLY_CHANNEL ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 3)) /*!< @brief @SKY Sort alphabetically by event name & channel name */
#define     E_XSORT_CHANNEL_TIME  ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 4))/*!< @brief @generic Sort by logical channel ID and event scheduled start time */


#define    	XCATALOG_FILTER_PARAM_EVENT_NAME_SEARCH_STRING ((XCATALOG_FILTER_PARAM) (XCATALOG_FILTER_PARAM_PROJECT_SPECIFIC_RANGE_START + 0))	/*!< @brief @SKY  Search string, type string, max size = #MW_MAX_EVENT_NAME.
												Relevant to:
												#E_XFILTER_SEARCH_BY_PARAMS. Filter in only events with
												same search string (part of the event name)*/
#define    	XCATALOG_FILTER_PARAM_CHANNEL_NAME ((XCATALOG_FILTER_PARAM) (XCATALOG_FILTER_PARAM_PROJECT_SPECIFIC_RANGE_START + 1))	/*!< @brief @SKY  Channel name, type string, max size = #MW_MAX_EVENT_NAME.
												Relevant to:
												#E_XFILTER_SEARCH_BY_PARAMS. Filter in only events with
												same channel name.
												 */
#define    	XCATALOG_FILTER_PARAM_PLANNER_FLAGS ((XCATALOG_FILTER_PARAM) (XCATALOG_FILTER_PARAM_PROJECT_SPECIFIC_RANGE_START + 2))	/*!< @brief @SKY  Bitmask of the planner screens in which the program is shown,
												size: #XULONG
												Relevant to:
												#E_XFILTER_SEARCH_BY_PARAMS. Filter in only events which are shown on one
												of the screens. */
#define    	XCATALOG_FILTER_PARAM_GENRE ((XCATALOG_FILTER_PARAM) (XCATALOG_FILTER_PARAM_PROJECT_SPECIFIC_RANGE_START + 3))	/*!< @brief @SKY  Bitmask of Program's genres. Filter in events which their genre
													number bit is ON in the paramter bitmask. For example, if we want
													programs with genre = 1 to be filtered in, bit number 1 in bitmask
													should be TRUE.
												size: #XULONG
												Relevant to:
												#E_XFILTER_SEARCH_BY_PARAMS.
												*/
#define    	XCATALOG_FILTER_PARAM_SUB_GENRE ((XCATALOG_FILTER_PARAM) (XCATALOG_FILTER_PARAM_PROJECT_SPECIFIC_RANGE_START + 4))	/*!< @brief @SKY  Bitmask of Program's sub-genre. Filter in events which their sub-genre
													number bit is ON in the paramter bitmask. For example, if we want
													programs with sub-genre = 1 to be filtered in,
													bit number 1 in bitmask should be TRUE.
												size: #XULONG
												Relevant to:
												#E_XFILTER_SEARCH_BY_PARAMS. Filter in events with one of the sub-genres.
												*/
#define    	XCATALOG_FILTER_PARAM_IS_COLLAPSE_ACTIVE ((XCATALOG_FILTER_PARAM) (XCATALOG_FILTER_PARAM_PROJECT_SPECIFIC_RANGE_START + 5))	/*!< @brief @SKY  Filters out all event wich are members of a Collapse group.
												i.e. has a #E_COLLAPSE_CATEGORY_MEMBER value on
												#E_XCATALOG_PROP_COLLAPSE_CATEGORY.
												size: #XBOOL.
												Relevant to those filters:
													#E_XFILTER_HIDDEN
													#E_XFILTER_VIEWED
													#E_XFILTER_RECORDED
													#E_XFILTER_ON_DEMAND
 											    */
#define    	XCATALOG_FILTER_PARAM_CA_FLAGS ((XCATALOG_FILTER_PARAM) (XCATALOG_FILTER_PARAM_PROJECT_SPECIFIC_RANGE_START + 6))	/*!< @brief @SKY Bitmask of the the event's CA related flags that are obtained from
												the schedule information.
												size: #XULONG
												Relevant to: #E_XFILTER_SEARCH_BY_PARAMS
												E_XCATALOG_PROP_CA_FLAGS. Filter in only events which have at least one of the flags. */
#define		XCATALOG_FILTER_PARAM_EVENT_NAME ((XCATALOG_FILTER_PARAM) (XCATALOG_FILTER_PARAM_PROJECT_SPECIFIC_RANGE_START + 7)) /*!< @brief @SKY Filter in only events with
												same event name.
												size: #MW_MAX_EVENT_NAME.
												Relevant to:
												#E_XFILTER_SEARCH_BY_PARAMS.
												*/
/* @} */

#ifdef __cplusplus
}
#endif

#endif      /* #ifndef _X37_PROJ_H_ */

