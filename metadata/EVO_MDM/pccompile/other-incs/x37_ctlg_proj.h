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
 \Purpose: XTT037 MOR project specific section for XTV Services. Note that MOR
 is a super-project containing many projects. However, definitions are expected
 to be the same for all those projects.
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
#define XCATALOG_MULTI_OFFER_METADATA_MAX_LEN (256) /*!< @brief max length for #E_XCATALOG_PROP_MULTI_OFFER_METADATA*/
#define XCATALOG_OPPV_CODE_DATA_MAX_LEN (5)	/*!< @brief max length for #E_XCATALOG_PROP_OPPV_OPCODE */

#ifndef XTVSER_CONFIG_EXTENDED_EVENT_INFO_4KBYTES
	#define XCATALOG_EXTENDED_EVENT_INFO_MAX_LEN (1024) /*!< @brief max length for #E_XCATALOG_PROP_EXTENDED_EVENT_INFO property 
																default is 1kBytes */
#else
	#define XCATALOG_EXTENDED_EVENT_INFO_MAX_LEN (4096) /*!< @brief max length for #E_XCATALOG_PROP_EXTENDED_EVENT_INFO property 
																	4KB extended event info. This is enabled only for TC project.*/
#endif

#define XCATALOG_EPG_PRIVATE_DATA_MAX_LEN (32) 	    /*!< @brief max length for #E_XCATALOG_PROP_EPG_PRIVATE_DATA */

#ifdef XTVSER_CONFIG_EXTENDED_SYNOPSIS
#if (XCATALOG_EXTENDED_EVENT_INFO_MAX_LEN < MW_MAX_EVENT_EXTENDED_SYNOPSIS)
#error "Extended info length cannot be smaller than extended synopsis length (defined in tv_core.h)"
#endif
#endif /* XTVSER_CONFIG_EXTENDED_SYNOPSIS*/
/* @} */

/** @addtogroup x37_catalog_props  */
/* @{ */
/* Catalog properties. Only MOR properties belong here. */

#define E_XCATALOG_PROP_RATING ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 0))			/*!< @brief @MOR Program's parental rating.
										  @prop_type numeric, size: #XUSHORT */
#define E_XCATALOG_PROP_GENRE ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 1))			/*!< @brief @MOR Program's genre.
										  @prop_type numeric, size: #XUCHAR */
#define E_XCATALOG_PROP_VIDEO_PLUS_CODE ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 2))	/*!< @brief @MOR Program's video plus code.
										  		@prop_type string, max size = #MW_MAX_EVENT_SYNOPSIS */
#define E_XCATALOG_PROP_SPECIAL_MSG ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 3))		/*!< @brief @MOR Program's special message.
										  		@prop_type string, max size = #MW_MAX_EVENT_SYNOPSIS */

#define E_XCATALOG_PROP_SERIES_ID ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 4))		/*!< @brief @MOR The ID of the series to which this event belongs.
										  @prop_type numeric, size: #XULONG */

#define E_XCATALOG_PROP_PARENT_EVENT_VALID ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 5))	/*!< @brief @MOR Whether the parent event channel key is valid.
										  		@prop_type #XBOOL*/
#define E_XCATALOG_PROP_PARENT_CHANNEL_KEY ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 6))	/*!< @brief @MOR The channel key of the parent event.
										  		@prop_type numeric, size: #XUSHORT */

#define E_XCATALOG_PROP_BUY_WIN_START ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 7))		/*!< @brief @MOR The program's buying window start time.
										  		@prop_type numeric, size: #XULONG */
#define E_XCATALOG_PROP_BUY_WIN_END ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 8))		/*!< @brief @MOR The program's buying window end time.
										  		@prop_type numeric, size: #XULONG */
#define E_XCATALOG_PROP_WIN_PRICE ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 9))		/*!< @brief @MOR The program's event price.
										  @prop_type numeric, size: #XULONG */

#define E_XCATALOG_PROP_FECM_ID ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 10))		/*!< @brief @MOR The program's key to FECM.
										  @prop_type numeric, size: #XUSHORT */
#define E_XCATALOG_PROP_FLAGS ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 11))			/*!< @brief @MOR The event flags that are obtained from the schedule information.
										  @prop_type numeric, size: #XULONG */
#define E_XCATALOG_PROP_CA_FLAGS ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 12))		/*!< @brief @MOR The event's CA related flags that are obtained from the schedule information.
										  @prop_type numeric, size: #XUCHAR */
#define E_XCATALOG_PROP_PVOD_EXPIRY_WINDOW_START_TIME ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 13)) /*!< @brief @MOR The pVOD event expiry window start time (seconds in UTC).
										  @prop_type numeric, size: #XULONG */
