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
#include "xtvtypes.h"  /* general type information */


/* project include files */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/** @addtogroup x37_catalog_data_operations  */
/* @{ */

#define XCATALOG_PRIVATE_DATA_MAX_LEN (256)   /*!< @brief max length for #E_XCATALOG_PROP_PRIVATE_DATA property */
#define XCATALOG_MULTI_OFFER_METADATA_MAX_LEN (256) /*!< @brief max length for #E_XCATALOG_PROP_MULTI_OFFER_METADATA*/
#define XCATALOG_OPPV_CODE_DATA_MAX_LEN (5)	/*!< @brief max length for #E_XCATALOG_PROP_OPPV_OPCODE */

#define XCATALOG_MAX_TRANS_PROFILE_IDS  (10)      /*Maximum profile ID s supported for transcoding*/

#ifdef XTVSER_FEATURE_METADATA
#define XCATALOG_RMD_MEDIA_DATA_MAX_SIZE	(256 + sizeof(XULONG))
#define XCATALOG_RMD_COUNTRY_RELEASE_LEN  64
#define XCATALOG_RMD_AWARD_LIST_MAX_SIZE	  (1024+sizeof(XULONG))
#define XCATALOG_RMD_EVENT_CRITIC_LIST_MAX_SIZE	  (1024 + sizeof(XULONG))
#define XCATALOG_RMD_KEYWORD_TAG_LIST_MAX_SIZE	  (1024 + sizeof(XULONG))
#define XCATALOG_RMD_MARKET_MSG_MAX_LEN		1024
#define XCATALOG_RMD_SUBTITLE_LANGUAGE_LIST_MAX_SIZE	(40 + sizeof(XULONG))
#define XCATALOG_RMD_AUDIO_LANGUAGE_MAX_SIZE	(40 + sizeof(XULONG))
#define XCATALOG_RMD_CREDIT_MAX_SIZE			(((256 + sizeof(XULONG))*10) + sizeof(XULONG))
#endif

#ifndef XTVSER_CONFIG_EXTENDED_EVENT_INFO_4KBYTES
	#define XCATALOG_EXTENDED_EVENT_INFO_MAX_LEN (1024) /*!< @brief max length for #E_XCATALOG_PROP_EXTENDED_EVENT_INFO property
																default is 1kBytes */
#else
	#define XCATALOG_EXTENDED_EVENT_INFO_MAX_LEN (4096) /*!< @brief max length for #E_XCATALOG_PROP_EXTENDED_EVENT_INFO property
																	4KB extended event info. This is enabled only for TC project.*/
#endif

#define XCATALOG_EPG_PRIVATE_DATA_MAX_LEN (32) 	    /*!< @brief max length for #E_XCATALOG_PROP_EPG_PRIVATE_DATA */

#define XCATALOG_AUDIO_INFO_SIZE		(10)		 /*!< @brief max length for #E_XCATALOG_PROP_AUDIO_INFORMATION */
#define BYTES_SERVICE_GENRE_LEN (15)


#ifdef XTVSER_CONFIG_EXTENDED_SYNOPSIS
#if (XCATALOG_EXTENDED_EVENT_INFO_MAX_LEN < MW_MAX_EVENT_EXTENDED_SYNOPSIS)
#error "Extended info length cannot be smaller than extended synopsis length (defined in tv_core.h)"
#endif
#endif /* XTVSER_CONFIG_EXTENDED_SYNOPSIS*/


#define XCATALOG_MAX_VIEWD_STATUS_LEN (16)

#define XCATALOG_MAX_CONTENT_SKIP_OFFSETS_LEN (38) /* 6 offsets x 4 bytes + 6 id x 2 + 2 num of offsets */


/*Possible values for E_XCATALOG_PROP_MSP_REORDER_STATUS  */
typedef enum E_MSP_REORDER_STATUS_
{
    E_MSP_REORDER_STATUS_ILLEGAL     = 0,    /*!< @brief No available status*/
    E_MSP_REORDER_STATUS_STARTED     =1,
    E_MSP_REORDER_STATUS_COMPLETED   =2,
    E_MSP_REORDER_STATUS_FAILED      =3,
    E_MSP_REORDER_STATUS_LAST
} E_MSP_REORDER_STATUS;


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

