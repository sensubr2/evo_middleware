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
 \Purpose: XTT037 Foxtel project specific section for XTV Services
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
/** @addtogroup x37_catalog_props  */
/* @{ */
/* Catalog properties. Only Foxtel properties belong here. */
#define E_XCATALOG_PROP_RATING ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 0))			/*!< @brief @Foxtel Program's parental rating.
										  @prop_type numeric, size: #XUSHORT */
#define E_XCATALOG_PROP_GENRE ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 1))			/*!< @brief @Foxtel Program's genre.
										  @prop_type numeric, size: #XUCHAR */
#define E_XCATALOG_PROP_VIDEO_PLUS_CODE ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 2))	/*!< @brief @Foxtel Program's video plus code.
										  		@prop_type string, max size = #MW_MAX_EVENT_SYNOPSIS */
#define E_XCATALOG_PROP_SPECIAL_MSG ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 3))		/*!< @brief @Foxtel Program's special message.
										  		@prop_type string, max size = #MW_MAX_EVENT_SYNOPSIS */

#define E_XCATALOG_PROP_SERIES_ID ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 4))		/*!< @brief @Foxtel The ID of the series to which this event belongs.
										  @prop_type numeric, size: #XULONG */

#define E_XCATALOG_PROP_PARENT_EVENT_VALID ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 5)) /*!< @brief @Foxtel Whether the parent event channel key is valid.
										  		@prop_type #XBOOL*/
#define E_XCATALOG_PROP_PARENT_CHANNEL_KEY ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 6))	/*!< @brief @Foxtel The channel key of the parent event.
										  		@prop_type numeric, size: #XUSHORT */

#define E_XCATALOG_PROP_BUY_WIN_START ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 7))		/*!< @brief @Foxtel The program's buying window start time.
										  		@prop_type numeric, size: #XULONG */
#define E_XCATALOG_PROP_BUY_WIN_END ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 8))		/*!< @brief @Foxtel The program's buying window end time.
										  		@prop_type numeric, size: #XULONG */
#define E_XCATALOG_PROP_WIN_PRICE ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 9))		/*!< @brief @Foxtel The program's event price.
										  @prop_type numeric, size: #XULONG */

#define E_XCATALOG_PROP_FECM_ID ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 10))		/*!< @brief @Foxtel The program's key to FECM.
										  @prop_type numeric, size: #XUSHORT */
#define E_XCATALOG_PROP_FLAGS ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 11))			/*!< @brief @Foxtel The event flags that are obtained from the schedule information.
										  @prop_type numeric, size: #XULONG */
#define E_XCATALOG_PROP_CA_FLAGS ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 12))		/*!< @brief @Foxtel The event's CA related flags that are obtained from the schedule information.
										  @prop_type numeric, size: #XUCHAR */
#define E_XCATALOG_PROP_PVOD_EXPIRY_WINDOW_START_TIME ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 13)) /*!< @brief @Foxtel The pVOD event expiry window start time (seconds in UTC).
										  @prop_type numeric, size: #XULONG */
#define E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 14))   /*!< @brief @Foxtel Whether event is in its pVOD expiry window.
										  @prop_type #XBOOL */
#define E_XCATALOG_PROP_TRAILER_DURATION ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 15))        /*!< @brief @Foxtel The duration of the event trailer.
										  @prop_type numeric, size: #XULONG */
#define E_XCATALOG_PROP_XPUSH_PRIORITY ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 16)) /*!< @brief @Foxtel The "inherited" priority of the XPUSH item from its signup.
									 		@prop_type numeric, size: #XULONG */
#define E_XCATALOG_PROP_RENTAL_GRACE_PERIOD ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 17)) /*!< @brief @Foxtel The grace period of a rental event. Virtual, handled on E_XCATALOG_PROP_RENTAL_PERIOD
											@prop_type numeric, size #XULONG */
#define E_XCATALOG_PROP_IS_IPPV_AUTHORIZED ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 18)) /*!< @brief @Foxtel EPG sets for IPPV that is already authorized by subscription
											@prop_type #XBOOL */
#define E_XCATALOG_PROP_IS_ENTITLED ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 19)) /*!< @brief @Foxtel Whether the program is an IPPV event on subscribed service.
                                            @prop_type #XBOOL*/