#define E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 14))   /*!< @brief @MOR Whether event is in its pVOD expiry window.
										  @prop_type #XBOOL */
#define E_XCATALOG_PROP_TRAILER_DURATION ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 15))        /*!< @brief @MOR The duration of the event trailer.
										  @prop_type numeric, size: #XULONG */
#define E_XCATALOG_PROP_XPUSH_PRIORITY ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 16))  /*!< @brief @MOR The "inherited" priority of the XPUSH item from its signup.
									 		@prop_type numeric, size: #XULONG */
#define E_XCATALOG_PROP_RENTAL_GRACE_PERIOD ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 17))			/*!< @brief @MOR The grace period of a rental event. Virtual, handled on E_XCATALOG_PROP_RENTAL_PERIOD
											@prop_type numeric, size #XULONG */
#define E_XCATALOG_PROP_PURCHASE_TAG ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 18)) /*!< @brief @MOR How the event was booked/purchased.
									 		@prop_type numeric, size: #XULONG */
#define E_XCATALOG_PROP_PRICE_STR ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 19))      /*!< @brief @MOR Full price string with units and value e.g. "$12.55".
									 		@prop_type string, max size = 12 */
#define E_XCATALOG_PROP_UCRID_EXPIRY_DATE ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 20))   /*!< @brief @MOR when ucrid id expires.
									 		@prop_type numeric, size: #XULONG */
#define E_XCATALOG_PROP_IS_FULLY_VIEWED ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 21))  /*!< @brief @MOR Whether event has been viewed till EOF (to be set by EPG).
												@prop_type #XBOOL*/
#define E_XCATALOG_PROP_AUTO_TUNE ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 22))  /*!< @brief @MOR Whether a reminder has been marked by the viewer for automatic tuning.
												@prop_type #XBOOL*/

#define E_XCATALOG_PROP_EPG_PRIVATE_DATA ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 23)) /* !< @brief @MOR Private data stored by the EPG 
						@prop_type #XDATA max_size = #XCATALOG_EPG_PRIVATE_DATA_MAX_LEN */  	
#define E_XCATALOG_PROP_MULTI_OFFER_METADATA ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 24)) /* !< @brief @MOR (Astro) Multi offer metadata for PPV events 
                                                @prop_type #XDATA max size = #XCATALOG_MULTI_OFFER_METADATA_MAX_LEN */
#define E_XCATALOG_PROP_EXTENDED_EVENT_INFO ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 25))  /*!< @brief @MOR Extended event info 
												@prop_type #XDATA, max size = #XCATALOG_EXTENDED_EVENT_INFO_MAX_LEN */

#define E_XCATALOG_PROP_DELETE_ON_BOOTUP ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 26))  /*!< @brief @MOR whether the event should be deleted on the box bootup( in the CATALOG_DeleteCleanup func)
												@prop_type #XBOOL, */

#define E_XCATALOG_PROP_IS_MARKETING_VIDEO ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 27))  /*!< @brief @MOR whether the event is a marketing video(defined for ON DEMAND UI)
												@prop_type #XBOOL, */

#define E_XCATALOG_PROP_IS_TRAILER ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 28))  /*!< @brief @MOR whether the event is a trailer (for ON DEMAND UI)
												@prop_type #XBOOL, */

#define E_XCATALOG_PROP_HELP_VIDEO ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 29))  /*!< @brief @MOR whether the event is a help video. Presently set by EPG for some PDL events.
												@prop_type #XBOOL, */

#define E_XCATALOG_PROP_EXTENDED_EVENT_INFO_LENGTH ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 30))  /*!< @brief @MOR. Actual length of the
						 data property E_XCATALOG_PROP_EXTENDED_EVENT_INFO.	@prop_type numeric, size: #XUCHAR */
#define E_XCATALOG_PROP_CA_COMPATIBILTY_KEY ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 31))  /*!< @brief @MOR The Compatibilty code reurned by verifier, for DVR Lite proj 
													@prop_type #XDATA, max size = #XCATALOG_MAX_COMPATIBILITY_KEY_LEN */
#define E_XCATALOG_PROP_IS_EPG_PROPS_UPDATED ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 32)) /*!< @brief @MOR To Sync the EPGE with XCLIENT add notification prop updates  
													@prop_type #XBOOL, */

#define E_XCATALOG_PROP_OPPV_OPCODE	 ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START +33) /*!< @brief @generic To store the xpush oppv code
													@prop_type #XDATA max size =  #XCATALOG_OPPV_CODE_DATA_MAX_LEN*/

#define E_XCATALOG_PROP_FILE_NAME ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START +34) /*!< @brief @generic To store the file name
													@prop_type #XUCHAR max size =  #XFILE_NAME_MAX_LEN*/
