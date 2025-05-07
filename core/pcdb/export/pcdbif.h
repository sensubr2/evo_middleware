/*****************************************************************************
*  Copyright (c) 2009  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : PCDB
*  Task/Module Name       :
*  File Name              : PCDBIF
*  Author                 : Sivaelango.R
*  Originated             :
*
*  Description            : This file provides the required interface for accessing the PCDB component 
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef _PCDBIF_H
#define _PCDBIF_H

#ifdef __cplusplus
extern "C" {
#endif

#include "xtvtypes.h"
#include "x37_common.h"
#include "systemstring.h"
#include "systemutil_dlist.h"


#define PCDB_MAX_SCHEMA_TBL_NAME_LEN         (8)
#define PCDB_INVALID_RESULT_VALUE			0

#define   PCDB_MAX_SORT_CRITERIA               ( 3U)    /*!< @brief Maximum Sort criteria supported. */

/*! @{ */
/*! @addtogroup STREAM_DEFINITION_FLAGS filter*/
#define PCDB_SEARCH_PROP_FLAG_SD_EVENT             ( 0x0001U) /*!< @brief Flag to filter Standard Definition events or assets. */
#define PCDB_SEARCH_PROP_FLAG_HD_EVENT             ( 0x0002U) /*!< @brief Flag to filter High Definition events or  assets. */
#define PCDB_SEARCH_PROP_FLAG_3D_EVENT             ( 0x0004U) /*!< @brief Flag to filter 3D events or assets. */
#define PCDB_SEARCH_PROP_FLAG_UHD_4K_EVENT         ( 0x0008U) /*!< @brief Flag to filter UHD_4K events or assets. */
#define PCDB_SEARCH_PROP_FLAG_UHD_HDR10_EVENT      ( 0x0010U) /*!< @brief Flag to filter UHD_HDR10 events or assets. */
#define PCDB_SEARCH_PROP_FLAG_UHD_HDR10_PLUS_EVENT ( 0x0020U) /*!< @brief Flag to filter UHD_HDR10+ events or assets. */
#define PCDB_SEARCH_PROP_FLAG_UHD_HLG_EVENT        ( 0x0040U) /*!< @brief Flag to filter UHD_HLG events or assets. */
/*! @} */

/*! @addtogroup PPV_STAT_FLAGS filter */
#define PCDB_SEARCH_PROP_FLAG_IPPV         ( 0x0080U) /*!< @brief Flag to filter Impulse Pay-Per-View events or assets. */
#define PCDB_SEARCH_PROP_FLAG_OPPV         ( 0x0100U) /*!< @brief Flag to filter Order ahead Pay-Per-View events or assets. */
/*! @} */

/*! @addtogroup IS_VIEWED filter*/
#define PCDB_SEARCH_PROP_FLAG_IS_VIEWED    ( 0x0200U) /*!< @brief Flag to filter viewed events>*/
/*! @} */

/*! @addtogroup IS_EVENT_LOCKED filter*/
#define PCDB_SEARCH_PROP_FLAG_IS_LOCKED    ( 0x0400U) /*!< @brief Flag to filter parental locked events>*/
/*! @} */

/*! @addtogroup IS_KEEP filter*/
#define PCDB_SEARCH_PROP_FLAG_IS_KEEP      ( 0x0800U) /*!< @brief Flag to filter keep events>*/
/*! @} */

/*! @addtogroup IS_SHARABLE filter */
#define PCDB_SEARCH_PROP_FLAG_IS_USER_SHAREABLE   ( 0x1000U) /*!< @brief Flag to filter shareable events>*/
#define PCDB_SEARCH_PROP_FLAG_IS_SYSTEM_SHAREABLE ( 0x2000U) /*!< @brief Flag to filter system shareable events>*/
/*! @} */

#define PCDB_SEARCH_PROP_FLAG_IS_HEP_PURCHASED    ( 0x01000000U) /*!< @brief Flag to filter HEP Purchaced events */
#define PCDB_SEARCH_PROP_FLAG_IS_SUBSCRIPTION	  ( 0x02000000U) /*!< @brief Flag to filter Subscription events */
#define PCDB_SEARCH_PROP_FLAG_IS_CLEAR            ( 0x04000000U) /*!< @brief Flag to filter CLEAR events */

#define PCDB_SEARCH_PROP_FLAG_SIGNUP_BOOKING_SAVE ( 0x08000000U) /*!< @brief Flag to filter group keep events */
#define PCDB_SEARCH_PROP_FLAG_VALID_SIGNUP        ( 0x10000000U) /*!< @brief Flag to filter valid signup events */

/*! @addtogroup IS_PLAYABLE filter */
#define PCDB_SEARCH_PROP_FLAG_IS_PLAYBACK_RECOMMENDED  ( 0x20000000U) /*! < @brief Flag to filter playable events>*/
/*! @} */

#define PCDB_SEARCH_PROP_FLAG_IS_SFRB             ( 0x40000000U) /*! < @brief Flag to filter sfrb events>*/

#define PCDB_SEARCH_PROP_FLAG_IS_REVIEW_BUFFER    ( 0x80000000U) /*! < @brief Flag to filter review buffer events>*/

#define PCDB_SEARCH_PROP_FLAG_IS_STREAMABLE       ( 0x0001U)    /*! < @brief Flag to filter steamable events*/

#define PCDB_SEARCH_PROP_FLAG_IS_SIDELOADABLE     ( 0x0002U)    /*! < @brief Flag to filter side-loadable events*/

#define PCDB_SEARCH_PROP_FLAG_IS_BTO           ( 0x0004U)    /*! < @brief Flag to filter Buy to Own events*/



/*! @brief Exact match of search string in title */
#define PCDB_RELEVANCY_SCORE_TITLE_FULL_MATCH    ((XUCHAR)5)

/*! @brief Partial match of search string that starts with the Title */
#define PCDB_RELEVANCY_SCORE_TITLE_PART_MATCH    ((XUCHAR)4)

/*! @brief Exact match of search string in synopsis*/
#define PCDB_RELEVANCY_SCORE_NON_TITLE_MATCH  	 ((XUCHAR)3)

/*! @brief Invalid relevancy score*/
#define PCDB_INVALID_RELEVANCY_SCORE             ((XUCHAR)-1)   

/*! @brief Invalid user data; if user data is this value there will be no call back  */
#define PCDB_INVALID_CLIENT_USER_DATA			 (0)

/*! @brief Invalid pcdb session handle */
#define PCDB_INVALID_SESSION_HANDLE              ((XULONG)-1)   

/*! @brief Invalid pcdb client handle */
#define PCDB_INVALID_CLIENT_HANDLE               ((XULONG)-1)   

/*! @brief Invalid expiration time */
#define PCDB_INVALID_EXPIRATION_TIME              (0x7fffffff)

/*! @brief Handle to a PCDB session. */
typedef XULONG PCDB_SESSION_HANDLE;

/*! @brief Handle to a PCDB client user data. */
typedef XULONG PCDB_CLIENT_USER_DATA;

/*! @brief Handle to a PCDB client. */
typedef XULONG PCDB_CLIENT_HANDLE;

/*! @brief Handle to a PCDB result elem. */
typedef XULONG PCDB_RESULT_ELEM;

/*! @brief Handle to a string defined using the SYSTEM STRING library. */
typedef SYSTEMSTRING_Handle PCDB_SYSTEM_STRING;

/*! @brief Handle to a D-List defined using the SYSTEM D-List library. */
typedef SYSTEMUTIL_DLIST_List_t PCDB_RESULT_SYSTEM_DLIST;

/*! @brief Handle to a Language defined using the SYSTEM string library. */
typedef SYSTEMLANG_ISO639 PCDB_STRING_LANGUAGE;

/*! @brief Handle to a Encoding defined using the SYSTEM string library. */
typedef SYSTEMSTRING_Encoding PCDB_STRING_ENCODING;

/*! @addtogroup BOOKING_TYPE filter*/
typedef enum _PCDB_BOOKING_TYPE_ {
    PCDB_BOOK_TYPE_UNDEF,          /*!< @brief Undefined type       (0) */ 
    PCDB_BOOK_TYPE_REMINDER,       /*!< @brief reminder             (1)  */
    PCDB_BOOK_TYPE_RECORDING,      /*!< @brief recording            (2)*/
	PCDB_BOOK_TYPE_SW_DOWNLOAD,    /*!< @brief software download    (3) */
	PCDB_BOOK_TYPE_DOWNLOAD,       /*!< @brief download             (4)*/	
	PCDB_BOOK_TYPE_RB_ONLY,		   /*!< @brief RB event only        (5)*/
	PCDB_BOOK_TYPE_REMIND_N_RECORD,/*!< @brief remind and record    (6)*/
	PCDB_BOOK_TYPE_REMIND_N_RB,	   /*!< @brief remind and RB        (7)*/
	PCDB_BOOK_TYPE_PRIME,          /*!< @brief only prim time       (8)*/
	PCDB_BOOK_TYPE_REMIND_N_PRIME, /*!< @brief remind and prim time (9)*/
	PCDB_BOOK_TYPE_LAST		       /*!< @brief (1)*/	
}PCDB_BOOKING_TYPE;
/*! @} */

/*! @addtogroup BASE_BOOKING_TYPE_ filter*/
typedef enum _PCDB_BASE_BOOKING_TYPE_ {  
    PCDB_BASE_BOOKING_TYPE_UNDEF    = 0,
    PCDB_BASE_BOOKING_TYPE_TIMER    = 1,
    PCDB_BASE_BOOKING_TYPE_EPG      = 2,
    PCDB_BASE_BOOKING_TYPE_DOWNLOAD = 3,
}PCDB_BASE_BOOKING_TYPE; 
/*! @} */

/*! @addtogroup BOOKING_SOURCE_ filter*/
typedef enum _PCDB_BOOKING_SOURCE_ {
    PCDB_BOOKING_SOURCE_UNDEF             = 0,
    PCDB_BOOKING_SOURCE_USER              = 1,
    PCDB_BOOKING_SOURCE_REMOTE            = 2,
    PCDB_BOOKING_SOURCE_BOOKABLE_PROMO    = 3,
    PCDB_BOOKING_SOURCE_PUSH_SIGNUP       = 4,
    PCDB_BOOKING_SOURCE_SERIES_SIGNUP     = 5,
    PCDB_BOOKING_SOURCE_TIME_BASED_SIGNUP = 6,
    PCDB_BOOKING_SOURCE_DYNAMIC           = 7,
}PCDB_BOOKING_SOURCE;
/*! @} */

/*! @brief Values describing the status of whether the content is archived or not.
    They are used for the #E_XCATALOG_PROP_ARCHIVE_CONTENT property with #XARCHIVE_STATE states. */
typedef enum _PCDB_ARCHIVE_STATE_ {
    PCDB_ARCHIVE_STATE_UNDEF               = 0,    /* This status indicates the content is not archived */
    PCDB_ARCHIVE_STATE_TO_SAVE             = 1,    /* This status intermittent status of archive process to start */
    PCDB_ARCHIVE_STATE_SAVING              = 2,    /* This status intermittent status of archive process in progress */
    PCDB_ARCHIVE_STATE_SAVED               = 3     /* This status indicates the content is archived */
}PCDB_ARCHIVE_STATE;

/** @brief Values describing the status of the recording request. They are used for the #E_XCATALOG_PROP_RECORD_BOOKING_STATUS property. */
typedef enum PCDB_RECORD_STATUS_ {
    E_PCDB_RECORD_STATUS_ILLEGAL           = 0,    /*!< @brief No available status*/
    E_PCDB_RECORD_STATUS_TO_RECORD         = 1,    /*!< @brief Event booked for recording*/
    E_PCDB_RECORD_STATUS_STARTING_RECORD   = 2,    /*!< @brief Event is starting record process*/
    E_PCDB_RECORD_STATUS_RECORDING         = 3,    /*!< @brief Event is currently recording */
    E_PCDB_RECORD_STATUS_ENDING_RECORD     = 4,    /*!< @brief Event is ending recording process*/
    E_PCDB_RECORD_STATUS_ENDED             = 5,    /*!< @brief Event recording has ended */
    E_PCDB_RECORD_STATUS_SUSPENDED         = 7,    /*!< @brief Event recording is temporarily suspended */
    E_PCDB_RECORD_STATUS_FAILED            = 8,    /*!< @brief Event recording failed */
    E_PCDB_RECORD_STATUS_LAST               	   /*!< @brief Dummy last value */
} PCDB_RECORD_STATUS;

/** @brief Values describing the status of the downloading request. They are used for the #E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS property. */
typedef enum PCDB_DOWNLOAD_STATUS_ {
    E_PCDB_DOWNLOAD_STATUS_ILLEGAL           = 0,    /*!< @brief No available status*/
    E_PCDB_DOWNLOAD_STATUS_TO_DOWNLOAD 		 = 1,    /*!< @brief Event booked for download */
    E_PCDB_DOWNLOAD_STATUS_STARTING_DOWNLOAD = 2,    /*!< @brief Event is starting download process*/
    E_PCDB_DOWNLOAD_STATUS_DOWNLOADING       = 3,    /*!< @brief Event is currently downloading */
    E_PCDB_DOWNLOAD_STATUS_ENDING_DOWNLOAD 	 = 4,    /*!< @brief Event is ending downloading process*/
    E_PCDB_DOWNLOAD_STATUS_ENDED           	 = 5,    /*!< @brief Event downloading has ended */
    E_PCDB_DOWNLOAD_STATUS_SUSPENDED         = 6,    /*!< @brief Event downloading is temporarily suspended */
    E_PCDB_DOWNLOAD_STATUS_FAILED            = 7,    /*!< @brief Event downloading is failed*/
    E_PCDB_DOWNLOAD_STATUS_LAST                      /*!< @brief Dummy last value */
} PCDB_DOWNLOAD_STATUS;