#define E_XCATALOG_PROP_IS_LOCAL_PLAYBACK ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 37)) /*!< @brief  @ This Property specify wether playback is in server
										  		@prop_type #XBOOL*/

#define E_XCATALOG_PROP_STRATEGY_BDL ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START +38)	/*!< @brief  @ This Property specify whether it is a BDL event
			       								   @prop_type #XBOOL*/
#define	E_XCATALOG_PROP_CLIENT_PLAY_POSITION ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START +39)	/*!< @brief  @ This Property stores teh last viewed position of the event in client
			       								   @prop_type #XULONG*/
#define E_XCATALOG_PROP_HEP_VIEWED ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START +40)	/*!< @brief  @ This Property store wether the event is headend purchase event
			       								   @prop_type #XBOOL*/

#define E_XCATALOG_PROP_HEP_PURCHASED ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START +40)	/*!< @brief  @ This Property store wether the event is headend purchase event
			       								   @prop_type #XBOOL*/
#define E_XCATALOG_PROP_CONTENT_ID ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 41)) /*!< @brief @MOR Content ID content identifier string [Content + Instance ID] .
									 			   @prop_type data, max size = XCATALOG_CONTENT_ID_MAX_LEN bytes */

#define E_XCATALOG_PROP_PDL_DURATION_CONVERTED ((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START + 42)) /*!< @brief @MOR The status of PDL asset duration conversion > True: conversion done
									 			   @prop_type XBOOL */

#ifdef XTVSER_FEATURE_XTAG
#define E_XCATALOG_PROP_TAG_INFO ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+43)	/*!< @brief @ This property stores the information to which tag the event belogs
												   @prop_type #XI64*/
#define E_XCATALOG_PROP_AUTO_TAG_STATUS ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+44)/*!< @brief @ This property used to set auto booking status
                                                                                                    @prop_type #XULONG*/
#endif

#define E_XCATALOG_PROP_BLOCK_EVENT_RENAME ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+45) /*!< @brief  @ This property is set if event is renamed by the user default is XFALSE
													@prop_type #XBOOL */



#define E_XCATALOG_PROP_UNIQUE_DISK_ID	((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+46)	/*!< @brief @ This property is used for storing disk label id
                                                        @prop_type #XSTRING
                                                        Disk ID stored in  [STB_ID].[Format_Timestamp] in "%08x.%08x" format. Example - disk unique ID will be
                                                        "000FFFFF.00AAAAAA" for STB ID = 0xFFFFF and Format_Timestamp=0xAAAAAA.*/
#define E_XCATALOG_PROP_CONTENT_MOVE_STATE   ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+47) /*!< @brief @This property specifies the state of copying a record from iHDD to eHDD.value UNDEF means content still in iHDD.
                                                     @prop_type #XULONG*/
#define E_XCATALOG_PROP_IS_CONTENT_AVAILABLE ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+48)  /*!< @brief @ Is Content available for playback,either from internal or external
                                                     @prop_type #XBOOL*/
#define E_XCATALOG_PROP_MEDIA_POSTER	((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+49)
#define E_XCATALOG_PROP_STAR_RATING		((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+50)
#define	E_XCATALOG_PROP_EPISODE_NUMBER	((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+51)
#define	E_XCATALOG_PROP_SEASON_NUMBER	((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+52)
#define E_XCATALOG_PROP_AUDIO_LANGUAGE	((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+53)
#define E_XCATALOG_PROP_SUBTITLE_LANGUAGE	((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+54)
#define E_XCATALOG_PROP_AUDIO_FORMAT	((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+55)
#define E_XCATALOG_PROP_ASPECT_RATIO	((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+56)
#define	E_XCATALOG_PROP_YEAR_OF_RELEASE	((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+57)
#define	E_XCATALOG_PROP_COUNTRY_OF_RELEASE	((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+58)
#define E_XCATALOG_PROP_EVENT_CA_TYPE	((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+59)
#define E_XCATALOG_PROP_CRITIC_REVIEW	((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+60)
#define E_XCATALOG_PROP_AWARD_INFO		((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+61)
#define E_XCATALOG_PROP_MARKET_MESSAGE	((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+62)
#define E_XCATALOG_PROP_KEYWORD_TAG		((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+63)
#define E_XCATALOG_PROP_CREDIT_INFO		((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+64)
#define E_XCATALOG_PROP_IS_RMD_PROPS_UPDATED ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+65)