#define E_XCATALOG_PROP_IS_REMOTE_BOOKING ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 20)) /*!< @brief @Foxtel Whether the program was booked by the remote booking mechanism.
                                            @prop_type #XBOOL*/

#define E_XCATALOG_PROP_END_GUARD_TIME_EXTENSION ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 21)) /*!< @brief @Foxtel End guard time extension.
                                           @prop_type numeric, size #XULONG */

#define E_XCATALOG_PROP_READY_FOR_PLAYBACK ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 22)) /*!< @brief @Foxtel Whether a PDL asset is ready for playback or not. Virtual, calculated based on the file size on disk.   
                                           @prop_type Boolean  */

#define	E_XCATALOG_PROP_MSP_SESSION_STATE ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 23)) /*!< @brief @MSP, @generic Session State.
										   @prop_type numeric, size: #XUCHAR */ 
	
#define	E_XCATALOG_PROP_MSP_SESSION_RETRY_ATTEMPT  ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 24))  /*!< @brief @MSP @generic Application-level retry count. Differentiates between "Paused" and "Paused-Error".
            						      @prop_type numeric, size: #XUCHAR */


/* @} */

/** @addtogroup x37_catalog_filter_sort  */
/* @{ */

/* Possible filtering options for a catalog that are Foxtel specific.  */
#define E_XFILTER_ON_DEMAND_BOX_OFFICE ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 0)) /*!< @brief @Foxtel Contain ON_DEMAND events to be shown in box office screens.
									In order to filter according to specific subgenre, set the subgenre by calling XCATALOG_SetFilterData().
									  (0 = all subgenres) */
#define E_XFILTER_ON_DEMAND ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 1)) /*!< @brief @Foxtel Contain events to be shown in ON_DEMAND planner.
						 In order to filter according to specific genre, set the by calling XCATALOG_SetFilterData(). (0 = all genres) */
#define	E_XFILTER_NO_FOREGROUND ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 2))	/*!< @brief @Foxtel Filter only background recording programs that are not marked as hidden. */
#define	E_XFILTER_NO_OTHER_FOREGROUND ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 3))	/*!< @brief @Foxtel Filter all programs except for foreground recordings belonging to clients other than
									 the client owning the catalog. */
#define	E_XFILTER_HIDDEN_NO_OTHER_FG ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 4))		/*!< @brief @Foxtel Filter programs not marked as hidden except for temporary and foreground recordings
										 belonging to clients other than the client owning the catalog. */
#define	E_XFILTER_RECORDED_NO_OTHER_FG ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 5))		/*!< @brief @Foxtel Filter programs that are within the record category (#E_XFILTER_RECORDED) except for
										  temporary and foreground recordings belonging to clients other than the client owning
										 	the catalog. */
#define	E_XFILTER_VIEWED_NO_OTHER_FG ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 6))		/*!< @brief @Foxtel Filter all viewed programs (#E_XFILTER_VIEWED) except for temporary and foreground
										 recordings belonging to clients other than the client owning the catalog. */
#define E_XFILTER_REMOTE_BOOKING ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 7))     /*!< @brief @Foxtel Filter in programs booked by the remote booking mechanism */

#define E_XFILTER_HIDDEN_ON_DEMAND ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 8))	/*!< @brief @Foxtel Filter in PVOD programs and non hidden items. */

/* Possible sorting options for a catalog that are Foxtel specific.  */
#define E_XSORT_BOX_OFFICE_AZ ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 0)) /*!< @brief @Foxtel Sort by event name according to Sky+ Box Office screens rules and then by visibility time. */
#define		E_XSORT_VISIBILITY_WINDOW ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 1)) /*!< @brief @Foxtel Sort according to visibility window start, from latest to earliest. */
#define	E_XSORT_UNIFIED_PLANNER_BY_TIME ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 2)) /*!< @brief @Foxtel Sort according to start time for broadcast events, according to download completion time for 
										PDL events that are downloaded. Currently downloading PDL items are pushed to the end */


/* @} */

#ifdef __cplusplus
}
#endif

#endif      /* #ifndef _X37_PROJ_H_ */