/** @brief Values describing the status of the reminder request. They are used for the #E_XCATALOG_PROP_REMINDER_BOOKING_STATUS property. */
typedef enum PCDB_REMINDER_STATUS_ {
    E_PCDB_REMINDER_STATUS_ILLEGAL    = 0, /*!< @brief No available status*/
    E_PCDB_REMINDER_STATUS_TO_REMIND  = 1, /*!< @brief Event booked for reminder*/
    E_PCDB_REMINDER_STATUS_REMINDED   = 2, /*!< @brief Event had been reminded */
    E_PCDB_REMINDER_STATUS_FAILED     = 4, /*!< @brief Event had been reminded */
    E_PCDB_REMINDER_STATUS_LAST       = 5, /*!< @brief Dummy last value */
} PCDB_REMINDER_STATUS;

/*! @} */
typedef enum _PCDB_PDL_CONTENT_TYPE_   {
    PCDB_PDL_CONTENT_TYPE_UNDEF           = 0,  /*!< @brief Undefined type (no PDL)*/    
    PCDB_PDL_CONTENT_TYPE_REGULAR_VIDEO   = 1,  /*!< @brief regialt video*/    
    PCDB_PDL_CONTENT_TYPE_HELP_VIDEO      = 2,  /*!< @brief help video */
    PCDB_PDL_CONTENT_TYPE_MARKETING_VIDEO = 3,  /*!< @brief marketing video*/    
    PCDB_PDL_CONTENT_TYPE_TRAILER_VIDEO   = 4,  /*!< @brief trailer video*/
    PCDB_PDL_CONTENT_TYPE_ALL             = 5,  /*!< @brief Do not filter*/    
}PCDB_PDL_CONTENT_TYPE;

/** @brief Values that denote whether the session is still alive or not . Currently there is no significance as such , these can be used in future wherever applicable */
/*typedef enum _PCDB_ASYNC_STATUS
{
    PCDB_ASYNC_STATUS_SESSION_DEAD=0,
    PCDB_ASYNC_STATUS_SESSION_ALIVE=1,
}PCDB_ASYNC_STATUS;*/

/*! @} */
typedef enum _PCDB_SEARCH_STATUS
{
    PCDB_SEARCH_STATUS_UNDEF       = 0, /*!< @brief Undefined Search Status. */
    PCDB_SEARCH_STATUS_INITIATED   = 1, /*!< @brief Search Initiated.*/
    PCDB_SEARCH_STATUS_PARTIAL     = 2, /*!< @brief Search in progress but partial
                                                         results are available.*/
    PCDB_SEARCH_STATUS_COMPLETED   = 3, /*!< @brief Search completed.*/
    PCDB_SEARCH_STATUS_INTERRUPTED = 4, /*!< @brief Search Interrupted.*/
    PCDB_SEARCH_STATUS_FAILED      = 5, /*!< @brief Search Failed.*/
    PCDB_SEARCH_STATUS_CLOSED      = 6, /*!< @brief Session has been closed. */
    PCDB_SEARCH_STATUS_LAST_VALUE  = 7, /*!< @brief Last value of Search Status. */
}PCDB_SEARCH_STATUS;    

typedef enum _PCDB_DB_STATUS
{
    PCDB_DB_STATUS_UNDEF					= 0,	/*!< @brief No available status */
	PCDB_DB_STATUS_REBUILDING_DB			= 1,	/*!< @brief No DB is available. Initializing for population. 
															This status is notified to registered clients while 
															switching from live to PVR and vice-versa */
    PCDB_DB_STATUS_POPULATING_LIVE_DB		= 2,	/*!< @brief Live Database is being populated */
    PCDB_DB_STATUS_POPULATED_LIVE_DB		= 3,	/*!< @brief Live Database is ready */
	PCDB_DB_STATUS_POPULATING_PVR_DB		= 4,	/*!< @brief PVR Database is being populated */
    PCDB_DB_STATUS_POPULATED_PVR_DB			= 5,	/*!< @brief PVR Database is ready */
    PCDB_DB_STATUS_LAST_VALUE						/*!< @brief Dummy last value */
}PCDB_DB_STATUS;

typedef enum _PCDB_COTENT_STATUS
{
    
    PCDB_CONTENT_STATUS_ILLEGAL       = 0,    /*!< @brief No available status*/
    PCDB_CONTENT_STATUS_NO_CONTENT    = 1,    /*!< @brief No content available*/
    PCDB_CONTENT_STATUS_PARTIAL       = 2,    /*!< @brief Only part of the content is available */
    PCDB_CONTENT_STATUS_ALL           = 3,    /*!< @brief All content so far is available */
    PCDB_CONTENT_STATUS_CORRUPTED     = 5,    /*!< @brief Content is corrupted and cannot be accessed */
    PCDB_CONTENT_STATUS_LAST                  /*!< @brief Dummy last value */
}PCDB_CONTENT_STATUS;

/*! @brief Enumeration listing the transcoding booking status */
typedef enum PCDB_TRANSCODE_BOOKING_STATUS_ {
    PCDB_TRANSCODE_BOOKING_STATUS_ILLEGAL              = 0,    /*!< @brief No available status*/
    PCDB_TRANSCODE_BOOKING_STATUS_TO_TRANSCODE         = 1,    /*!< @brief Event booked for transcode */
    PCDB_TRANSCODE_BOOKING_STATUS_STARTING_TRANSCODE   = 2,    /*!< @brief Event is starting transcode process*/
    PCDB_TRANSCODE_BOOKING_STATUS_TRANSCODING          = 3,    /*!< @brief Event is currently transcoding */
    PCDB_TRANSCODE_BOOKING_STATUS_ENDING_TRANSCODE     = 4,    /*!< @brief Event is ending transcode process*/
    PCDB_TRANSCODE_BOOKING_STATUS_ENDED                = 5,    /*!< @brief Event transcode has ended */
    PCDB_TRANSCODE_BOOKING_STATUS_SUSPENDED            = 6,    /*!< @brief Event transcode is temporarily suspended */
    PCDB_TRANSCODE_BOOKING_STATUS_FAILED               = 7,    /*!< @brief Event transcode is failed */
    PCDB_TRANSCODE_BOOKING_STATUS_LAST                 = 8     /*!< @brief Dummy last value */
} PCDB_TRANSCODE_BOOKING_STATUS;


/*! @brief Enumeration listing the String types used in #PCDB_STRING_DATA. */
typedef enum PCDB_STRING_TYPE_
{
    PCDB_STRING_TYPE_UNDEF            = 0,  /*!< @brief Undefined String type. */
    PCDB_STRING_TYPE_PLAIN_STRING     = 1,  /*!< @brief Character Pointer used to set strings. */
    PCDB_STRING_TYPE_SYSTEM_STRING    = 2,  /*!< @brief System String Library used to set strings. */
    PCDB_STRING_TYPE_DVB_STRING       = 3,  /*!< @brief The DVB string as recieved from Catalog. */
    PCDB_STRING_TYPE_UTF8_STRING      = 4,  /*!< @brief The UTF8 converted string. */    
    PCDB_STRING_TYPE_LAST_VALUE       = 5,  /*!< @brief Last Value of String Type. */
}PCDB_STRING_TYPE;

/*! @brief Enumeration listing the GROUPING of results based on SERIES/SIGNUP ID. */
typedef enum PCDB_GROUP_TYPE_
{
    PCDB_GROUP_TYPE_UNDEF         = 0x0U,        /*!< @brief Undefined Group type flag. */
    PCDB_GROUP_TYPE_PUSH          = 0x1U,        /*!< @brief Group based on PUSH */
    PCDB_GROUP_TYPE_SERIES_ID     = 0x2U,        /*!< @brief Group based on series ID */
    PCDB_GROUP_TYPE_PRESENTATION  = 0x4U,        /*!< @brief Group based on presentation events. */
    PCDB_GROUP_TYPE_SHOW          = 0x8U,        /*!< @brief Group based on show events. */
    PCDB_GROUP_TYPE_SIGNUP_ID     = 0x20U,       /*!< @brief Group based on signup ID */
    PCDB_GROUP_TYPE_SERIES_NAME   = 0x80U,       /*!< @brief Group based on Series name signalled with <0x8c> */
    PCDB_GROUP_TYPE_PRIME_TIME    = 0x100U,      /*!< @brief Group based on PrimeTime */
    PCDB_GROUP_TYPE_SEASON        = 0x200U,      /*!< @brief Group based on SEASON */
    PCDB_GROUP_TYPE_LAST          = 0xFFFFFFFFU  /*!< @brief Last value */
}PCDB_GROUP_TYPE;

