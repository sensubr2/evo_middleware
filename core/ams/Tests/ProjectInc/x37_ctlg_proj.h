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

/** @addtogroup x37_catalog_props  */
/* @{ */
/* Catalog properties. Only Sky Italy properties belong here. */

#define 	   	E_XCATALOG_PROP_RATING ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 0))			/*!< @brief @SKYIT Program's parental rating.
										  @prop_type numeric, size: #XUSHORT */
#define 	   	E_XCATALOG_PROP_GENRE ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 1))			/*!< @brief @SKYIT Program's genre.
										  @prop_type numeric, size: #XUCHAR */
#define 	   	E_XCATALOG_PROP_VIDEO_PLUS_CODE ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 2))	/*!< @brief @SKYIT Program's video plus code.
										  		@prop_type string, max size = #MW_MAX_EVENT_SYNOPSIS */
#define 	   	E_XCATALOG_PROP_SPECIAL_MSG ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 3))		/*!< @brief @SKYIT Program's special message.
										  		@prop_type string, max size = #MW_MAX_EVENT_SYNOPSIS */

#define 	   	E_XCATALOG_PROP_SERIES_ID ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 4))		/*!< @brief @SKYIT The ID of the series to which this event belongs.
										  @prop_type numeric, size: #XULONG */

#define 	   	E_XCATALOG_PROP_PARENT_EVENT_VALID ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 5))	/*!< @brief @SKYIT Whether the parent event channel key is valid.
										  		@prop_type #XBOOL*/
#define 	   	E_XCATALOG_PROP_PARENT_CHANNEL_KEY ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 6))	/*!< @brief @SKYIT The channel key of the parent event.
										  		@prop_type numeric, size: #XUSHORT */

#define 	   	E_XCATALOG_PROP_BUY_WIN_START ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 7))		/*!< @brief @SKYIT The program's buying window start time.
										  		@prop_type numeric, size: #XULONG */
#define 	   	E_XCATALOG_PROP_BUY_WIN_END ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 8))		/*!< @brief @SKYIT The program's buying window end time.
										  		@prop_type numeric, size: #XULONG */
#define 	   	E_XCATALOG_PROP_WIN_PRICE ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 9))		/*!< @brief @SKYIT The program's event price.
										  @prop_type numeric, size: #XULONG */

#define 	   	E_XCATALOG_PROP_FECM_ID ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 10))		/*!< @brief @SKYIT The program's key to FECM.
										  @prop_type numeric, size: #XUSHORT */
#define 	   	E_XCATALOG_PROP_FLAGS ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 11))			/*!< @brief @SKYIT The event flags that are obtained from the schedule information.
										  @prop_type numeric, size: #XULONG */
#define 	   	E_XCATALOG_PROP_CA_FLAGS ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 12))		/*!< @brief @SKYIT The event's CA related flags that are obtained from the schedule information.
										  @prop_type numeric, size: #XUCHAR */
#define 	   	E_XCATALOG_PROP_PVOD_EXPIRY_WINDOW_START_TIME ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 13)) /*!< @brief @SKYIT The pVOD event expiry window start time (seconds in UTC).
										  @prop_type numeric, size: #XULONG */
#define 	   	E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 14))   /*!< @brief @SKYIT Whether event is in its pVOD expiry window.
										  @prop_type #XBOOL */
#define 	   	E_XCATALOG_PROP_TRAILER_DURATION ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 15))        /*!< @brief @SKYIT The duration of the event trailer.
										  @prop_type numeric, size: #XULONG */
#define 	   	E_XCATALOG_PROP_XPUSH_PRIORITY ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 16)) /*!< @brief @SKYIT The "inherited" priority of the XPUSH item from its signup.
									 		@prop_type numeric, size: #XULONG */
#define			E_XCATALOG_PROP_NETWORK_ID ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 17)) /*!< @brief @SKYIT The network id (for DTT events).
									 		@prop_type numeric, size: #XUSHORT */																				  