#define E_XCATALOG_PROP_PLAYBACK_RECOMMENDED ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+66)/*!< @brief @ for PDL contetns when sufficient download completes engine sets it
                                                     @prop_type #XBOOL*/
#define E_XCATALOG_PROP_GROUP_ID 	((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+67)
#define E_XCATALOG_PROP_GROUP_ID_LENGTH	 ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+68)
#define E_XCATALOG_PROP_CONTENT_ID_LENGTH ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+69)


#define E_XCATALOG_PROP_TRANSCODE_BOOKING_PROFILES	((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+70)
#define E_XCATALOG_PROP_TRANSCODE_PROG_IDS				((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+71)
#define E_XCATALOG_PROP_TOTAL_TRANSCODE_SIZE_KB					((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+72)
#define E_XCATALOG_PROP_ACTIVE_TRANSCODE_SESSIONS_COUNT	((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+73)
/* 22032013: Change done for MRDVR CD:Bill On View Start */
#define	E_XCATALOG_PROP_VIEWED_STATUS					((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+74) 	/* New propery to store the viewed status. It is engines responsibility to update this property */
/* 22032013: Change done for MRDVR CD:Bill On View End*/
#define E_XCATALOG_PROP_ACTIVE_TRANSFER_SESSION_COUNT   ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+75)
#define E_XCATALOG_PROP_TOTAL_SIZE_KB			((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+76)

#define E_XCATALOG_PROP_IS_STREAMABLE  ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+77)
#define E_XCATALOG_PROP_IS_SIDELOADABLE ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+78)
#define E_XCATALOG_PROP_IS_READY_FOR_STREAMING ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+79)
#define E_XCATALOG_PROP_AUDIO_INFORMATION ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+80)
#define E_XCATALOG_PROP_LICENSE_BLOB	((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+81))
#define E_XCATALOG_PROP_LICENSE_BLOB_LENGTH	((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+82))
#define E_XCATALOG_PROP_SUB_LICENSE_BLOB	((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+83))
#define E_XCATALOG_PROP_SUB_LICENSE_BLOB_LENGTH	((XCATALOG_PROP)(XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+84))
#define E_XCATALOG_PROP_MSP_REORDER_STATUS  ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+85)
#define E_XCATALOG_PROP_GROUP_TITLE 	((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+86)
#define E_XCATALOG_PROP_GROUP_TYPE 	((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+87)
/*2377271 : offer type selected - added for Buy to Own Feature type:"XPURCHASED_OFFER_TYPE"*/
#define E_XCATALOG_PROP_PURCHASED_OFFER_TYPE 	((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+88)
#define E_XCATALOG_PROP_CONTENT_INSTANCE_ID 	((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+89) /*!< @brief @MOR Content Instance ID content identifier string [Content + Instance ID] */
#define E_XCATALOG_PROP_CONTENT_INSTANCE_ID_LENGTH ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+90)
#define E_XCATALOG_PROP_IS_STOP_MANUAL_RECORDING_PT 	((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+91) /*!< @brief  Check Stop Manual Recording while Prime Time. */

/* Supporting parent group properties in xcatalog */
/*!< @brief @MOR Group ID of parent */
#define E_XCATALOG_PROP_PARENT_GROUP_ID        ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+92)
/*!< @brief @MOR Length of Parent group ID */
#define E_XCATALOG_PROP_PARENT_GROUP_ID_LENGTH ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+93)
/*!< @brief @MOR Group Type of parent */
#define E_XCATALOG_PROP_PARENT_GROUP_TYPE      ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+94)
/*!< @brief @MOR Group Title of parent */
#define E_XCATALOG_PROP_PARENT_GROUP_TITLE     ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+95)