/* Need to find the datatype and size of each property below */
typedef enum _PCDB_PROP
{
	E_PCDB_PROP_UNDEF                    = 0,
    /* common properties*/
    E_PCDB_PROP_LOCATOR_EVENT            = 1, /* Cat Prop : E_XCATALOG_PROP_LOCATOR_EVENT;
                                                  Type : XDATA, size = XLOCATOR_EVENT(9 bytes)*/
    E_PCDB_PROP_LOGICAL_CHANNEL          = 2, /* Cat Prop : E_XCATALOG_PROP_LOGICAL_CHANNEL; Type : XUSHORT;   size: 2 bytes*/
    E_PCDB_PROP_CHANNEL_NAME             = 3, /* Cat Prop : E_XCATALOG_PROP_CHANNEL_NAME;
                                                  Type : string, max size = MW_MAX_EVENT_NAME *;   size: 61 bytes*/
    E_PCDB_PROP_EVENT_NAME               = 4, /* Cat Prop : E_XCATALOG_PROP_EVENT_NAME;
                                                  Type : string, max size = MW_MAX_EVENT_NAME *;   size: 61 bytes*/
    E_PCDB_PROP_EXT_EVENT_DESCR          = 5, /* Cat Prop : E_XCATALOG_PROP_EXT_EVENT_DESCR;
                                                  Type : string, size = MW_MAX_EVENT_SYNOPSIS(size: 250 bytes)*/
    E_PCDB_PROP_GENRE                    = 6, /* Cat Prop : E_XCATALOG_PROP_GENRE;  Type : XUCHAR/2;   size:4 bits*/
    E_PCDB_PROP_SUBGENRE                 = 7, /* Cat Prop : E_XCATALOG_PROP_GENRE; Type : XUCHAR/2;   size:4 bits*/
    E_PCDB_PROP_RATING                   = 8, /* Cat Prop : E_XCATALOG_PROP_RATING; Type : XUSHORT;   size: 2 bytes*/
    E_PCDB_PROP_SERIES_ID                = 9, /* Cat Prop : E_XCATALOG_PROP_SERIES_ID; Type : XULONG;   size: 4 bytes*/
    E_PCDB_PROP_START_TIME               =10, /* Cat Prop : E_XCATALOG_PROP_START_TIME; Type : XULONG;   size: 4 bytes*/
    E_PCDB_PROP_END_TIME                 =11, /* Cat Prop : E_XCATALOG_PROP_START_TIME + E_XCATALOG_PROP_DURATION; Type : XULONG;   size: 4 bytes*/
    E_PCDB_PROP_DURATION                 =12, /* Cat Prop : E_XCATALOG_PROP_DURATION; Type : XULONG;   size: 4 bytes*/
    E_PCDB_PROP_PROP_FLAGS               =13, /* Cat Prop : E_XCATALOG_PROP_FLAGS; Type : XCHAR;   size: 1 byte*/
    E_PCDB_PROP_STREAM_DEFINITION_TYPE   =14, /* Cat Prop : E_XCATALOG_PROP_STREAM_DEFINITION_TYPE; Type : XUCHAR; size:2 bits*/
    E_PCDB_PROP_ADDED_AS_LINKED          =15, /* Cat Prop : E_XCATALOG_PROP_ADDED_AS_LINKED; Type : XUCHAR;   size:1 bit*/
    E_PCDB_PROP_STRATEGY_SERIES          =16, /* Cat Prop : E_XCATALOG_PROP_STRATEGY_SERIES; Type : XBOOL;   size:1 bit*/
    E_PCDB_PROP_IPPV                     =17, /* Cat Prop : E_XCATALOG_PROP_IPPV; Type : XBOOL;   size:1 bit*/
    E_PCDB_PROP_OPPV                     =18, /* Cat Prop : E_XCATALOG_PROP_OPPV; Type : XBOOL;   size:1 bit*/
    E_PCDB_PROP_VIEWED                   =19, /* Cat Prop : E_XCATALOG_PROP_VIEWED; Type : XBOOL;   size:1 bit*/
    E_PCDB_PROP_FULLY_VIEWED             =20, /* Cat Prop : E_XCATALOG_PROP_IS_FULLY_VIEWED; Type : XBOOL;   size:1 bit*/
    E_PCDB_PROP_KEEP                     =21, /* Cat Prop : E_XCATALOG_PROP_KEEP; Type : XBOOL;   size:1 bit*/
    E_PCDB_PROP_BOOKING_TIME             =22, /* Cat Prop : E_XCATALOG_PROP_BOOKING_TIME; Type : XULONG;   size: 4 bytes*/
    E_PCDB_PROP_DISK_QUOTA_ID            =23, /* Cat Prop : E_XCATALOG_PROP_DISK_QUOTA_ID; Type : XULONG;   size: 4 bytes*/
    E_PCDB_PROP_LOCK_STATUS              =24, /* Cat Prop : E_XCATALOG_PROP_PARENTAL_LOCK; Type : bool;   size:1 bit*/
    E_PCDB_PROP_START_TIME_EXTENSION     =25, /* Cat Prop : E_XCATALOG_PROP_START_TIME_EXTENSION; Type : XULONG;   size: 4 bytes*/
    E_PCDB_PROP_RECORDED_START_TIME      =26, /* Cat Prop : E_XCATALOG_PROP_RECORD_TIME; Type : XULONG;   size: 4 bytes*/
    E_PCDB_PROP_DURATION_REAL            =27, /* Cat Prop : E_XCATALOG_PROP_DURATION_REAL; Type : XULONG;   size: 4 bytes*/
    E_PCDB_PROP_PROGRAM_SIZE_KB          =28, /* Cat Prop : E_XCATALOG_PROP_PROGRAM_SIZE_KB; Type : XUSHORT;   size: 2 bytes*/
    E_PCDB_PROP_RECORD_REASON            =29, /* Cat Prop : E_XCATALOG_PROP_RECORD_REASON; Type : RECORD_REASON(ENUM);   size: 4 bytes*/
    E_PCDB_PROP_RECORD_STATE             =30, /* Cat Prop : E_XCATALOG_PROP_RECORD_STATE; Type : RECORD_STATE(ENUM);   size: 4 bytes*/
    E_PCDB_PROP_LAST_POSITION            =31, /* Cat Prop : E_XCATALOG_PROP_LAST_POSITION; Type : XULONG;   size: 4 bytes*/
    E_PCDB_PROP_SERVICE_TYPE             =32, /* Cat Prop : E_XCATALOG_PROP_SERVICE_TYPE; Type:enum; size:4 Bytes*/
    E_PCDB_PROP_IS_PLAYING               =33, /* Cat Prop : E_XCATALOG_PROP_IS_PLAYING; Type:BOOL; size:1 Bit*/
    E_PCDB_PROP_FOLDER_NAME              =34, /* Cat Prop : E_XCATALOG_PROP_FILE_NAME; Type:XUCHAR; size:XFILE_NAME_MAX_LEN*/
    E_PCDB_PROP_SIGNUP_ID                =35, /* Cat Prop : E_XCATALOG_PROP_SIGNUP_HANDLE_ID */
    E_PCDB_PROP_FED                      =36, /* Cat Prop : E_XCATALOG_PROP_FED*/

    E_PCDB_PROP_USER_SHAREABLE           =37, /* Cat Prop : E_XCATALOG_PROP_IS_RECORDING_SHAREABLE   Type: XBOOL  */
    E_PCDB_PROP_SYSTEM_SHAREABLE         =38, /* Cat Prop : E_XCATALOG_PROP_SYSTEM_SHAREABLE Type: XBOOL 	*/
    E_PCDB_PROP_UTC_OFFSET               =39, /* Cat Prop : E_XCATALOG_PROP_UTC_OFFSET	   Type: XULONG*/
    E_PCDB_PROP_MANUAL_RECORD            =40, /* Cat Prop : E_XCATALOG_PROP_MANUAL_RECORD    Type: XBOOL 	*/
    E_PCDB_PROP_PROGRAM_ID               =41, /* Cat Prop : E_XCATALOG_PROP_PROGRAM_ID       Type: XULONG	*/

    E_PCDB_PROP_BOOKING_TYPE             =42, /* Type:PCDB_BOOKING_TYPE; size: 4 bytes*/
    E_PCDB_PROP_BASE_BOOKING_TYPE        =43, /* Type:PCDB_BASE_BOOKING_TYPE; size: 4 bytes*/
    E_PCDB_PROP_BOOKING_SOURCE           =44, /* Type:PCDB_BOOKING_SOURCE; size: 4 bytes*/
    
    E_PCDB_PROP_RECORD_STATUS            =45, /* Cat Prop : E_XCATALOG_PROP_RECORD_BOOKING_STATUS,
                                                           E_XCATALOG_PROP_IS_FAILED;
                                                    Type : PCDB_RECORD_STATUS(ENUM);   size: 4 bytes*/
    E_PCDB_PROP_PDL_DOWNLOAD_STATUS      =46, /* Cat Prop : E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS;
                                                           E_XCATALOG_PROP_IS_FAILED; 
                                                    Type : PCDB_DOWNLOAD_STATUS(ENUM);   size: 4 bytes*/                                          
    E_PCDB_PROP_REMINDER_STATUS          =47, /* Cat Prop : E_XCATALOG_PROP_REMINDER_BOOKING_STATUS
                                                           E_XCATALOG_PROP_IS_FAILED;
                                                    Type : PCDB_REMINDER_STATUS(ENUM);   size: 4 bytes*/
    E_PCDB_PROP_CONTENT_STATUS           =48, /* Cat Prop : E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS;
                                                    Type : XCONTENT_STATUS(ENUM);   size: 4 bytes*/
    E_PCDB_PROP_PDL_CONTENT_TYPE         =49, /* Cat Prop : E_XCATALOG_PROP_IS_TRAILER
                                                           E_XCATALOG_PROP_HELP_VIDEO
                                                           E_XCATALOG_PROP_IS_MARKETING_VIDEO 
                                                           E_XCATALOG_PROP_IS_DOWNLOAD_EVENT
                                                    Type : PCDB_PDL_CONTENT_TYPE(ENUM); size: 4 bytes*/
    /*Virtual Properties START*/                                                   
    E_PCDB_PROP_RELEVANCY_SCORE          =50, /* Relevancy score of the result(saved in PCDB internal Result~) */
    E_PCDB_PROP_IS_COLLAPSED             =51, /* if the result list is series collapsed*/
    E_PCDB_PROP_EXT_EVENT_INFO           =52, /* Cat Prop : E_XCATALOG_PROP_EXTENDED_EVENT_INFO; 
                                                    Type:string; size:XCATALOG_EXTENDED_EVENT_INFO_MAX_LEN*/
    E_PCDB_PROP_SERIES_NAME              =53, /* prop from signup DB */                                                      
	
    E_PCDB_PROP_GROUP_CHILD_COUNT           =54,  /*Number of collapsed items*/  

    E_PCDB_PROP_GROUP_VIEWED_CHILD_COUNT    =55,  /*Number of viewed items in the collapsed items*/

    E_PCDB_PROP_GROUP_NONVIEWED_CHILD_COUNT =56,  /*Number of non viewed items in the collapsed items*/
    /*Virtual Properties END*/                                                   
    
    /*MRDVR Properties START*/
    E_PCDB_PROP_UCRID                    =57, /* Cat Prop : E_XCATALOG_PROP_UCRID; Type: XULONG*/

    E_PCDB_PROP_EXPIRATION_TIME          =58, /* Cat Prop: E_XCATALOG_PROP_EXPIRATION_TIME 
                                                   Type: XULONG, size 4 bytes(in seconds in UTC)*/
    E_PCDB_PROP_PVOD_EXP_TIME            =59, /* Cat Prop : E_XCATALOG_PROP_PVOD_EXPIRATION_TIME   */
    E_PCDB_PROP_MED                      =60, /* Cat Prop : E_XCATALOG_PROP_MED */
    E_PCDB_PROP_IPVOD_EXP_DATE           =61, /* Cat Prop : E_XCATALOG_PROP_IPVOD_EXPIRY_DATE  */
  
	E_PCDB_PROP_FECM_ID					 =62, /* Cat Prop : E_XCATALOG_PROP_FECM_ID	Type: XUSHORT  */
    E_PCDB_PROP_PURCHASE_PACKET          =63, /* Cat Prop : E_XCATALOG_PROP_PURCHASE_PACKET    
                                                    Type: String(300 Bytes), size:MW_MAX_PURCHASE_DATA_SIZE */
    E_PCDB_PROP_PURCHASE_PACKET_VALID    =64, /* Cat Prop : E_XCATALOG_PROP_PURCHASE_PACKET_VALID Type: XULONG*/
  
    E_PCDB_PROP_OFFER_ID                 =65, /* Cat Prop: E_XCATALOG_PROP_OFFER_ID; Size: 4 Bytes */
    E_PCDB_PROP_DISK_ESTIMATED_SIZE      =66,      /* Cat Prop: E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB */
    E_PCDB_PROP_EPG_PRIVATE_DATA         =67, /* Cat Prop: E_XCATALOG_PROP_EPG_PRIVATE_DATA
                                                     Type : XDATA size :XCATALOG_EPG_PRIVATE_DATA_MAX_LEN*/
    E_PCDB_PROP_OPPV_CODE                =68, /* Cat Prop: E_XCATALOG_PROP_OPPV_OPCODE
                                                     Type: XDATA;size =  #XCATALOG_OPPV_CODE_DATA_MAX_LEN*/
    E_PCDB_PROP_ASSET_ID                 =69, /* Cat Prop: realized from E_XCATALOG_PROP_LOCATOR_IP_PROGRAM, Type: XULONG */
    E_PCDB_PROP_CONTENT_SRC_URL          =70, /* Cat Prop: E_XCATALOG_PROP_CONTENT_SRC_URL 
                                                     Type:string(512 Bytes); size :XCATALOG_MAX_CONTENT_SRC_URL_LEN   */
    E_PCDB_PROP_GROUP_PROGRAM_ID         =71, /* Cat Prop: E_XCATALOG_PROP_GROUP_PROGRAM_ID */
        
    E_PCDB_PROP_CLIENT_PLAY_POSITION     =72, /* cat prop: E_XCATALOG_PROP_CLIENT_PLAY_POSITION
                                                    Type : XULONG;   size: 4 bytes */  
    E_PCDB_PROP_HEP_PURCHASED            =73, /* cat prop: E_XCATALOG_PROP_HEP_PURCHASED
                                                    Type : XBOOL;    */                                                     
    E_PCDB_PROP_SIGNUP_BOOKING_SAVE      =74, /* cat prop: E_XSIGNUP_PROP_BOOKING_SAVE
													E_XSIGNUP_BOOKING_SAVE_TILL_DISK_FULL=0,
													E_XSIGNUP_BOOKING_SAVE_TILL_USER_DELETE=1,	
													E_XSIGNUP_BOOKING_SAVE_TILL_DATE=2
                                                    Type : XUCHAR;    */   
	E_PCDB_PROP_GROUP_TYPE               =75, /* Virtual Prop:  type : Enum :PCDB_GROUP_TYPE_FIELD*/
    E_PCDB_PROP_SUBSCRIPTION             =76, /* Virtual prop:  Type : XBOOL;    */   
    E_PCDB_PROP_CLEAR                    =77, /* Virtual prop:  Type : XBOOL;    */   
    E_PCDB_PROP_SIGNUP_CRID              =78, /*   prop from signup DB        
                                                    Type : String(257 bytes)*/
    E_PCDB_PROP_PDL_CATALOGUE_ID         =79,/*cat prop:realized from "E_XCATALOG_PROP_LOCATOR_IP_PROGRAM"
                             Type :USHORT */
    E_PCDB_PROP_PDL_IS_PLAYBACK_RECOMMENDED =80, /* cat prop: E_XCATALOG_PROP_PLAYBACK_RECOMMENDED */
    E_PCDB_PROP_DOWNLOAD_END_TIME        	=81, /* cat prop: E_XCATALOG_PROP_END_TIME */
	/* MRDVR Properties END*/  
    E_PCDB_PROP_IS_SFRB       		        =82, /* cat prop: E_XCATALOG_PROP_SAVE_FROM_RB*/
    E_PCDB_PROP_PDL_DOWNLOADED_SIZE         =83, /* Type : XI64, calculated in PCDB */
    E_PCDB_PROP_PDL_LIST_POSITION           =84, /* cat prop: E_XCATALOG_PROP_MSP_LIST_POSITION */
    E_PCDB_PROP_PDL_RESUME_ORDER            =85, /* cat prop: E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER */
    E_PCDB_PROP_PDL_SESSION_STATE           =86, /* cat prop: E_XCATALOG_PROP_MSP_SESSION_STATE */
    E_PCDB_PROP_PDL_SUSPENSION_REASON       =87, /* cat prop: E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON */
    E_PCDB_PROP_SUGGESSION_STRING           =88, /*Suggestion string for auto complete feature for Global search*/
	E_PCDB_PROP_PRICE_INFO					=89, /* cat prop: E_XCATALOG_PROP_PRICE_STR */
	E_PCDB_PROP_IS_TEMP						=90, /* cat prop: E_XCATALOG_PROP_TEMP */
    E_PCDB_PROP_XCAT_CLIENT_BITS            =91, /* cat prop: E_XCATALOG_PROP_CLIENT_BITS/Private bits, defined and managed by the owning client. Type #XUSHORT */
	/* Transcode Properties Start */
	E_PCDB_PROP_TRANSCODE_PROGRAM_ID		=92, /*cat prop: E_XCATALOG_PROP_PROGRAM_ID,XULONG , in trans.db */
	E_PCDB_PROP_TRANSCODE_BOOKING_STATUS	=93, /*cat prop: E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS , enum  PCDB_TRANSCODE_BOOKING_STATUS, in trans.db */
	E_PCDB_PROP_TRANSCODE_PROFILE_ID		=94, /*cat prop: E_XCATALOG_PROP_TRANSCODE_PROFILE_ID , XULONG, in trans.db*/
	E_PCDB_PROP_TRANSCODED_SIZE				=95, /* Type : XI64, calculated in PCDB*/
	E_PCDB_PROP_TRANSCODE_SUSPEND_REASON	=96, /*cat prop: E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON,XULONG, in trans.db*/
	E_PCDB_PROP_TRANSCODE_ERROR_REASON		=97, /*cat prop: E_XCATALOG_PROP_TRANSCODE_ERROR_REASON,XULONG, in trans.db*/
	E_PCDB_PROP_TRANSCODE_BOOKING_TIME	    =98, /*cat prop: E_XCATALOG_PROP_BOOKING_TIME,XULONG, in trans.db*/
	E_PCDB_PROP_TRANSCODE_LIST_POSITION     =99, /* cat prop: E_XCATALOG_PROP_MSP_LIST_POSITION,XULONG, in trans.db */
    E_PCDB_PROP_TRANSCODE_RESUME_ORDER      =100, /* cat prop: E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER,XULONG, in trans.db */
    E_PCDB_PROP_TRANSCODE_SESSION_STATE     =101, /* cat prop: E_XCATALOG_PROP_MSP_SESSION_STATE,XUCHAR, in trans.db*/
	E_PCDB_PROP_TRANSCODE_COMPLETION_TIME   =102, /* cat prop: E_XCATALOG_PROP_TRANSFORM_COMPLETION_TIME,XULONG, in trans.db*/
	E_PCDB_PROP_TRANSCODE_FOLDER_NAME       =103, /* cat prop : E_XCATALOG_PROP_FILE_NAME; Type:XUCHAR; size:XFILE_NAME_MAX_LEN*/
    E_PCDB_PROP_TRANSCODE_IS_BEING_TRANSFERRED   =104, /* cat prop : E_XCATALOG_PROP_IS_BEING_TRANSFERRED,XBOOL,  in trans.db*/
    E_PCDB_PROP_TRANSCODE_MSP_SCHEDULE_REASON    =105, /* cat prop : E_XCATALOG_PROP_MSP_SCHEDULE_REASON,XUCHAR, in trans.db*/
    E_PCDB_PROP_TRANSCODE_CONTENT_PARTIAL_STATUS =106, /* cat prop : E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS,XULONG, in trans.db*/
    E_PCDB_PROP_TRANSCODE_PROGRAM_SIZE_KB        =107, /* Cat Prop : E_XCATALOG_PROP_PROGRAM_SIZE_KB; Type : XUSHORT;   size: 2 bytes*/
    E_PCDB_PROP_TRANSCODE_SIGNUP_PROFILE_IDS     =108, /* Signup Prop :E_XSIGNUP_PROP_TRANSCODE_PROFILES: Type ULONG; Multivalue Prop GetproplongEX*/
    E_PCDB_PROP_TRANSCODE_SESSION_LAST_ERROR     =109, /* cat prop: E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR ,Type : XULONG; Size 4 Bytes*/
	E_PCDB_PROP_TRANSCODE_DURATION_REAL			 =110, /*cat prop: E_XCATALOG_PROP_DURATION_REAL, Type : XULONG; Size 4 Bytes*/
	E_PCDB_PROP_TRANSCODE_REORDER_STATUS         =111, /*cat prop: E_XCATALOG_PROP_MSP_REORDER_STATUS, Type: XULONG; size 4 Bytes*/
	/* Transcode Properties End */
    E_PCDB_PROP_HEP_VIEWED_STATUS        	=112, /* cat prop: E_XCATALOG_PROP_VIEWED_STATUS; Type : XDATA */  
														
	E_PCDB_PROP_IS_REVIEW_BUFFER            =113, /* cat prop: E_XCATALOG_PROP_REVIEW_BUFFER, XBOOL*/
	E_PCDB_PROP_IS_STREAMABLE               =114, /* cat prop: E_XCATALOG_IS_STREAMABLE, XBOOL*/
	E_PCDB_PROP_IS_SIDELOADABLE             =115, /* cat prop: E_XCATALOG_IS_SIDELOADABLE, XBOOL*/
	E_PCDB_PROP_USER_TAG_NAME               =116, /*Tag prop : E_XTAG_PROP_TAGNAME ; Type : XCHAR , size:XTAG_MAX_TAG_NAME_LENGTH  */
	E_PCDB_PROP_IS_READY_FOR_STREAMING      =117, /* cat prop : E_XCATALOG_PROP_IS_READY_FOR_STREAMING ; Type : XBOOL */ 
	E_PCDB_PROP_PDL_REORDER_STATUS          =118,
	E_PCDB_PROP_GROUP_SET_ID_STR            =119, /* cat prop : E_XCATALOG_PROP_GROUP_ID ; Type : STRING(Max 128 Bytes)*/ 
    E_PCDB_PROP_GROUP_SET_ID                =120, /* cat prop : Type : long (mapping pcdb generated value for group id string)*/ 
    E_PCDB_PROP_OFFER_TYPE                  =121, /* cat prop : E_XCATALOG_PROP_PURCHASED_OFFER_TYPE; Type : ULONG)*/
    E_PCDB_PROP_XTV_PHY_ASSET_ID            =122, /* Cat Prop : E_XCATALOG_PROP_XTV_S_ASSET_ID; Type : XUCHAR (size: XCATALOG_XTV_S_ASSET_ID_LEN) */
    E_PCDB_PROP_MEDIA_POSTER                =123, /* Cat Prop : E_XCATALOG_PROP_MEDIA_POSTER; Type : XDATA  */
    E_PCDB_PROP_SEASON_NUMBER               =124, /* Cat Prop : E_XCATALOG_PROP_SEASON_NUMBER; Type: XULONG  */
    E_PCDB_PROP_EPISODE_NUMBER              =125, /* Cat Prop : E_XCATALOG_PROP_EPISODE_NUMBER; Type: XULONG  */
    E_PCDB_PROP_LAST                        =126
}PCDB_PROP;