#define E_XCATALOG_PROP_READY_FOR_PLAYBACK ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 35)) /*!< @brief @Foxtel Whether a PDL asset is ready for playback or not. Virtual, calculated based on the file size on disk.   
                                           @prop_type Boolean  */

#define	E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 36))/*!< @brief  @ Number of play sessions happening on the event in clinets and server
										  		@prop_type #XUSHORT*/
												
#define 	E_XCATALOG_PROP_IS_LOCAL_PLAYBACK ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 37)) /*!< @brief  @ This Property specify wether playback is in server
										  		@prop_type #XBOOL*/

#define E_XCATALOG_PROP_STRATEGY_BDL ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START +38)	/*!< @brief  @ This Property specify whether it is a BDL event
			       								   @prop_type #XBOOL*/
#define	E_XCATALOG_PROP_CLIENT_PLAY_POSITION ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START +39)	/*!< @brief  @ This Property stores teh last viewed position of the event in client
			       								   @prop_type #XULONG*/
#define E_XCATALOG_PROP_HEP_VIEWED ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START +40)	/*!< @brief  @ This Property store wether the event is headend purchase event
			       								   @prop_type #XBOOL*/

/* @} */

/** @addtogroup x37_catalog_filter_sort  */
/* @{ */

/* Possible filtering options for a catalog that are MOR specific.  */
#define E_XFILTER_ON_DEMAND_BOX_OFFICE ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 0)) /*!< @brief @MOR Contain ON_DEMAND events to be shown in box office screens.
									In order to filter according to specific subgenre, set the subgenre by calling XCATALOG_SetFilterData().
									  (0 = all subgenres) */
#define E_XFILTER_ON_DEMAND ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 1)) /*!< @brief @MOR Contain events to be shown in ON_DEMAND planner.
						 In order to filter according to specific genre, set the by calling XCATALOG_SetFilterData(). (0 = all genres) */
#define	E_XFILTER_NO_FOREGROUND ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 2))	/*!< @brief @MOR Filter only background recording programs that are not marked as hidden. */
#define	E_XFILTER_NO_OTHER_FOREGROUND ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 3))	/*!< @brief @MOR Filter all programs except for foreground recordings belonging to clients other than
									 the client owning the catalog. */
#define	E_XFILTER_HIDDEN_NO_OTHER_FG ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 4))		/*!< @brief @MOR Filter programs not marked as hidden except for temporary and foreground recordings
										 belonging to clients other than the client owning the catalog. */
#define	E_XFILTER_RECORDED_NO_OTHER_FG ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 5))		/*!< @brief @MOR Filter programs that are within the record category (#E_XFILTER_RECORDED) except for
										  temporary and foreground recordings belonging to clients other than the client owning
										 	the catalog. */
#define	E_XFILTER_VIEWED_NO_OTHER_FG ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 6))		/*!< @brief @MOR Filter all viewed programs (#E_XFILTER_VIEWED) except for temporary and foreground
										 recordings belonging to clients other than the client owning the catalog. */
#define	E_XFILTER_BOOKED_CURR_RECORDING ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 7))  /*!< @brief @MOR Filter in all booked and currently recording programs. */
#define	E_XFILTER_TODO ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 9))  /*!< @brief @MOR Filter all events to be shown in the "TODO" DTV screen.  */
#define	E_XFILTER_TODO_SEMS ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 10))  /*!< @brief @MOR Filter all events in TODO list plus disappeared events that are monitored by SEMS.
									(Used by XPUSH to limit number of bookings.) */
#define	E_XFILTER_RECORDED_ALL_SERIES ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 11)) /*!< @brief @MOR Filter recorded/ing events which are part of a series. */
#define	E_XFILTER_VIEWED_SERIES ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 12)) /*!< @brief @MOR Filter viewed events, which are part of a series. */
#define	E_XFILTER_RECORDED_NON_VIEWED_SERIES ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 13)) /*!< @brief @MOR Filter non-viewed events, which are part of a series. */
#define	E_XFILTER_MANUAL_RECORD ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 14))	/*!< @brief @MOR Filter all programs that are marked as manual recordings.*/
#define 	E_XFILTER_IPPV ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 15))     /*!< @brief @MOR Filter all IPPV programs. */