/*!< @brief @MOR To identify the XPUSH content with EST offer or not */
#define E_XCATALOG_PROP_IS_EST_OFFER            ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+96)

#define E_XCATALOG_PROP_IS_FUSION_RECORDING     ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+97)
#define E_XCATALOG_PROP_IS_EVENT_REF_NOT_DVB_SI ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+98)

/*!< @brief @MOR To identify the SERVICE GENRE details */
#define E_XCATALOG_PROP_SERVICE_GENRE            ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+99)
#define E_XCATALOG_PROP_FUSION_VFILE_LOCATOR           ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+100)

/*!< @brief @MOR To identify content skip offsets */
#define E_XCATALOG_PROP_CONTENT_SKIP_OFFSETS       ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+101)

/*!< @brief @MOR To identify the stream content are archived and catalog entry is retained. States are #XARCHIVE_STATE */
#define E_XCATALOG_PROP_ARCHIVE_CONTENT            ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+102)

/*!< @brief @MOR To identify episode count */
#define E_XCATALOG_PROP_LINEAR_EPISODE_NUMBER      ((XCATALOG_PROP)XCATALOG_PROP_PROJECT_SPECIFIC_RANGE_START+103)
/**  Transcode properties */

#define 	E_XCATALOG_PROP_STRATEGY_TRANSCODE ((XCATALOG_PROP)(XCATALOG_PROP_TRANSCODE_RANGE_START+0))
#define 	E_XCATALOG_PROP_SOURCE_PROG_ID ((XCATALOG_PROP)(XCATALOG_PROP_TRANSCODE_RANGE_START+1))
#define 	E_XCATALOG_PROP_TRANSCODE_PROFILE_ID ((XCATALOG_PROP)(XCATALOG_PROP_TRANSCODE_RANGE_START+2))
#define 	E_XCATALOG_PROP_BOOKING_CLIENT_NAME ((XCATALOG_PROP)(XCATALOG_PROP_TRANSCODE_RANGE_START+3))
#define     E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS  ((XCATALOG_PROP)(XCATALOG_PROP_TRANSCODE_RANGE_START+4))
#define		E_XCATALOG_PROP_TRANSFERRING_CLIENTS 	((XCATALOG_PROP)(XCATALOG_PROP_TRANSCODE_RANGE_START+5))
#define 	E_XCATALOG_LICENSE_EXPIRATION_TIME	((XCATALOG_PROP)(XCATALOG_PROP_TRANSCODE_RANGE_START+6))
#define 	E_XCATALOG_PROP_SOURCE_PROG_HANDLE	((XCATALOG_PROP)(XCATALOG_PROP_TRANSCODE_RANGE_START+7))
#define     E_XCATALOG_PROP_IS_BEING_TRANSFERRED  ((XCATALOG_PROP)(XCATALOG_PROP_TRANSCODE_RANGE_START+8))
#define     E_XCATALOG_PROP_TOTAL_TRANSFER_COUNT ((XCATALOG_PROP)(XCATALOG_PROP_TRANSCODE_RANGE_START+9))
#define     E_XCATALOG_PROP_TRANSCODE_ERROR_REASON ((XCATALOG_PROP)(XCATALOG_PROP_TRANSCODE_RANGE_START+10))
#define     E_XCATALOG_PROP_TRANSCODE_AUDIO_ENCODING_TYPE ((XCATALOG_PROP)(XCATALOG_PROP_TRANSCODE_RANGE_START+11))
#define     E_XCATALOG_PROP_TRANSFORM_COMPLETION_TIME ((XCATALOG_PROP)(XCATALOG_PROP_TRANSCODE_RANGE_START+12))
#define     E_XCATALOG_PROP_TRANSFERRED_TO_DEVICE ((XCATALOG_PROP)(XCATALOG_PROP_TRANSCODE_RANGE_START+13))
#define     E_XCATALOG_PROP_TRANSCODE_AUDIO_LANGUAGE  ((XCATALOG_PROP)(XCATALOG_PROP_TRANSCODE_RANGE_START+14))
#define		E_XCATALOG_PROP_MSP_SCHEDULE_REASON ((XCATALOG_PROP)(XCATALOG_PROP_TRANSCODE_RANGE_START+15))
#define 	E_XCATALOG_PROP_CURRENT_TRANSFER_COUNT	((XCATALOG_PROP)(XCATALOG_PROP_TRANSCODE_RANGE_START+16))
#define 	E_XCATALOG_PROP_TRANSFORM_PERCENTAGE    ((XCATALOG_PROP)(XCATALOG_PROP_TRANSCODE_RANGE_START+17))
#define 	E_XCATALOG_PROP_TRANSCODE_SUBTITLE_LANGUAGE    ((XCATALOG_PROP)(XCATALOG_PROP_TRANSCODE_RANGE_START+18))
#define     E_XCATALOG_PROP_TRANSCODE_SUBTITLE_ENCODING_TYPE ((XCATALOG_PROP)(XCATALOG_PROP_TRANSCODE_RANGE_START+19))
#define     E_XCATALOG_PROP_TRANSCODE_SIGNUP_ID ((XCATALOG_PROP)(XCATALOG_PROP_TRANSCODE_RANGE_START+20))
#define     E_XCATALOG_PROP_TRANSCODE_SERIES_ID ((XCATALOG_PROP)(XCATALOG_PROP_TRANSCODE_RANGE_START+21))
#define     E_XCATALOG_PROP_TRANSCODE_IS_LINKED_TO_SERIES ((XCATALOG_PROP)(XCATALOG_PROP_TRANSCODE_RANGE_START+22))
#define     E_XCATALOG_PROP_TRANSCODE_RB_EVENT_TRANSCODE ((XCATALOG_PROP)(XCATALOG_PROP_TRANSCODE_RANGE_START+23))