/*! @brief Enuemration listing the Search Results Sort Orders exposed by PCDB. */
typedef enum PCDB_SORT_ORDER_
{
    PCDB_SORT_ORDER_UNDEF       = 0, /*!< @brief Undefined Result Sort Order. */
    PCDB_SORT_ORDER_ASCENDING   = 1, /*!< @brief Results sorted in Ascending Order. */
    PCDB_SORT_ORDER_DESCENDING  = 2, /*!< @brief Results sorted in Descending Order. */
    PCDB_SORT_ORDER_LAST_VALUE  = 3, /*!< @brief Last Value of Result Sort Order. */
}PCDB_SORT_ORDER;

typedef enum PCDB_SESSION_TYPE_
{
    PCDB_SESSION_TYPE_UNDEF         = 0, /*!< @brief Undefined Session Type. */
    PCDB_SESSION_TYPE_SEARCH        = 1, /*!< @brief Search Session. */
    PCDB_SESSION_TYPE_UPDATE        = 2, /*!< @brief Update Session. */
	PCDB_SESSION_TYPE_RETRIEVE      = 3, /*!< @brief Retrieve Session. */
    PCDB_SESSION_TYPE_LAST_VALUE    = 4, /*!< @brief Last Value of Session Type. */
}PCDB_SESSION_TYPE;

/*! @brief Enumeration listing the result fields on which sorting is supported. */
typedef enum PCDB_SORT_FIELD_
{
    PCDB_RESULT_SORT_FIELD_UNDEF               = 0, /*!< @brief Undefined Field. */
    PCDB_RESULT_SORT_FIELD_RESULT_NAME         = 1, /*!< @brief Sort on Result Name. */
    PCDB_RESULT_SORT_FIELD_START_TIME          = 2, /*!< @brief Sort on Start Time of result. */
    PCDB_RESULT_SORT_FIELD_RELEVANCY           = 3, /*!< @brief Sort based on Relevancy. */
    PCDB_RESULT_SORT_FIELD_CHANNEL_NUMBER      = 4, /*!< @brief Sort based on channel number. */
    PCDB_RESULT_SORT_FIELD_EXPIRATION_TIME     = 5,/*!< @brief Sort based on expiration time. */
    PCDB_RESULT_SORT_FIELD_EVENT_GROUP         = 6,/*!< @brief Sort based on event group.*/   
    PCDB_RESULT_SORT_FIELD_DOWNLOAD_END_TIME   = 7, /*!< @brief Sort based on download end time. */
    PCDB_RESULT_SORT_FIELD_DURATION_REAL       = 8, /*!< @brief Sort based on event duration. */
    PCDB_RESULT_SORT_FIELD_PDL_RESUME_ORDER    = 9, /*!< @brief Sort based on PDL resume order. */
    PCDB_RESULT_SORT_FIELD_LIST_POSITION       = 10,/*!< @brief Sort based on PDL list position. */
    PCDB_RESULT_SORT_FIELD_TRANSCODE_LIST_POSN = 11,/*!< @brief Sort based on Transcode List Position. */
    PCDB_RESULT_SORT_FIELD_SEASON_NUMBER       = 12,/*!< @brief Sort based on season number of a series*/
    PCDB_RESULT_SORT_FIELD_EPISODE_NUMBER      = 13,/*!< @brief Sort based on episode of a series*/
    PCDB_RESULT_SORT_FIELD_LAST_VALUE          = 14/*!< @brief Last Value of Sort Field type. */
}PCDB_SORT_FIELD;