#define	E_XFILTER_PLANNER_RECORD ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 16))  /*!< @brief @MOR Filter in all booked and currently recording programs. */
#define	E_XFILTER_PUSH_SCREEN ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 17))  /*!< @brief @MOR Filter in all booked and currently recording programs. */
#define E_XFILTER_ALL_PUSH_EVENT ((XFILTER_FUNC_TYPE)(XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 18)) /*!< @brief @MOR Filter in all the push events */ 
#define E_XFILTER_VIEWED_PUSH ((XFILTER_FUNC_TYPE)(XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 19)) /*!< @brief @MOR Filter in all viewed push events*/ 
#define E_XFILTER_NON_VIEWED_PUSH ((XFILTER_FUNC_TYPE)(XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 20)) /*!< @brief @MOR Filter all non viewed push events*/ 
#define	E_XFILTER_RECORDED_ALL_NON_SERIES ((XFILTER_FUNC_TYPE)(XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 21)) /*!< @brief @MOR Filter recorded/ing events which are not part of a series*/
#define	E_XFILTER_REMBOOK ((XFILTER_FUNC_TYPE)(XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 22)) /*!< @brief @MOR Filter all remotely booked programs*/ 
#define E_XFILTER_DOWNLOADED_REGULAR_EVENTS ((XFILTER_FUNC_TYPE)(XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 23)) /*!< @brief @MOR Filter in Download events that are ready to play, except
												 those for which the trailer or help video or marketing video boolean property is set by the EPG. */ 
#define E_XFILTER_RECORDED_DOWNLOADED ((XFILTER_FUNC_TYPE)(XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 24)) /*!< @brief @MOR Filter in Recorded programs and downloaded and failed assets */ 
#define E_XFILTER_RECORDED_AND_DOWNLOADED_VIEWED	((XFILTER_FUNC_TYPE)(XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 25)) /*!< @brief Filter in recorded and downloaded assets that are marked as viewed. 
																																Implemented for DBS PDL CR 316 */
#define	E_XFILTER_CA_IN_COMPATIBLE_EVENTS ((XFILTER_FUNC_TYPE)(XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 26)) /*!< @brief @MOR Filter in all catalog entries that are NOT compatible with the present smart card*/
															/* specific to DVR Lite project only */
#define 	E_XFILTER_RECORDED_DOWNLOADED_DOWNLOADING_AND_NONFAILED ((XFILTER_FUNC_TYPE)(XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 27))
									/*!< @brief @MOR BHARTI Filter in all playable recorded,recording events  & PDL assets  (except failed)*/
           
#define 	E_XFILTER_RECORDED_DOWNLOADED_DOWNLOADING_NONFAILED_AND_VIEWED ((XFILTER_FUNC_TYPE)(XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 28))
									/*!< @brief @MOR BHARTI Filter in all VIEWED & playable recorded,recording events  & PDL assets  (except failed)*/
		
#define  E_XFILTER_RECORDED_DOWNLOADED_NONFAILED ((XFILTER_FUNC_TYPE)(XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 29))
									/*!< @brief @MOR  Filter in all downloaded &  recorded events(except failed)*/

#define  E_XFILTER_NOT_HIDDEN_DELETED_TEMP ((XFILTER_FUNC_TYPE)(XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 30))
									/*!< @brief @MOR Filter out all hidden deleted and temperory item.Possible sorting options for a catalog that are MOR specific.  */


/* Possible sorting options for a catalog that are MOR specific. */
#define 	E_XSORT_BOX_OFFICE_AZ ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 0)) /*!< @brief @MOR Sort by event name according to Sky+ Box Office screens rules and then by visibility time. */
#define	E_XSORT_VISIBILITY_WINDOW ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 1)) /*!< @brief @MOR Sort according to visibility window start, from latest to earliest. */
#define	E_XSORT_VIEWED_AZ ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 2)) /*!< @brief @MOR Sort by Viewed and alphabetically. */
#define	E_XSORT_UNVIEWED_AZ ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 3)) /*!< @brief @MOR Sort by nonviewed and alphabetically. */
#define	E_XSORT_EXPIRATION_TIME ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 4)) /*!< @brief @MOR Sort by the E_XCATALOG_PROP_EXPIRATION_TIME first, then by event name. */
			/* events with the least expiry time appear first in the sort, however events with expiry time = zero (no expiry) appear last. */					
#define	E_XSORT_DOWNLOADED_FIRST ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 5)) /*!< @brief @MOR Sort so that failed PDL assets are at the end of the list and downloaded items are before the  
			failed PDL assets, other entries are sorted by time, with latest item appearing first. Added for the DBS PDL CR 317.  */
#define	E_XSORT_TIME_DOWNLOADED_BY_END_TIME ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 6)) /*!< @brief @MOR Like E_XSORT_TIME, but use end time for comparison of successfully downloaded 
			PDL items. Implemented for DBS PDL CR 316. */
#define	E_XSORT_DOWNLOADED_BY_END_TIME_DESCENDING ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 7)) /*!< @brief @MOR Like E_XSORT_TIME_DOWNLOADED_BY_END_TIME, but newest downloaded item comes first in the list. Implemented for Tata Sky HD PVR CR 208 . */			

/* @} */

#ifdef __cplusplus
}
#endif

#endif      /* #ifndef _X37_PROJ_H_ */