#define			E_XCATALOG_PROP_TRANSPORT_ID ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 18)) /*!< @brief @SKYIT The transport id (for DTT events).
									 		@prop_type numeric, size: #XUSHORT */																				  
#define			E_XCATALOG_PROP_SERVICE_ID ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 19)) /*!< @brief @SKYIT The service id (for DTT events).
									 		@prop_type numeric, size: #XUSHORT */
#define			E_XCATALOG_PROP_DVB_PARENTAL_RATING ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 20)) /*!< @brief @SKYIT DVB parental rating.
									 		@prop_type numeric, size: #XUCHAR */	
/* @} */

/** @addtogroup x37_catalog_filter_sort  */
/* @{ */

/* Possible filtering options for a catalog that are Sky Italy specific.  */
#define 	   	E_XFILTER_ON_DEMAND_BOX_OFFICE ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 0)) /*!< @brief @SKYIT Contain ON_DEMAND events to be shown in box office screens.
									In order to filter according to specific subgenre, set the subgenre by calling XCATALOG_SetFilterData().
									  (0 = all subgenres) */
#define 	   	E_XFILTER_ON_DEMAND ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 1)) /*!< @brief @SKYIT Contain events to be shown in ON_DEMAND planner.
						 In order to filter according to specific genre, set the by calling XCATALOG_SetFilterData(). (0 = all genres) */
#define	E_XFILTER_NO_FOREGROUND ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 2))	/*!< @brief @SKYIT Filter only background recording programs that are not marked as hidden. */
#define	E_XFILTER_NO_OTHER_FOREGROUND ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 3))	/*!< @brief @SKYIT Filter all programs except for foreground recordings belonging to clients other than
									 the client owning the catalog. */
#define	E_XFILTER_HIDDEN_NO_OTHER_FG ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 4))		/*!< @brief @SKYIT Filter programs not marked as hidden except for temporary and foreground recordings
										 belonging to clients other than the client owning the catalog. */
#define	E_XFILTER_RECORDED_NO_OTHER_FG ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 5))		/*!< @brief @SKYIT Filter programs that are within the record category (#E_XFILTER_RECORDED) except for
										  temporary and foreground recordings belonging to clients other than the client owning
										 	the catalog. */
#define	E_XFILTER_VIEWED_NO_OTHER_FG ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 6))		/*!< @brief @SKYIT Filter all viewed programs (#E_XFILTER_VIEWED) except for temporary and foreground
										 recordings belonging to clients other than the client owning the catalog. */
#define	E_XFILTER_MANUAL_RECORD ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 7))	/*!< @brief @SKYIT Filter all programs that are marked as manual recordings.*/

#define	E_XFILTER_RECORDED_PVOD_PROMO ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 8))	/*!< @brief @SKYIT Filter all recorded programs that are booked as promo.*/

#define	E_XFILTER_BY_QUOTA ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 9))	/*!< @brief @SKYIT Filter all the programs present is the specific quota
																								The quota ID is set with the XCATALOG_SetFilterData()*/
#define	E_XFILTER_SAVED_PVOD	((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 10))	/*!< @brief @SKYIT Filter all the programs which are all moved/saved to user quota*/

#define E_XFILTER_DTT_SVL ((XFILTER_FUNC_TYPE) (XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 11))	/*!< @brief @SKYIT Filter in all the current and future DTT events */

/* Possible sorting options for a catalog that are Sky Italy specific.  */
#define 	E_XSORT_BOX_OFFICE_AZ ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 0)) /*!< @brief @SKYIT Sort by event name according to Sky+ Box Office screens rules and then by visibility time. */
#define		E_XSORT_VISIBILITY_WINDOW ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 1)) /*!< @brief @SKYIT Sort according to visibility window start, from latest to earliest. */

/* @} */

#ifdef __cplusplus
}
#endif

#endif      /* #ifndef _X37_PROJ_H_ */