/*! @brief Enumeration listing the various search parameter types supported by PCDB */
typedef enum PCDB_PARAM_TYPE_
{
    PCDB_PARAM_TYPE_UNDEF                    = 0,  /*!< @brief Undefined Parameter Type */

    PCDB_PARAM_TYPE_STRING_INVLAID_LOW       = 1,
    /*!< @brief This enumeration denotes the least value of string type search param enums.
         Any new string type enum must be added such that its value is higher than this. */

    PCDB_PARAM_TYPE_EVENT_NAME               = 2, /*!< @brief Parameter for setting the event name search string. */
    PCDB_PARAM_TYPE_EVENT_SYNOPSIS           = 3, /*!< @brief Parameter for setting the Synopsis search string. */
    PCDB_PARAM_TYPE_LOCATOR_EVENT            = 4, /*!< @brief PCDB_AGGREGATE_DATA  XLOCATOR_EVENT>*/
    PCDB_PARAM_TYPE_STRING_INVLAID_HIGH      = 5,
    /*!< @brief This enumeration denotes the maximum value of a string type search param enums.
         Any new string type enum must be added such that its value is lower than this. */

    PCDB_PARAM_TYPE_INTEGER_INVALID_LOW      =6,
    /*!< @brief This enumeration denotes the least value of integer type search param enums.
         Any new integer type enum must be added such that its value is higher than this. */
         
    PCDB_PARAM_TYPE_RECORD_STATUS            =7,  /*!< @brief enum XRECORD_BOOKING_STATUS >*/
    PCDB_PARAM_TYPE_PDL_DOWNLOAD_STATUS      =8,  /*!< @brief enum XRECORD_BOOKING_STATUS >*/
    PCDB_PARAM_TYPE_REMINDER_STATUS          =9,  /*!< @brief Parameter to set content status filter flags 
                                                            as defined in #PCDB_REMINDER_STATUS. */
    PCDB_PARAM_TYPE_PDL_CONTENT_TYPE         =10, /*!< @brief Parameter to set content type filter flags 
                                                            as defined in #PCDB_PDL_CONTENT_TYPE. */
    PCDB_PARAM_TYPE_CONTENT_STATUS           =11, /*!< @brief Parameter to set content type filter flags 
                                                            as defined in #XCONTENT_STATUS. */
    PCDB_PARAM_TYPE_BOOKING_TYPE             =12, /*!< @brief Parameter to set event type filter
                                                     flags as defined in #PCDB_BOOKING_TYPE. */
    PCDB_PARAM_TYPE_BASE_BOOKING_TYPE        =13, /*!< @brief Parameter to set event type filter
                                                     flags as defined in #PCDB_BASE_BOOKING_TYPE. */                                           
    PCDB_PARAM_TYPE_BOOKING_SOURCE           =14, /*!< @brief Parameter to set event type filter
                                                     flags as defined in #PCDB_BOOKING_SOURCE*/
    PCDB_PARAM_TYPE_PROP_FLAGS               =15, /*!< @brief XCHAR Content Flags*/
                                                     
    PCDB_PARAM_TYPE_SERIES_ID                =16, /*!< @brief XULONG series ID>*/    
    PCDB_PARAM_TYPE_PROGRAM_ID               =17, /*!< @brief XULONG Program ID >*/
    PCDB_PARAM_TYPE_LOGICAL_CHANNEL          =18, /*!< @brief XULONG channel number>*/    
    PCDB_PARAM_TYPE_FED                      =19, /*!< @brief XULONG Event expiry (FED)  >*/    
    PCDB_PARAM_TYPE_GENRE                    =20, /*!< @brief Parameter to set the Genre 
                                                     of the event or asset as defined by the  Broadcaster. */
    PCDB_PARAM_TYPE_SUB_GENRE                =21, /*!< @brief Parameter to set the Sub-genre 
                                                     of the event or asset as defined by the Broadcaster. */
    PCDB_PARAM_TYPE_START_TIME               =22, /*!< @brief Parameter to set the Time (UTC Format) before
                                                     which a Broadcast event must not begin. */
    PCDB_PARAM_TYPE_END_TIME                 =23, /*!< @brief Parameter to set the Time (UTC Format) after
                                                     which a Broadcast event must not end. */
    PCDB_PARAM_TYPE_PARENTAL_RATING          =24, /*!< @brief Parameter to set the Parental Rating 
                                                     of the asset or event.*/
    PCDB_PARAM_TYPE_STREAM_DEFINITION        =25, /*!< @brief Parameter to set stream definition
                                                     flags as defined in #STREAM_DEFINITION_FLAGS. */
    PCDB_PARAM_TYPE_PPV_STAT                 =26, /*!< @brief Parameter to set IPPV or OPPV filter
                                                     flags as defined in #PPV_STAT_FLAGS . */
    PCDB_PARAM_TYPE_IS_VIEWED                =27, /*!< @brief Parameter to set filter for viewed events
                                                     flags as defined in #IS_VIEWED. */
    PCDB_PARAM_TYPE_KEEP                     =28, /*!< @brief Parameter to set filter for viewed events
                                                     flags as defined in #PCDB_SEARCH_PROP_FLAG_IS_KEEP. */
    PCDB_PARAM_TYPE_IS_EVENT_LOCKED          =29, /*!< @brief Parameter to set locked events filter
                                                     flags as defined in #IS_EVENT_LOCKED. */
    PCDB_PARAM_TYPE_IS_USER_SHAREABLE        =30, /*!< @brief Parameter to set filter for User sharable events
                                                     flags as defined in #IS_USER_SHAREABLE  . */
    PCDB_PARAM_TYPE_IS_SYSTEM_SHAREABLE      =31,  /*!< @brief Parameter to set filter for System sharable events
                                                     flags as defined in #IS_SYSTEM_SHAREABLE  . */
    PCDB_PARAM_TYPE_IS_HEP_PURCHASED         =32,  /*!< @brief Parameter to set filter for HEP Purchased events
                                                     flags as defined in #IS_HEP_PURCHASED  . */   
    PCDB_PARAM_TYPE_IS_SUBSCRIPTION          =33,  /*!< @brief Parameter to set filter for Subscription events
                                                     flags as defined in #IS_SUBSCRIPTION  . */          
    PCDB_PARAM_TYPE_IS_CLEAR                 =34,  /*!< @brief Parameter to set filter for CLEAR events
                                                     flags as defined in #IS_CLEAR  . */   
    PCDB_PARAM_TYPE_DOWNLOAD_END_TIME        =35,  /*!<@brief Parameter to set the download end time*/
    PCDB_PARAM_TYPE_IS_SIGNUP_BOOKING_SAVE   =36,  /*!<@brief Parameter to filter group keep events */
    PCDB_PARAM_TYPE_SIGNUP_ID                =37,  /*!<@brief Parameter to filter series events */
    PCDB_PARAM_TYPE_STRATEGY_SERIES          =38,  /*!< @brief Parameter to set filter for series events
                                                     flags as defined in #IS_VALID_SIGNUP. */
    PCDB_PARAM_TYPE_GROUP_TYPE               =39,  /*!< @brief Parameter to set group by field(PCDB_GROUP_TYPE)
                                                        If math operator is "CONTAINS", then
                                                        PCDB would use them as filters to filter "IN" only those groups requested for,
                                                        If math operator is "NOT_CONTAIN", then
                                                        PCDB would use them as filters to filter "OUT" those groups requested for
														If the math operator is "PCDB_PARAMETER_MATH_OPERATOR_IS_PART_OF", then
														PCDB would not use them as filters, rather only for grouping*/
    PCDB_PARAM_TYPE_INTEGER_INVALID_HIGH     =40,   
    /*!< @brief This enumeration denotes the maximum value of a integer type search param enums.
         Any new integer type enum must be added such that its value is lower than this. */

    PCDB_PARAM_TYPE_OPERATOR_INVALID_LOW     =41,
        /*!< @brief This enumeration denotes the least value of operator type search param enums.
             Any new operator type enum must be added such that its value is higher than this. */

    PCDB_PARAM_TYPE_OPEN_PARANTHESIS         =42, /*!< @brief Parameter to set the open paranthesis, this would be mainly
                                                    used in combination with various operators. */
    PCDB_PARAM_TYPE_CLOSE_PARANTHESIS        =43, /*!< @brief Parameter to set the close paranthesis, this would be mainly
                                                    used in combination with various operators. */
    PCDB_PARAM_TYPE_COMPARE_OPERANDS         =44, /*!< @brief Parameter to compare 2 searchable fields */
    PCDB_PARAM_TYPE_OPERATOR_INVALID_HIGH    =45,
        /*!< @brief This enumeration denotes the maximum value of operator type search param enums.
             Any new operator type enum must be added such that its value is lower than this. */

    PCDB_PARAM_TYPE_DO_COLLAPSE              =46, /*!< @brief Parameter to set filter for collapsed events*/
    PCDB_PARAM_TYPE_IS_PLAYBACK_RECOMMENDED  =47, /*!< @To be supporeted later as catalog property is virtual*/  
    PCDB_PARAM_TYPE_IS_SFRB                  =48, /*!< @brief Parameter to set filter for events
                                                      flags as defined in #IS_SFRB */
    PCDB_PARAM_TYPE_USER_TAG_NAME            =49, /*! < @brief Parameter to filter the tag names matching the input string 
                                                                                                   supported math operators EQUALS_TO and CONTAINS only*/                                                       
    /*!< @brief Transcode Search Params start */														
    PCDB_PARAM_TYPE_TRANSCODE_PROGRAM_ID     =50, /*!< @brief XULONG transcode program ID */
	PCDB_PARAM_TYPE_TRANSCODE_BOOKING_STATUS =51, /*!< @brief Parameter to set event transcode booking status
                                                     flags as defined in #PCDB_TRANSCODE_BOOKING_STATUS. */
    PCDB_PARAM_TYPE_TRANSCODE_COMPLETION_TIME =52, /*!< To be implemneted by catalog */														
	PCDB_PARAM_TYPE_TRANSCODE_SESSION_STATE   =53, /*!< To filter based on MSP session state*/
	/*!< @brief Transcode Search Params End */	
	PCDB_PARAM_TYPE_IS_REVIEW_BUFFER          =54, /*!< @brief Parameter to set filter for events flags as defined in #IS_REVIEW BUFFER */
    PCDB_PARAM_TYPE_IS_STREAMABLE             =55, /*!< @brief Parameter to set filter for streamable events */
    PCDB_PARAM_TYPE_IS_SIDELOADABLE           =56, /*!< @brief Parameter to set filter for side-loadable events */
	PCDB_PARAM_TYPE_DVB_SERIES_LOCATOR		  =57, /*!< @brief Parameter to get group content from DVB Locator*/
	PCDB_PARAM_TYPE_IS_CIRC_NAV_ENABLED		  =58, /*!< @brief Parameter to get the number of results to be displayed at once when circular navigation is opted*/
    PCDB_PARAM_TYPE_GROUP_SET_ID              =59, /*!< @brief Parameter to filter with particular GROUP_SET_ID (pcdb generated Integer) */
    PCDB_PARAM_TYPE_IS_BTO                    =60, /*!< @brief Parameter to filter BUY_TO_OWN events*/
    PCDB_PARAM_TYPE_EPG_INFO                  =61, /*!< @brief Parameter to filter EPG Info bits; masks are defined and passed by EPG
                                                        currently, only one byte of data is used out of this param value. i.e. the 0th byte.*/
    PCDB_PARAM_TYPE_SERVICE_TYPE_MASK         =62, /*!< @brief Parameter to filter service type*/
    PCDB_PARAM_TYPE_GROUP_SET_ID_STR          =63, /*!< @brief Parameter to filter with particular GROUP_SET_ID string as recieved from catalog */
    PCDB_PARAM_TYPE_SUBGROUP_SET_ID           =64, /*!< @brief Parameter to filter with particular GROUP_SET_ID (pcdb generated Integer) when PARENT_GROUP_ID exists */
    PCDB_PARAM_TYPE_IS_ARCHIVED_CONTENT       =65, /*!< @brief Parameter to filter the archived content, states are #PCDB_ARCHIVE_STATE */
    PCDB_PARAM_TYPE_SEASON_NUMBER             =66, /*!< @brief Parameter to filter the matched SEASON NUMBER */
    PCDB_PARAM_TYPE_LAST_VALUE                =67

}PCDB_PARAM_TYPE;

/*! @brief Enumeration listing the different notification types */
typedef enum PCDB_EVENT_TYPE_
{
    PCDB_EVENT_TYPE_INVALID  = 0,   /*!< @brief Undefined Event Type. */
	PCDB_EVENT_TYPE_DELETED             = 1, /*!< @brief Deleted from Catalog. */
    PCDB_EVENT_TYPE_ADDED               = 2, /*!< @brief Added in Catalog. */
    PCDB_EVENT_TYPE_UPDATED             = 3, /*!< @brief Updated in Catalog. */
    PCDB_EVENT_TYPE_TRANSCODE_DELETED   = 4, /*!< @brief Deleted in Transcode DB. */
    PCDB_EVENT_TYPE_TRANSCODE_ADDED     = 5, /*!< @brief Added in Transcode DB. */
    PCDB_EVENT_TYPE_TRANSCODE_UPDATED   = 6, /*!< @brief Updated in Transcode DB. */
    PCDB_EVENT_TYPE_TAG_ADDED           = 7, /*!< @brief Added in TAG DB. */
    PCDB_EVENT_TYPE_TAG_DELETED         = 8, /*!< @brief Deleted in TAG DB. */
    PCDB_EVENT_TYPE_TAG_UPDATED         = 9, /*!< @brief Updated in TAG DB. */
    PCDB_EVENT_TYPE_LAST                = 10, /*!< @brief Last Value. */
}PCDB_EVENT_TYPE;

/*! @brief Enumeration listing the different search result types */
typedef enum PCDB_SEARCH_RETRIEVE_RESULT_TYPE_
{
    PCDB_SEARCH_RETRIEVE_RESULT_TYPE_INVALID    = 0, /*! < @brief Undefined type. */
    PCDB_SEARCH_RETRIEVE_RESULT_TYPE_RECORD     = 1, /*! < @brief Search to be set to retrieve record search results */
    PCDB_SEARCH_RETRIEVE_RESULT_TYPE_TRANSCODE  = 2, /*! < @brief Update to be set to retrieve transcoded progIDs for a record progID */
    PCDB_SEARCH_RETRIEVE_RESULT_TYPE_USER_TAG   = 3, /*! < @brief TAG to be set to retrieve the matching tag names */
    PCDB_SEARCH_RETRIEVE_RESULT_TYPE_LAST_VALUE = 4, /*! < @brief Last Value */
}PCDB_SEARCH_RETRIEVE_RESULT_TYPE;

/*! @brief Enumeration listing the possible operations on parameters. */
typedef enum PCDB_PARAMETER_LOGIC_OPERATOR_
{
    PCDB_PARAMETER_LOGIC_OPERATOR_NONE       = 0, /*!< @brief No Operator. */
    PCDB_PARAMETER_LOGIC_OPERATOR_AND        = 1, /*!< @brief And operator. */
    PCDB_PARAMETER_LOGIC_OPERATOR_OR         = 2, /*!< @brief OR operator. */
    PCDB_PARAMETER_LOGIC_OPERATOR_LAST_VALUE = 3, /*!< @brief Last value of Parameter Operator type. */
}PCDB_PARAMETER_LOGIC_OPERATOR;

/*! @brief Enumeration listing the possible operations on parameters. */
typedef enum PCDB_PARAMETER_MATH_OPERATOR_
{
    PCDB_PARAMETER_MATH_OPERATOR_UNDEF                     = 0, /*!< @brief Undefined Parameter Operator. */
    PCDB_PARAMETER_MATH_OPERATOR_NONE                      = 1, /*!< @brief No operator. */
    PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO                 = 2, /*!< @brief Equals To Operator. */
    PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO              = 3, /*!< @brief Not Equal To Operator. */
    PCDB_PARAMETER_MATH_OPERATOR_GREATER_THAN              = 4, /*!< @brief Greater Than operator. */
    PCDB_PARAMETER_MATH_OPERATOR_GREATER_THAN_OR_EQUALS_TO = 5, /*!< @brief Greater Than OR Equals To operator. */
    PCDB_PARAMETER_MATH_OPERATOR_LESS_THAN                 = 6, /*!< @brief Lesser Than operator. */
    PCDB_PARAMETER_MATH_OPERATOR_LESS_THAN_OR_EQUALS_TO    = 7, /*!< @brief Lesser Than OR Equals To operator. */
    PCDB_PARAMETER_MATH_OPERATOR_CONTAINS                  = 8, /*!< @brief Contains operator. used for partial string */
    PCDB_PARAMETER_MATH_OPERATOR_NOT_CONTAIN               = 9, /*!< @brief Does not Contain operator. used for string */
	PCDB_PARAMETER_MATH_OPERATOR_IS_PART_OF				   = 10, /*!< @brief Is part of operator.*/
    PCDB_PARAMETER_MATH_OPERATOR_LAST_VALUE                = 11, /*!< @brief Last value of Parameter Operator type. */
}PCDB_PARAMETER_MATH_OPERATOR;

/*! @brief Enumeration listing the type of callback (used for syncronous/asynchronous retrieve results). */
typedef enum PCDB_CALLBACK_TYPE
{
    PCDB_CALLBACK_TYPE_CLIENT_CONTEX  =0,  /*!< @brief callback called from client context. 
                                                also the expected default value*/ 
    PCDB_CALLBACK_TYPE_PCDB_CONTEX    =1,  /*!< @brief callback called from PCDB context. */
    PCDB_CALLBACK_TYPE_LAST_VALUE     =2   /*!< @brief Last value of callback type. */
}PCDB_CALLBACK_TYPE;

/*! @brief Enumeration listing the current system mode */
typedef enum PCDB_SYSTEM_MODE
{
	PCDB_SYSTEM_MODE_NONE	= 0,/* !< @brief  Mode undefined*/
	PCDB_SYSTEM_MODE_LIVE	= 1,/* !< @brief  System is in live mode*/
	PCDB_SYSTEM_MODE_PVR	= 2/* !< @brief  System is in PVR mode*/
}PCDB_SYSTEM_MODE;