#define     E_XCATALOG_PROP_TRANSCODE_LAST (XCATALOG_PROP_TRANSCODE_RANGE_START+24)


#ifdef XTVSER_FEATURE_DB_OVER_SQLITE
#define E_XCATALOG_MOR_SPECIFC_PROP_LAST ((XCATALOG_PROP)XCATALOG_EXTERNAL_PROP_LAST+41)
#endif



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
#ifdef XTVSER_FEATURE_XTAG

#define  E_XFILTER_AUTOTAG_EVENTS ((XFILTER_FUNC_TYPE)(XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START+31))
									/*!< @brief @MOR Filter out all events for which auto tag is enabled*/
#define E_XFILTER_DISPLAY_EVENTS_IN_TAG ((XFILTER_FUNC_TYPE)(XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START+32))
									/*!< @brief @MOR Filter out all events belonging to this TAG*/
#endif
#define E_XFILTER_IN_EXTERNAL_HDD ((XFILTER_FUNC_TYPE)(XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 33))
                                    /*!< @brief @MOR Filter in all Events in External Hard hard disk.  */

#define E_XFILTER_RECORDING_AND_RECORD_STARTING ((XFILTER_FUNC_TYPE)(XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 34))
                                    /*!< @brief @MOR Filter in all Events currently recording and scheduler triggered to start but not yet recording.  */

#define	E_XFILTER_RECORDING_OR_RECORD_STARTING_OR_TOBE_STARTED ((XFILTER_FUNC_TYPE)(XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 35))
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
#define E_XFILTER_CSER_RECORD ((XFILTER_FUNC_TYPE)(XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 36))
#endif
#define E_XFILTER_PROJ_APPFUNC_LAST ((XFILTER_FUNC_TYPE)(XFILTER_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 37))



/* Transcoding filter range start */
#define  E_XFILTER_TRANSJOPADB_NOT_HIDDEN_TEMP ((XFILTER_FUNC_TYPE)(XFILTER_FUNC_TYPE_TRANSCODE_RANGE_START + 1))
									/*!< @brief @MOR Filter out all hidden deleted and temperory item.Possible sorting options for a catalog that are MOR specific.  */