typedef enum PCDB_RESULT_TYPE_
{
    PCDB_RESULT_TYPE_INVALID     = 0,/* !< @brief Invalid type */
    PCDB_RESULT_TYPE_PROGRAM_ID             = 1,/* !< @brief Program IDs that have been updated */
    PCDB_RESULT_TYPE_PROP_ID                = 2,/* !< @brief Properties that have been updated */
    PCDB_RESULT_TYPE_TRANSCODE_PROGRAM_ID   = 3,/* !< @brief Transcode Program IDs that have been updated */ 
    PCDB_RESULT_TYPE_LAST_VALUE             = 4,/* !< @brief Invalid type */ 
}PCDB_RESULT_TYPE;


/*! @brief Structure used to set variable length string. */
typedef struct PCDB_PLAIN_STRING_
{
    XUCHAR       *pString;        /*!< @brief Pointer to the pString. */
    XULONG        string_len;     /*!< @brief Length of the pString in bytes. */
}PCDB_PLAIN_STRING;

/*! @brief Structure used for setting string-type Search Parameters or Result fields. */
typedef struct PCDB_STRING_DATA_
{
    PCDB_STRING_TYPE string_type;                   /*!< @brief String Type set in the union. */

    /*! @brief String Data. */
    union
    {
        PCDB_PLAIN_STRING  plain_string;            /*!< @brief Variable Length String. */
        PCDB_SYSTEM_STRING system_string;           /*!< @brief String defined using SYSTEM STRING Library. */
    }string;
}PCDB_STRING_DATA;

/*! @brief Generic data structure used for setting aggregate data-type Search Parmeters or
    Result Fields. */
typedef struct PCDB_AGGREGATE_DATA_
{
    XUCHAR     *pData;        /*!< @brief Pointer to the corresponding Aggregate data structure. */
    XUSHORT     data_len;       /*!< @brief Size of the Aggregate Data Structure in bytes. */
}PCDB_AGGREGATE_DATA;

/*! @brief Parameter bag for setting the search request */
typedef struct PCDB_PARAMETER_BAG_PARAMETER_
{
    PCDB_PARAM_TYPE type;               /*!< @brief The Parameter Type to set. */
    PCDB_PARAMETER_MATH_OPERATOR  mOperator;   /*!< @brief Operation within the param bag. */ 
    PCDB_PARAMETER_LOGIC_OPERATOR lOperator;   /*!< @brief Operation between param bags. */

    /*! @brief Parameter data that is used to set or retrieve Integer, String or Aggregate
        data to or from GSA. */
    union
    {
        XULONG                int_value;        /*!< @brief Interger Data. */
        PCDB_STRING_DATA      string_data;      /*!< @brief String Data. */
        PCDB_AGGREGATE_DATA   aggr_data;        /*!< @brief Aggregate Data. */
        PCDB_PARAM_TYPE       compare_types[2]; /*!< @brief 'type' should be PCDB_PARAM_TYPE_COMPARE_OPERANDS
                                                      Will compare 2 searchable fields.*/           
    }data;                                      /*!< @brief Data to set. */
}PCDB_PARAMETER_BAG_PARAMETER;


/*! @brief Structure used to set the Sort Criterion for a Search Session. */
typedef struct PCDB_SORT_CRITERION_
{
    PCDB_SORT_FIELD     field_type;   /*!< @brief Field on which to sort the search results. */
    PCDB_SORT_ORDER     order_type;   /*!< @brief Order of the search results. */
}PCDB_SORT_CRITERION;


/*! @brief Structure used to set Multi-level Sort options for a Search Session. */
typedef struct PCDB_SORT_CRITERIA_LIST_
{
    PCDB_SORT_CRITERION criteria[PCDB_MAX_SORT_CRITERIA];  /*!< @brief Sort Criteria to be applied */
    XULONG                 num_sort_criterion;             /*!< @brief Number of Sort criteria Set */
}PCDB_SORT_CRITERIA_LIST;

/*! @brief Structure used to set search parameter.*/
typedef struct PCDB_SEARCH_PARAMETER_
{
    PCDB_SORT_CRITERIA_LIST         sort_criteria;     /*!< @brief Structure used to set one or more sort criteria.*/
    XULONG                          max_results_req;   /*!< @brief Maximum results required from the search
                                                                       operation. */
    XULONG                          partial_threshold; /*!< @brief Parameter to set a result count threshold that
                                                                   will determine the periodicity of search notifications.
                                                                   For a non-zero value set, GSA would send
                                                                   notifications to client, whenever the current result
                                                                   count becomes a multiple of it. */
    XULONG                          time_out_limit;    /*!< @brief Maximum time to search. Zero means no limit. */

    XULONG                          num_of_params;     /*!< @brief Number of parameters filled in the param bag. */
    
    PCDB_STRING_LANGUAGE            resultLang;        /*!< @brief language used to encode the result system string*/
    PCDB_STRING_ENCODING            resultEncoding;    /*!< @brief encoding used to encode the result system string*/
    
    PCDB_PARAMETER_BAG_PARAMETER*   pParam_bag;        /*!< @brief search param to be used for performing search operation */
    XBOOL                           is_unique_title;   /*!< @brief give only unique titles*/
    XBOOL                           is_RelSoreCalcEn;  /*!< @brief Relevancy score calculation enabled?*/
    /*Autorefresh is now deprecated as this cannot be supported*/
    XBOOL                           is_Autorefresh;    /*!< @brief need to autorefresh the result list on updates*/
    XBOOL                 	        is_OfflineCacheEn; /*!< @brief Aggregated Planner - Offline Caching of results is enabled?*/
}PCDB_SEARCH_PARAM;

/* This structure is no longer used */
typedef struct _PCDB_NOTIFY_EVENT
{
    PCDB_EVENT_TYPE     event_type;
    XPROGRAM_ID         program_id;
    PCDB_PROP           updated_prop;
}PCDB_NOTIFY_EVENT;

/*! @brief Structure used to set session data.*/
typedef struct PCDB_SESSION_DATA_    
{
    PCDB_SESSION_TYPE session_type; /*!< @brief session type (search or update)*/
}PCDB_SESSION_DATA;


typedef XUCHAR PCDB_UPDATE_SEQ_NO;

/* PCDB Schema Related Prototypes */
PUBFUNC XSTATUS PCDB_CreateSchema(_in_ PCDB_SYSTEM_MODE	 mode);

/*! @brief Enumeration listing the values for CREDITS*/
typedef enum _PCDB_RMD_CREDIT_TYPE
{
    E_PCDB_RMD_CREDIT_TYPE_UNDEF       = 0U, /*!<  Undefined value                        */
    E_PCDB_RMD_CREDIT_TYPE_ACTOR       = 1U, /*!<  Indicates Credits type is Actor        */
    E_PCDB_RMD_CREDIT_TYPE_DIRECTOR    = 2U, /*!<  Indicates Credits type is Director     */
    E_PCDB_RMD_CREDIT_TYPE_PRODUCER    = 3U, /*!<  Indicates Credits type is Director     */
    E_PCDB_RMD_CREDIT_TYPE_GUEST       = 4U, /*!<  Indicates Credits type is Director     */
    E_PCDB_RMD_CREDIT_TYPE_LAST        = 64U /*!<  Last value                             */
} PCDB_RMD_CREDIT_TYPE;

/*! @brief Enumeration listing the values for Querying*/
typedef enum _PCDB_QUERY_DATA_TYPE_
{
    E_PCDB_QUERY_DATA_TYPE_UNDEF,   /*!<  */
    E_PCDB_QUERY_DATA_TYPE_INDEX,	/*!< this can be used to get any of those RMD / PCDB regular properties
											 value to start from 0*/
    E_PCDB_QUERY_DATA_TYPE_COUNT,   /*!< this can be used to get the count of the RMD properties of which are stored as a list */
    E_PCDB_QUERY_DATA_TYPE_LAST 
} PCDB_QUERY_DATA_TYPE;

/*! @brief Enumeration listing the values for the Reference type*/

typedef enum _PCDB_CONTENT_REF_TYPE_
{
    E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID,  /*!< Indicates program id is the reference type*/
    E_PCDB_CONTENT_REF_TYPE_SERIES_ID,   /*!< Indicates Series id is the reference type*/
    E_PCDB_CONTENT_REF_TYPE_CONTENT_ID,  /*!< Indicates Content Id string is the reference type*/
    E_PCDB_CONTENT_REF_TYPE_TAG_ID      /*!< Indicates Tag Handle is the reference type*/       
}PCDB_CONTENT_REF_TYPE;

/*! @brief structure passed in all the GetProp API s.Index value is passed using thisa same API.*/
typedef struct _PCDB_QUERY_DATA_
{       
    PCDB_CONTENT_REF_TYPE   content_ref_type;   /*!< Only Program ID is supported for now   */
    union{
        XULONG   program_id;     /*!< Set when content_ref_type is E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID */
        XULONG   series_id;      /*!< Set when content_ref_type is E_PCDB_CONTENT_REF_TYPE_SERIES_ID*/
        XUCHAR*  content_id_Str; /*!< Set when content_ref_type is E_PCDB_CONTENT_REF_TYPE_CONTENT_ID*/
        XULONG   tag_hdl;        /*!< Set when content_ref_type is E_PCDB_CONTENT_REF_TYPE_TAG_ID*/   
    }ref_type;

    XULONG                  prop_num;           /*!<  Property num whose value is expected*/ 
    PCDB_QUERY_DATA_TYPE    pcdb_query_type;
    union
    {
		XULONG  RMD_Index;				/*!< expecting values starting from 0 for E_PCDB_RMD_SECONDARY_INFO_INDEX*/
        XULONG  index;					/*!< expecting values starting from 0 for E_PCDB_RMD_SECONDARY_INFO_INDEX*/
    }data;
}PCDB_QUERY_DATA;

/** @addtogroup search_operations */
/*! @{ */
/*******************************************************************************
*
*  Function Name : PCDB_SEARCH_STATUS_NOTIFY
*
*******************************************************************************/
/*!
    \brief Type of PCDB Search Status notify call-back function.

         This callback is used to notify that PCDB is initiated search status and 
         the current search count.

    \param[in] session_handle Handle to PCDB search session.
    \param[in] search_status Current status of the plug-in search session-complete
                           as defined in #PCDB_SEARCH_STATUS.
    \param[in] num_results Number of results available with the plug-in thus far.
    \param[in] user_data The user context given by clients in the Search-start API.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.
*/
typedef XSTATUS ( *PCDB_SEARCH_STATUS_NOTIFY) (
                                            _in_ PCDB_SESSION_HANDLE session_handle,
                                            _in_ PCDB_SEARCH_STATUS search_status,
                                            _in_ XULONG num_results,
                                            _in_ PCDB_CLIENT_USER_DATA user_data);

/*******************************************************************************
*
*  Function Name : PCDB_STOP_SEARCH_NOTIFY
*
*******************************************************************************/
/*!
    \brief Type of PCDB Search Stop status notify call back function.

         This call back is used to notity the status of PCDB search stop operation
         initiated by various clients.

    \param[in] session_handle Handle to PCDB search session.
    \param[in] search_status Status of PCDB search as defined in #PCDB_SEARCH_STATUS.
    \param[in] user_data The user context given by clients in the Search-stop API.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.
*/
typedef XSTATUS ( *PCDB_STOP_SEARCH_NOTIFY) (
                                        _in_ PCDB_SESSION_HANDLE session_handle,
                                        _in_ PCDB_SEARCH_STATUS search_status,
                                        _in_ PCDB_CLIENT_USER_DATA user_data);
/*! @} */

/** @addtogroup search_operations */
/*! @{ */
/*******************************************************************************
*
*  Function Name : PCDB_NOTIFY_UPDATE
*
*******************************************************************************/
/*!
    \brief Type of PCDB update notification to local clients.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.
*/
typedef XSTATUS ( *PCDB_NOTIFY_UPDATE) (
                                        _in_ PCDB_SESSION_HANDLE session_handle,
                                        _in_ PCDB_NOTIFY_EVENT event,
                                        _in_ PCDB_CLIENT_USER_DATA user_data);
/*! @} */

/*******************************************************************************
*
*  Function Name : PCDB_RETRIEVE_ASYNC_NOTIFY
*
*******************************************************************************/
/*!
    \brief Type of PCDB Async Retrieval status notify call back function.

         This call back is used to notity the status of PCDB Async Retrieval operation
         initiated by various clients.

    \param[in] session_handle Handle to PCDB search session.
    \param[in] user_data The user context given by clients.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.
*/
typedef XSTATUS ( *PCDB_RETRIEVE_ASYNC_NOTIFY) (
                                        _in_ PCDB_SESSION_HANDLE session_handle,
                                        _in_ PCDB_CLIENT_USER_DATA user_data);

/*! @} */

/** @addtogroup session_operations */
/*! @{ */
/*******************************************************************************
*
*  Function Name : PCDB_NOTIFY_BATCH_UPDATE
*
*******************************************************************************/
/*!
    \brief Type of PCDB batch update notification to Update sessions. Search sessions
     will not receive update notification.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.
*/
typedef XSTATUS ( *PCDB_NOTIFY_BATCH_UPDATE) (
                                        _in_ PCDB_SESSION_HANDLE session_handle,
                                        _in_ PCDB_UPDATE_SEQ_NO update_seq_no);

/*! @} */

/** @addtogroup client notifications */
/*! @{ */
/*******************************************************************************
*
*  Function Name : PCDB_DB_STATUS_NOTIFY
*
*******************************************************************************/
/*!
    \brief Type of PCDB DB status notification to local clients.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.
*/
typedef XSTATUS ( *PCDB_DB_STATUS_NOTIFY) (
                                        _in_ PCDB_DB_STATUS db_status);
/*! @} */


/*! @brief Structure used to register a client to PCDB.*/
typedef struct _PCDB_CLIENT
{
    XUCHAR                      client_name[10];        /*!< @brief Client Name (String Field). */
    XULONG                      max_sessions;    			/*!< @brief Maximum number of SEARCH sessions 
                                                                    required by the client. */
	XULONG                      max_update_sessions;    	/*!< @brief Maximum number of update sessions 
                                                                    required by the client. */
	XULONG                      max_retrieve_sessions;  	/*!< @brief Maximum number of retrieve sessions 
                                                                    required by the client. */
    PCDB_NOTIFY_UPDATE          pCb_notify_update;      /*!< @brief update callback funcion pointer. */
    PCDB_SEARCH_STATUS_NOTIFY   pCb_notify_search_stat; /*!< @brief search status callback funcion pointer. */
    PCDB_STOP_SEARCH_NOTIFY     pCb_notify_search_stop; /*!< @brief stop search callback funcion pointer. */
	PCDB_RETRIEVE_ASYNC_NOTIFY pCb_notify_async_retrieve;  /*!< @brief async retrieve callback funcion pointer. */
    PCDB_DB_STATUS_NOTIFY         pCb_notify_db_status; /*!< @brief db status callback function pointer. */
	PCDB_NOTIFY_BATCH_UPDATE    pCb_notify_batch_update; /*!< @brief batch update callback funcion pointer.*/
} PCDB_CLIENT;

/*!@ brief Structure used to retrieve trancode data */
typedef struct PCDB_TRANSCODE_RETRIEVE_DATA_
{
    XULONG    record_prog_id;  /*!< @brief Prog_ID for which the transcode program IDs are required */
}PCDB_TRANSCODE_RETRIEVE_DATA;

/*!@brief Structure used to retrieve record data . This will be used to realise the functionalities of PCDB_GetResultProgramIds API */
typedef struct PCDB_RECORD_RETRIEVE_DATA_
{
    XULONG reserved1; /*!< @brief reserved for future use */
}PCDB_RECORD_RETRIEVE_DATA;

/*! @brief Structure used to retrieve tag data . Reserved for future use */
typedef struct PCDB_USER_TAG_RETRIEVE_DATA_
{
    XULONG reserved1; /*!< @brief reserved for future use */
}PCDB_USER_TAG_RETRIEVE_DATA;

/*! @brief Structure used to retrieve search data.*/
typedef struct PCDB_SEARCH_RETRIEVE_DATA_
{
    PCDB_SEARCH_RETRIEVE_RESULT_TYPE  search_type;  /*! < @brief Enum specifying the search/transode/tag results expected */
    union {
            PCDB_TRANSCODE_RETRIEVE_DATA transcode_data; /*! < @brief descriptor on transcode data is expected */
            PCDB_RECORD_RETRIEVE_DATA    record_data;    /*! < @brief descriptor on record data is expected */
            PCDB_USER_TAG_RETRIEVE_DATA  user_tag_data;       /*! < @brief descriptor on tag data is expected */      
        }search_retrieve_data;
}PCDB_SEARCH_RETRIEVE_DATA;


/*! @brief Structure used to retrieve update data.*/
typedef struct PCDB_UPDATE_RETRIEVE_DATA_ 
{
    PCDB_EVENT_TYPE      event_type;      /*! < @brief Enum specifying the ADDED/UPDATED/DELETED */
   	PCDB_RESULT_TYPE     result_type;     /*! < @brief Enum specifying the type for object IDs expected */ 
   	PCDB_UPDATE_SEQ_NO   sequence_number; /*! < @brief Sequence number  to be specified by clients */ 
   	XULONG               prog_id;         /*! < @brief prog_id to be filled only if result_type is set as PCDB_RESULT_TYPE_PROP_ID*/   
    XULONG               prop_id;         /*! < @brief prop_id to be filled only if transcode program IDs updated on a particular property is required*/ 
}PCDB_UPDATE_RETRIEVE_DATA;


/*! @brief Structure used to retrieve count data.*/
typedef struct PCDB_RETRIEVE_COUNT_    
{
    union {
        PCDB_SEARCH_RETRIEVE_DATA search_data; /*! < @brief descriptor on count is expected*/ 
        PCDB_UPDATE_RETRIEVE_DATA update_data; /*! < @brief descriptor on count is expected*/
    }retrieve_data;
}PCDB_RETRIEVE_COUNT;

/*! @brief Structure used to retrieve result data.*/
typedef struct PCDB_RETRIEVE_RESULT_    
{
    XULONG             num_elems;          /*! < @brief number of results expected , this will be ignored while fetching updates or transcoded items.
													To be filled later while fetching search results.*/ 
    XULONG             retrivel_index;     /*! < @brief index starting from which the results are expected ,this will be ignored while fetching updates or transcoded items.This is VALID ONLY for search results. */
    union {
        PCDB_SEARCH_RETRIEVE_DATA search_data; /*! < @brief descriptor on search results expected*/ 
        PCDB_UPDATE_RETRIEVE_DATA update_data; /*! < @brief descriptor on update results expected*/
    }retrieve_data;
}PCDB_RETRIEVE_RESULT;

/*! @brief Structure used to retrieve program ids or property ids.*/
typedef struct PCDB_RESULT_LIST_DATA_
{
	union {
	XULONG prog_id; /*! < @brief program id updated */ 
	XULONG prop_id; /*! < @brief property id updated */ 
	XULONG transcode_prog_id; /*! <@brief Transcode program id updated*/
    XULONG tag_handle; /*! <@brief Tag Handles */     
	}list_data;
}PCDB_RESULT_LIST_DATA;


/** @addtogroup general_definitions */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_RegisterClient
*
*******************************************************************************/
/*!
    \brief Registers a client with PCDB

    \param[in]   p_client The client to register, The client name should be unique.
    \param[out]  p_clientHandle Handle to the client.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    An error may occur when maximum supported clients are already registered. If more than one
    client registers with same name then error could happen.
*/

XSTATUS PCDB_RegisterClient ( _in_ PCDB_CLIENT *pClient, _out_ PCDB_CLIENT_HANDLE *pClient_handle );
/*! @} */

/** @addtogroup general_definitions */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_UnRegisterClient
*
*******************************************************************************/
/*!
    \brief Removes client from PCDB

    \param[in]   client_handle Handle to the client.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    All associated session will be released abruptly. Any more calls with this client handle will fail.
*/
XSTATUS PCDB_UnRegisterClient ( _in_ const PCDB_CLIENT_HANDLE client_handle );
/*! @} */

/** @addtogroup general_definitions */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_PopulateLiveDatabase
*
*******************************************************************************/
/*!
    \brief Populates live DB from NVRAM.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.
*/
XSTATUS PCDB_PopulateLiveDatabase(void);

/*! @} */


/** @addtogroup general_definitions */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_IsDBReady
*
*******************************************************************************/
/*!
    \brief Checks whether the DB is loaded into db manager and PCDB is ready to perform
      search operations.

    \param[out] pIs_db_ready XTRUE is stored if the DB is ready, XFALSE otherwise .

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.
*/

XSTATUS PCDB_IsDBReady ( _out_ XBOOL *pIs_db_ready );
/*! @} */

/** @addtogroup general_definitions */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_CreateSession
*
*******************************************************************************/
/*!
    \brief Allows clients to create a session.

    \param[in]   client_handle Handle to the client.
    \param[out]  pSession_handle Handle to the session on which various operations 
                            (search/browse data transfer) are possible.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.
*/
XSTATUS PCDB_CreateSession ( _in_ const PCDB_CLIENT_HANDLE client_handle,  _out_ PCDB_SESSION_HANDLE *pSession_handle );
/*! @} */


/** @addtogroup general_definitions */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_CreateSessionEx
*
*******************************************************************************/
/*!
    \brief Allows clients to create a session.

    \param[in]   client_handle Handle to the client.
	\param[in]   session data specifying whether search or update 
    \param[out]  pSession_handle Handle to the session on which various operations 
                            (search/browse data transfer) are possible.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.
*/
XSTATUS PCDB_CreateSessionEx ( _in_ const PCDB_CLIENT_HANDLE client_handle,
                                        _in_  PCDB_SESSION_DATA  session_data, 
    									_out_ PCDB_SESSION_HANDLE *pSession_handle );
/*! @} */

/** @addtogroup general_definitions */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_ReleaseSession
*
*******************************************************************************/
/*!
    \brief Releases the session allocated for a client.

    \param[in] session_handle .

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.
*/
XSTATUS PCDB_ReleaseSession ( _in_ PCDB_SESSION_HANDLE session_handle);
/*! @} */

/** @addtogroup search_operations */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_ValidateParam
*
*******************************************************************************/
/*!
    \brief This function validates the search param passed.

    \param[in] p_searchParam The parameter bag that has to be validated.
    
    \return XSTATUS_OK if the pram bag is valid.
    \return other XSTATUS_INVALID_PARAMS in case of an invalid param bag.
*/
PUBFUNC XSTATUS PCDB_ValidateParam(PCDB_SEARCH_PARAM*  p_searchParam);
/*! @{ */

/** @addtogroup search_operations */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_StartSearch
*
*******************************************************************************/
/*!
    \brief This functions starts search based on the search param passed.

    \param[in] session_handle Handle to the client.
    \param[in] p_searchParam The parameter bag that stores the search criteria for that session.
    \param[in] user_data the data to be passed when the callback function is called.

    \return XSTATUS_OK on successful execution.
	\return XSTATUS_INVALID_PARAMS if PCDB_SESSION_TYPE is not PCDB_SESSION_TYPE_SEARCH
    \return other XSTATUS values if an error occured.
*/
XSTATUS PCDB_StartSearch ( _in_ const PCDB_SESSION_HANDLE session_handle,
                                _in_ PCDB_SEARCH_PARAM* pSearch_param,
                                _in_ PCDB_CLIENT_USER_DATA user_data );
/*! @} */

/** @addtogroup search_operations */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_StopSearch
*
*******************************************************************************/
/*!
    \brief Interrupts the ongoing search operation. The status of the stop operation would be notified
      by the callback function passed.

    \param[in] session_handle Handle to the search session.
    \param[in] userData the data to be passed when the callback function is called.

    \return XSTATUS_OK on successful execution.
	\return XSTATUS_INVALID_PARAMS if PCDB_SESSION_TYPE is not PCDB_SESSION_TYPE_SEARCH
    \return other XSTATUS values if an error occured.
*/
XSTATUS PCDB_StopSearch ( _in_ const PCDB_SESSION_HANDLE session_handle,
                                _in_ PCDB_CLIENT_USER_DATA user_data );
/*! @} */

/** @addtogroup search_operations */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_CloseSearch
*
*******************************************************************************/
/*!
    \brief This function is used to destroy all previous search results using the corresponding handle.
     If the same handle is passed to fetch any result will fail.

    \param[in] session_handle Handle to the session which should be closed.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.
*/
XSTATUS PCDB_CloseSearch ( _in_ const PCDB_SESSION_HANDLE session_handle );
/*! @} */

/** @addtogroup search_operations */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_GetResultProgramIds
*
*******************************************************************************/
/*!
    \brief Used to get all program ids resulted from the search operation.

    \param[in]       session_handle Handle to the session for which the result is needed.
    \param[in]       retrivelIndex Index from which the result is requested.
    \param[_in_out_] pNum_elems pointer to the number of elements required from the PCDB.
                            The value will be modified if fewer results are found than requested.
    \param[_in_out_] pProgram_ids Memory to store the program ids are allocated by the caller, will
                       be filled by PCDB and retured.
    \param[in]       eCallBk_type, specifies if called from pcdb thread or client thread

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after it receives the PCDB_SEARCH_STATUS_NOTIFY callback
    with sufficient results.
*/
XSTATUS PCDB_GetResultProgramIds ( _in_ const PCDB_SESSION_HANDLE session_handle,
                                   _in_ XULONG             retrivel_index,
                                   _in_out_ XULONG*        pNum_elems,
                                   _in_out_ XPROGRAM_ID*   pProgram_ids,
                                   _in_ PCDB_CALLBACK_TYPE eCallBk_type);
/*! @} */

/** @addtogroup search_operations */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_ExpandSearchResultsProgramIds
*
*******************************************************************************/
/*!
    \brief Used to receive all the program ids for a particular collapsed result.

    \param[in]        session_handle Handle to the session for which the result is needed.
    \param[in]        signup_id series for which the expand results are expected.
    \param[_in_]      retrivel_index, Index from which the result is requested.
    \param[_in_out_]  pNum_elems_rqd, pointer to the number of elements required from the PCDB.
                      The value will be modified if fewer results are found than requested.
    \param[_out_]     pNum_elems_available, returns the total number of results availabe 
    \param[_in_out_]  pProgram_ids Memory to store the program ids are allocated by the caller, will
                        be filled by PCDB and retured.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after it receives the PCDB_SEARCH_STATUS_NOTIFY callback
    with sufficient results.
*/
XSTATUS PCDB_ExpandSearchResultsProgramIds (
                                            _in_ const PCDB_SESSION_HANDLE session_handle,
                                            _in_ XULONG  signup_id,
                                            _in_ XULONG  retrivel_index,
                                            _in_out_ XULONG* pNum_elems_rqd,
                                            _out_ XULONG* pNum_elems_available,
                                            _in_out_ XPROGRAM_ID* pProgram_ids);