#define E_XFILTER_TRANSCODE ((XFILTER_FUNC_TYPE)(XFILTER_FUNC_TYPE_TRANSCODE_RANGE_START + 2))
#define E_XFILTER_TRANSCODE_NOT_DELETED	((XFILTER_FUNC_TYPE)(XFILTER_FUNC_TYPE_TRANSCODE_RANGE_START + 3))




/* Possible sorting options for a catalog that are MOR specific.  */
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
#define	E_XSORT_DURATION_ASCENDING ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 8)) /*!< @brief @MOR Like E_XSORT_EVENT_DURATION, shortest item comes first in the list. Implemented for Embratel. */
#define	E_XSORT_DURATION_DESCENDING ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 9)) /*!< @brief @MOR Like E_XSORT_EVENT_DURATION, longest item comes first in the list. Implemented for Embratel. */
#define	E_XSORT_ALPHABETICALLY_CHANNELNAME ((XSORT_FUNC_TYPE) (XSORT_FUNC_TYPE_PROJECT_SPECIFIC_RANGE_START + 10)) /*!< @brief @MOR Like channel name sortineg in alphabetical order. Implemented for Embratel. */

/* @} */
#ifdef XTVSER_FEATURE_XTAG
typedef enum F_AUTOTAG_STAGE_ {
	AUTOTAG_CHECK_NOT_INITIATED = 0,
	AUTOTAG_CHECK_INITIATED,	/*!< @brief autotag initiated */
	AUTOTAG_CHECK_SYNCHRONOUS,	/*!< @brief autotag of synchronous stage*/
	AUTOTAG_CHECK_ASNCHRONOUS,	/*!< @brief autotag asynchronous*/
	AUTOTAG_CHECK_COMPLETED,	/*!< @brief autotag asynchronous completed*/
	AUTOTAG_ILLEGAL
}F_AUTOTAG_STAGE;
#endif

/** @brief The possible archive states for #E_XCATALOG_PROP_ARCHIVE_CONTENT  property*/
typedef enum XARCHIVE_STATE_ {
    E_XARCHIVE_STATE_UNDEF = 0,  /*!< @brief  Default in catalog indicating the content is not archived */
    E_XARCHIVE_STATE_TO_SAVE,    /*!< @brief  To Preserve the event in catalog */
    E_XARCHIVE_STATE_SAVING,     /*!< @brief  The event is being saved as archive ( stream content is being deleted ) */
    E_XARCHIVE_STATE_SAVED,      /*!< @brief  The event is archived (stream & meta data files are deleted) and xcatalog entry is retained */

} XARCHIVE_STATE;

typedef struct _XTRANSCODE_PROFILE_ID_LIST_
{
    XULONG TransProfileId[XCATALOG_MAX_TRANS_PROFILE_IDS];
    XUCHAR audio_lang[XCATALOG_MAX_TRANS_PROFILE_IDS][3];
    XUCHAR subt_lang[XCATALOG_MAX_TRANS_PROFILE_IDS][3];
}XTRANSCODE_PROFILE_ID_LIST;

typedef struct _XTRANSCODE_PROG_ID_LIST_
{
	XULONG	TransProgramId[XCATALOG_MAX_TRANS_PROFILE_IDS];

}XTRANSCODE_PROGRAM_ID_LIST;

typedef struct _audio_type
{
   XSTREAM_ENCODING_TYPE  encoding_type;
   XUCHAR                 lang[4];
}XAUDIO_TYPE;

typedef struct  _audio_info
{
    XAUDIO_TYPE audio_info_array[XCATALOG_AUDIO_INFO_SIZE];
    XUCHAR      num_of_stream_info;
} XAUDIO_INFO;

typedef struct _dvb_service_genre_info
{
    /* filter based on multiple service genre */
    XULONG                  genre_list[BYTES_SERVICE_GENRE_LEN];
    /* number of service genre in genre list */
    XUCHAR                  genre_list_size     ;

} XDVB_SERVICE_GENRE_INFO;

#ifdef __cplusplus
}
#endif

#endif      /* #ifndef _X37_PROJ_H_ */