/*! @} */
/** @addtogroup Retrieve Results */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_StartRetriveResultForProgId
*
*******************************************************************************/
/*!
    \brief This function is used to inform PCDB that clients would start to fetch results for that
      particular program id.

    \param[in] session_handle Handle to the session for which result retrival is started.
    \param[in] program_id id for which result retrival is started.
    \param[in] eCallBk_type, specifies if called from pcdb thread or client thread

    \return XSTATUS_OK on successful execution.
    \return XSTATUS_INVALID_HANDLE wrong session handle.
    \return XSTATUS_PARAM_ERROR wrong program ID / DB not available.
    \return XSTATUS_PCDB_OUT_OF_MEMORY out of memory.
*/
XSTATUS PCDB_StartRetriveResultForProgId (
                                _in_ const PCDB_SESSION_HANDLE session_handle,
                                _in_ const XPROGRAM_ID         program_id,
                                _in_ PCDB_CALLBACK_TYPE        eCallBk_type);
/*! @} */

/** @addtogroup Retrieve Results */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_StopRetriveResultForProgId
*
*******************************************************************************/
/*!
    \brief This function is used to inform PCDB that clients have completed the result retrival for that
    particular program id.

    \param[in] session_handle Handle to the session for which result retrival is started.
    \param[in] program_id id for which result retrival is started.
    \param[in] eCallBk_type, specifies if called from pcdb thread or client thread

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.
*/

XSTATUS PCDB_StopRetriveResultForProgId (
                                _in_ const PCDB_SESSION_HANDLE session_handle,
                                _in_ const XPROGRAM_ID         program_id,
                                _in_ PCDB_CALLBACK_TYPE        eCallBk_type);
/*! @} */

/** @addtogroup Retrieve Results */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_GetPropData
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrive the data property of all the search results.

    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] prop_num Id Property to get.
    \param[in] programId Event for which the property is needed.
    \param[in] pData Data for the requested property
                The length field of the XDATA* parameter that is passed in by the caller is the available space for data as
                allocated by the caller and should not exceed the maximum length of the property.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/
XSTATUS PCDB_GetPropData (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ XPROGRAM_ID program_id,
                            _in_ PCDB_PROP prop_num,
                            _out_ XDATA *pData);
/*! @} */

/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_GetPropString
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrive the string property of all the search results.
           will support both system string and plain string

    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] prop_num Id Property to get.
    \param[in] programId Event for which the property is needed.
    \param[in_out] pStr String contained in the property, need to fill the "string type" in it while calling

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/
XSTATUS PCDB_GetPropString (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ XPROGRAM_ID program_id,
                            _in_ PCDB_PROP prop_num,
                            _in_out_ PCDB_STRING_DATA *pStr);
/*! @} */

/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_GetPropLong
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrive the long property of all the search results.

    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] prop_num Id Property to get.
    \param[in] programId Event for which the property is needed.
    \param[in] pVal The value of the given property.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/
PUBFUNC XSTATUS PCDB_GetPropLong (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ XPROGRAM_ID program_id,
                            _in_ PCDB_PROP prop_num,
                            _out_ XULONG *pVal );
/*! @} */

/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_GetPropShort
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrive the shiort property of all the search results.

    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] prop_num Id Property to get.
    \param[in] programId Event for which the property is needed.
    \param[in] pVal The value of the given property.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/
PUBFUNC XSTATUS PCDB_GetPropShort (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ XPROGRAM_ID program_id,
                            _in_ PCDB_PROP prop_num,
                            _out_ XUSHORT *pVal );
/*! @} */

/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_GetPropChar
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrive the char property of all the search results.

    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] prop_num Id Property to get.
    \param[in] programId Event for which the property is needed.
    \param[in] pVal The value of the given property.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/
PUBFUNC XSTATUS PCDB_GetPropChar (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ XPROGRAM_ID program_id,
                            _in_ PCDB_PROP prop_num,
                            _out_ XUCHAR *pVal );
/*! @} */

/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_GetPropBool
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrive the bool property of all the search results.

    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] prop_num Id Property to get.
    \param[in] programId Event for which the property is needed.
    \param[in] pVal The value of the given property.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/

XSTATUS PCDB_GetPropBool (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ XPROGRAM_ID program_id,
                            _in_ PCDB_PROP prop_num,
                            _out_ XBOOL *pVal );
/*! @} */

/*******************************************************************************
*
*  Function Name : PCDB_GetPropXI64
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrive the XI64 property of all the search results.

    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] prop_num Id Property to get.
    \param[in] programId Event for which the property is needed.
    \param[in] pVal The value of the given property.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/

XSTATUS PCDB_GetPropXI64 (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ XPROGRAM_ID program_id,
                            _in_ PCDB_PROP prop_num,
                            _out_ XI64 *pVal );
/*! @} */


/** @addtogroup search_operations */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_GetResultsAsync
*
*******************************************************************************/
/*!
    \brief This api is called by the plugin when search results are to be retrieved in an asynchronus manner.

    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] user_data the data to be passed when the callback function is called.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

*/

XSTATUS PCDB_GetResultsAsync ( _in_   const PCDB_SESSION_HANDLE session_handle,
	_in_ PCDB_CLIENT_USER_DATA user_data );
							                                                 

/*! @} */

/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_GetResultCount
*
*******************************************************************************/
/*!
    \brief This api is called by the clients when count of updated objects are to be retrieved.

    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] retrieve_count Structure specifying the data of retrieve count.
	\param[out] count gives the count of updated/transcoded objects.
	
    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

*/

XSTATUS PCDB_GetResultCount(_in_  const PCDB_SESSION_HANDLE session_handle,
                        	         _in_  PCDB_RETRIEVE_COUNT retrieve_count,
                                     _out_ XUSHORT* count);
/*! @} */

/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_GetResultList
*
*******************************************************************************/
/*!
    \brief This api is called by the clients when updates are to be retrieved.

    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] retrieve_result Structure specifying the data of retrieve result.
	\param[out] pObject_ids list of the updated/transcoded objects.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

*/
XSTATUS PCDB_GetResultList (_in_ const PCDB_SESSION_HANDLE session_handle,
                                   _in_ PCDB_RETRIEVE_RESULT retrieve_result,
                                   _out_ PCDB_RESULT_SYSTEM_DLIST*  pObject_ids);
/*! @} */

/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_GetResultList
*
*******************************************************************************/
/*!
    \brief This api is called by the clients to destroy the result list.

    \param[in] resultList list which should be destroyed.
	
    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

*/
PUBFUNC XSTATUS PCDB_ResultList_Free(PCDB_RESULT_SYSTEM_DLIST resultList);
/*! @} */

/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_StartRetrieveResultForContendId
*
*******************************************************************************/
/*!
    \brief This function is used to inform PCDB that clients would start to fetch results for that
      particular content id.

    \param[in] session_handle Handle to the session for which result retrival is started.
    \param[in] Query_data has the content id for which result retrival is started.Rest of the structure members need not be filled.
    

    \return XSTATUS_OK on successful execution.
    \return XSTATUS_INVALID_HANDLE wrong session handle.
    \return XSTATUS_PARAM_ERROR wrong program ID / series ID / content ID / DB not available.
    \return XSTATUS_PCDB_OUT_OF_MEMORY out of memory.
*/
XSTATUS PCDB_StartRetrieveResultForContentId (
                                _in_ const PCDB_SESSION_HANDLE session_handle,
                                _in_ const PCDB_QUERY_DATA*   Query_data);
/*! @} */

/** @addtogroup Retrieve Results */
/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_StopRetrieveResultForContentId
*
*******************************************************************************/
/*!
    
    \brief This function is used to inform PCDB that clients have completed the result retrival for that
    particular Content id.

    \param[in] session_handle Handle to the session for which result retrival is started.
    \param[in] Query_data has the content id for which result retrival is stopped.Rest of the structure members need not be filled.
    

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.
*/
XSTATUS PCDB_StopRetrieveResultForContentId (
                                _in_ const PCDB_SESSION_HANDLE session_handle,
                                _in_ const PCDB_QUERY_DATA*   Query_data);


/*! @} */

/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_GetPropLongEx
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrieve the XULONG 
           property (RMD/Generic)  of all the search results.
   
    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] If Query_Data->pcdb_query_type is E_PCDB_QUERY_DATA_TYPE_INDEX 
               the Index passed by this structure is retreieved for data Parsing.
               Passing Query_Data->pcdb_query_type of value E_PCDB_QUERY_DATA_TYPE_COUNT is not allowed.
               Query_Data->prop_num must be a valid XULONG property
               Query_Data->ref_type must have a proper Series Id or program id or content Id string
    \param[out] pVal The value of the given property.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/

PUBFUNC XSTATUS PCDB_GetPropLongEx (
                                _in_  const PCDB_SESSION_HANDLE session_handle,
                                _in_ PCDB_QUERY_DATA* Query_Data,
                                _in_out_ XULONG *pVal );
/*! @} */

/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_GetPropStringEx
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrieve the string property(RMD/generic)  of all the search results.

    \param[in] session_handle Handle to the session for which the result is needed.
    
    \param[in] If Query_Data.pcdb_query_type is E_PCDB_QUERY_DATA_TYPE_INDEX the Index passed by this structure is retreieved for data Parsing
               Passing Query_Data.pcdb_query_type of value E_PCDB_QUERY_DATA_COUNT is not allowed.
               Query_Data->prop_num must be a valid String property
               Query_Data->ref_type must have a proper Series Id or program id or content Id string
    \param[out] pStr The value of the given property.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/


PUBFUNC XSTATUS PCDB_GetPropStringEx (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ PCDB_QUERY_DATA* Query_Data,
                            _in_out_ PCDB_STRING_DATA *pStr);
/*! @} */

/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_GetPropShortEx
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrieve the XUSHORT property(RMD/generic)  of all the search results.
     The Count of number of items in the list properties are also accessed by this API.
    \param[in] session_handle Handle to the session for which the result is needed.
     \param[in] Query_Data If PCDB_SECONDARY_INFO.pcdb_query_type is E_PCDB_QUERY_DATA_TYPE_INDEX ,the union should pass the Index value 
        of into the data.If PCDB_SECONDARY_INFO.pcdb_query_type is  E_PCDB_QUERY_DATA_COUNT the count value for the property "prop_num"
        is retrieved.
                Query_Data->prop_num must be a valid XUSHORT property
                Query_Data->ref_type must have a proper Series Id or program id or content Id string
    \param[out] pVal The value of the given property.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/

PUBFUNC XSTATUS PCDB_GetPropShortEx (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ PCDB_QUERY_DATA* Query_Data,
                            _in_out_ XUSHORT *pVal);
/*! @} */

/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_GetPropBoolEx
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrieve the Boolean property(RMD/Generic)  of all the search results.

    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] If Query_Data.pcdb_query_type is E_PCDB_QUERY_DATA_TYPE_INDEX the Index passed by this structure is retreieved for data Parsing
               Passing Query_Data.pcdb_query_type of value E_PCDB_QUERY_DATA_COUNT is not allowed.
               Query_Data->prop_num must be a valid XULONG property
               Query_Data->ref_type must have a proper Series Id or program id or content Id string
    \param[out] pVal The value of the given property.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/

PUBFUNC XSTATUS PCDB_GetPropBoolEx (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ PCDB_QUERY_DATA* Query_Data,
                            _in_out_ XBOOL *pVal);
/*! @} */

/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_GetPropCharEx
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrieve the Character property(RMD/Generic)  of all the search results.

    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] If Query_Data.pcdb_query_type is E_PCDB_QUERY_DATA_TYPE_INDEX the Index passed by this structure is retreieved for data Parsing
               Passing Query_Data.pcdb_query_type of value E_PCDB_QUERY_DATA_COUNT is not allowed.Presently we do not have Booleans saved as a list
               Query_Data->prop_num must be a valid Boolean property
               Query_Data->ref_type must have a proper Series Id or program id or content Id string
    
    \param[out] pVal The value of the given property.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/

PUBFUNC XSTATUS PCDB_GetPropCharEx (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ PCDB_QUERY_DATA* Query_Data,
                            _in_out_ XUCHAR *pVal);

/*! @} */

/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_GetPropDataEx
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrieve the Data property(RMD/Generic)  of all the search results.

    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] If Query_Data.pcdb_query_type is E_PCDB_QUERY_DATA_TYPE_INDEX the Index passed by this structure is retreieved for data Parsing
               Passing Query_Data.pcdb_query_type of value E_PCDB_QUERY_DATA_COUNT is not allowed.
               Query_Data->prop_num must be a valid XDATA property
               Query_Data->ref_type must have a proper Series Id or program id or content Id string
    \param[out] pVal The value of the given property.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/

PUBFUNC XSTATUS PCDB_GetPropDataEx (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ PCDB_QUERY_DATA* Query_Data,
                            _in_out_ XDATA *pVal);
/*! @} */

/*! @{ */

/*******************************************************************************
*
*  Function Name : PCDB_GetPropXI64Ex
*
*******************************************************************************/
/*!
    \brief This api is called by clients when they need to retrive the XI64 property of all the search results.

    \param[in] session_handle Handle to the session for which the result is needed.
    \param[in] If Query_Data.pcdb_query_type is E_PCDB_QUERY_DATA_TYPE_INDEX the Index passed by this structure is retreieved for data Parsing
               Passing Query_Data.pcdb_query_type of value E_PCDB_QUERY_DATA_COUNT is not allowed.
               Query_Data->prop_num must be a valid XDATA property
               Query_Data->ref_type must have a proper Series Id or program id or content Id string
    \param[out] pVal The value of the given property.

    \return XSTATUS_OK on successful execution.
    \return other XSTATUS values if an error occured.

    This api should be called by clients after calling the api PCDB_StartRetriveResultForProgId for that particular
    program id.
*/

PUBFUNC XSTATUS PCDB_GetPropXI64Ex(_in_ const PCDB_SESSION_HANDLE session_handle,
                                  _in_ PCDB_QUERY_DATA *Query_Data,
                                  _out_ XI64 *pVal);

/*! @} */

#ifdef __cplusplus
}
#endif

#endif //_PCDBIF_H


