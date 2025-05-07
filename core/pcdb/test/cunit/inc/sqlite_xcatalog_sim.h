/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

#ifndef _sqlite_xcatalog_sim_h_
#define _sqlite_xcatalog_sim_h_
#define XTAG_LIST_MAX_NAME_SIZE 	64
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include "xtvtypes.h"

/* project include files */
#include "xtvser_common.h"
#include "x37_ctlg.h"
#include "xinfo.h"
#include "meta_def.h"
/*#include "pscca.h"*/
#include "xtvfsapi.h"
#include "ctlg.h"
#include "event.h"
#include "pcdb.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/** @brief _CTLG_ENTRY */
typedef struct _CTLG_ENTRY
{
	int prog_id; /*!< @brief E_XCATALOG_PROP_PROGRAM_ID*/
	XPROGHANDLE	prog_handle; /*!< @brief E_XCATALOG_PROP_PROGRAM_HANDLE*/
	int start_time; /*!< @brief E_XCATALOG_PROP_START_TIME*/
	int duration; /*!< @brief E_XCATALOG_PROP_DURATION*/
	int duration_extended; /*!< @brief E_XCATALOG_PROP_DURATION_EXTENDED*/
	XEVENT_STATUS event_status; /*!< @brief E_XCATALOG_PROP_EVENT_STATUS*/
	int record_state; /*!< @brief E_XCATALOG_PROP_RECORD_STATE*/
	int fg_dest_id; /*!< @brief E_XCATALOG_PROP_FG_DEST_ID*/
	int record_status; /*!< @brief E_XCATALOG_PROP_INTERNAL_RECORD_STATUS*/
	int planner_flags; /*!< @brief E_XCATALOG_PROP_PLANNER_FLAGS*/
	XBOOL temp; /*!< @brief E_XCATALOG_PROP_TEMP*/
	XBOOL playing; /*!< @brief E_XCATALOG_PROP_PLAYING*/
	XBOOL strategy_foreground; /*!< @brief E_XCATALOG_PROP_STRATEGY_FOREGROUND*/
	XBOOL strategy_remind; /*!< @brief E_XCATALOG_PROP_STRATEGY_REMIND*/
	XBOOL keep; /*!< @brief E_XCATALOG_PROP_KEEP*/
	XBOOL temp_background; /*!< @brief E_XCATALOG_PROP_IS_TEMP_BACKGROUND*/
	XBOOL strategy_recored; /*!< @brief E_XCATALOG_PROP_STRATEGY_RECORD*/
	XBOOL is_in_pvod_expiry; /*!< @brief E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW*/
	XBOOL disappeared; /*!< @brief E_XCATALOG_PROP_DISAPPEARED*/
	XBOOL is_deleted; /*!< @brief E_XCATALOG_PROP_IS_DELETED*/
	XBOOL copy; /*!< @brief E_XCATALOG_PROP_COPY*/
	XBOOL viewed; /*!< @brief E_XCATALOG_PROP_VIEWED*/
	XBOOL ippv; /*!< @brief E_XCATALOG_PROP_IPPV*/
	XBOOL oppv; /*!< @brief E_XCATALOG_PROP_OPPV*/
	XBOOL ca_viewed; /*!< @brief E_XCATALOG_PROP_CA_VIEWED*/
	XBOOL manual_record; /*!< @brief E_XCATALOG_PROP_MANUAL_RECORD*/
	XBOOL review_buffer; /*!< @brief E_XCATALOG_PROP_REVIEW_BUFFER*/
	XBOOL save_from_rb; /*!< @brief E_XCATALOG_PROP_SAVE_FROM_RB*/
	XBOOL strategy_series; /*!< @brief E_XCATALOG_PROP_STRATEGY_SERIES*/
	int rb_last_save_point; /*!< @brief E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT*/
	int record_time; /*!< @brief E_XCATALOG_PROP_RECORD_TIME*/
	int duration_real; /*!< @brief E_XCATALOG_PROP_DURATION_REAL*/
	int program_size_kb; /*!< @brief E_XCATALOG_PROP_PROGRAM_SIZE_KB*/
	int disk_quota_id; /*!< @brief E_XCATALOG_PROP_DISK_QUOTA_ID*/
	int logical_channel; /*!< @brief E_XCATALOG_PROP_LOGICAL_CHANNEL*/
	int booking_client_id; /*!< @brief E_XCATALOG_PROP_BOOKING_CLIENT_ID*/
	int booking_type; /*!< @brief E_XCATALOG_PROP_BOOKING_TYPE*/
	int xpush_priority; /*!< @brief E_XCATALOG_PROP_XPUSH_PRIORITY*/
	int remind_status; /*!< @brief E_XCATALOG_PROP_INTERNAL_REMIND_STATUS*/
	XLOCATOR *p_fg_dest_xlocator; /*!< @brief E_XCATALOG_PROP_FG_DEST_XLOCATOR {SIZECONST(1)}*/
	XLOCATOR_EVENT *p_locator_event; /*!< @brief E_XCATALOG_PROP_LOCATOR_EVENT {SIZECONST(1)}*/
	int remaining_prog_size; /*!< @brief E_XCATALOG_PROP_REMAINING_PROG_SIZE_KB*/
	XBOOL conflict_info_available; /*!< @brief E_XCATALOG_PROP_CONFLICT_INFO_AVAILABLE*/
	XBOOL schedule_info_available; /*!< @brief E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE*/
	XBOOL conflict_marked_deleted; /*!< @brief E_XCATALOG_PROP_CONFLICT_MARKED_DELETED*/
    int event_genre;            /*!< @brief E_XCATALOG_PROP_GENRE*/
    XBOOL isIpAsset;            /*!< @brief E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET*/
    int series_id;              /*!< @brief E_XCATALOG_PROP_SERIES_ID*/
    int parental_rating;        /*!< @brief E_XCATALOG_PROP_RATING*/
    int stream_def;             /*!< @brief E_XCATALOG_PROP_STREAM_DEFINITION_TYPE*/
    int prop_flags;             /*!< @brief E_XCATALOG_PROP_FLAGS*/
    /*allocated mem for the strings should be seprately freed*/
    XUCHAR* event_title;        /*!< @brief E_XCATALOG_PROP_EVENT_NAME */
    XUCHAR* event_synopsis;     /*!< @brief E_XCATALOG_PROP_EXT_EVENT_DESCR*/
} CTLG_ENTRY;


/** @brief _CTLG_PARTIAL_ENTRY */
typedef struct _CTLG_PARTIAL_ENTRY
{
    XUCHAR* event_title;            /*!< E_XCATALOG_PROP_EVENT_NAME */
    XUCHAR* event_synopsis;         /*!< E_XCATALOG_PROP_EXT_EVENT_DESCR*/
    XRECORD_BOOKING_STATUS	    record_booking_status;  
                                    /*!< E_XCATALOG_PROP_RECORD_BOOKING_STATUS*/
    XDOWNLOAD_BOOKING_STATUS    download_booking_status;    
                                    /*!< E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS*/
    XREMINDER_BOOKING_STATUS    reminder_booking_status;
                                    /*!< E_XCATALOG_PROP_REMINDER_BOOKING_STATUS*/
    
    XBOOL   isFailed;               /*!< E_XCATALOG_PROP_IS_FAILED*/
    XBOOL   isTrailer;              /*!< E_XCATALOG_PROP_IS_TRAILER*/    
    XBOOL   isHelpVid;              /*!< E_XCATALOG_PROP_HELP_VIDEO*/
    XBOOL   isMarketingVid;         /*!< E_XCATALOG_PROP_IS_MARKETING_VIDEO*/
    XCONTENT_STATUS content_status; /*!< E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS*/
    F_XBOOKING_TYPE booking_type;   /*!< E_XCATALOG_PROP_BOOKING_TYPE*/
    XBOOL   isRemind;               /*!< E_XCATALOG_PROP_STRATEGY_REMIND*/
    XBOOL   isRecord;               /*!< E_XCATALOG_PROP_STRATEGY_RECORD*/    
    XBOOL   isDownload;             /*!< E_XCATALOG_PROP_IS_DOWNLOAD_EVENT*/
    XBOOL   isIpAsset;              /*!< E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET*/
    XBOOL   isSoftwareDownload;     /*!< E_XCATALOG_PROP_STRATEGY_SOFTWARE_DOWNLOAD*/
    XBOOL   manual_record;          /*!< E_XCATALOG_PROP_MANUAL_RECORD*/
    XULONG  series_id;              /*!< E_XCATALOG_PROP_SERIES_ID*/
    XPROGRAM_ID	prog_id;            /*!< E_XCATALOG_PROP_PROGRAM_ID*/
    XULONG  logical_channel;        /*!< E_XCATALOG_PROP_LOGICAL_CHANNEL*/
    XULONG	fed;                    /*!< E_XCATALOG_PROP_FED*/
    XULONG  start_time;             /*!< E_XCATALOG_PROP_START_TIME*/
    XULONG  duration;               /*!< E_XCATALOG_PROP_DURATION*/
    XUCHAR  event_genre;            /*!< E_XCATALOG_PROP_GENRE*/
    XUSHORT parental_rating;        /*!< E_XCATALOG_PROP_RATING*/
    XUCHAR  stream_def;             /*!< E_XCATALOG_PROP_STREAM_DEFINITION_TYPE*/
    XBOOL   ippv;                   /*!< E_XCATALOG_PROP_IPPV*/
	XBOOL   oppv;                   /*!< E_XCATALOG_PROP_OPPV*/
    XBOOL       viewed;             /*!< E_XCATALOG_PROP_VIEWED*/
	XBOOL       bIsParentalLock;    /*!< E_XCATALOG_PROP_PARENTAL_LOCK*/
    XBOOL   bIsKeep;                /*!< E_PCDB_PROP_KEEP*/
    XBOOL       bIsUserShareable;   /*!< E_XCATALOG_PROP_IS_RECORDING_SHAREABLE*/
    XBOOL       bIsSystemShareable; /*!< E_XCATALOG_PROP_SYSTEM_SHAREABLE*/
	XPROGHANDLE prog_handle;        /*!< E_XCATALOG_PROP_PROGRAM_HANDLE*/	
	XBOOL       temp;               /*!< E_XCATALOG_PROP_TEMP*/	
	XULONG      signupHandleId;		/*!< E_XCATALOG_PROP_SIGNUP_HANDLE_ID*/
	XULONG      expirationTime;		/*!< E_XCATALOG_PROP_EXPIRATION_TIME*/
	XULONG		durationReal;		/*!< E_XCATALOG_PROP_DURATION_REAL*/
	XBOOL		isSFRB;				/*!< E_XCATALOG_PROP_SAVE_FROM_RB*/     
} CTLG_PARTIAL_ENTRY;

/** @brief _CTLG_TAG_PARTIAL_ENTRY */
typedef struct _CTLG_TAG_PARTIAL_ENTRY_
{
    XUCHAR* event_title;            /*!< E_XCATALOG_PROP_EVENT_NAME */
    XUCHAR* event_synopsis;         /*!< E_XCATALOG_PROP_EXT_EVENT_DESCR*/
    XRECORD_BOOKING_STATUS	    record_booking_status;  
                                    /*!< E_XCATALOG_PROP_RECORD_BOOKING_STATUS*/
    XDOWNLOAD_BOOKING_STATUS    download_booking_status;    
                                    /*!< E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS*/
    XREMINDER_BOOKING_STATUS    reminder_booking_status;
                                    /*!< E_XCATALOG_PROP_REMINDER_BOOKING_STATUS*/
    
    XBOOL   isFailed;               /*!< E_XCATALOG_PROP_IS_FAILED*/
    XBOOL   isTrailer;              /*!< E_XCATALOG_PROP_IS_TRAILER*/    
    XBOOL   isHelpVid;              /*!< E_XCATALOG_PROP_HELP_VIDEO*/
    XBOOL   isMarketingVid;         /*!< E_XCATALOG_PROP_IS_MARKETING_VIDEO*/
    XCONTENT_STATUS content_status; /*!< E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS*/
    F_XBOOKING_TYPE booking_type;   /*!< E_XCATALOG_PROP_BOOKING_TYPE*/
    XBOOL   isRemind;               /*!< E_XCATALOG_PROP_STRATEGY_REMIND*/
    XBOOL   isRecord;               /*!< E_XCATALOG_PROP_STRATEGY_RECORD*/    
    XBOOL   isDownload;             /*!< E_XCATALOG_PROP_IS_DOWNLOAD_EVENT*/
    XBOOL   isIpAsset;              /*!< E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET*/
    XBOOL   isSoftwareDownload;     /*!< E_XCATALOG_PROP_STRATEGY_SOFTWARE_DOWNLOAD*/
    XBOOL   manual_record;          /*!< E_XCATALOG_PROP_MANUAL_RECORD*/
    XULONG  series_id;              /*!< E_XCATALOG_PROP_SERIES_ID*/
    XPROGRAM_ID	prog_id;            /*!< E_XCATALOG_PROP_PROGRAM_ID*/
    XULONG  logical_channel;        /*!< E_XCATALOG_PROP_LOGICAL_CHANNEL*/
    XULONG	fed;                    /*!< E_XCATALOG_PROP_FED*/
    XULONG  start_time;             /*!< E_XCATALOG_PROP_START_TIME*/
    XULONG  duration;               /*!< E_XCATALOG_PROP_DURATION*/
    XUCHAR  event_genre;            /*!< E_XCATALOG_PROP_GENRE*/
    XUSHORT parental_rating;        /*!< E_XCATALOG_PROP_RATING*/
    XUCHAR  stream_def;             /*!< E_XCATALOG_PROP_STREAM_DEFINITION_TYPE*/
    XBOOL   ippv;                   /*!< E_XCATALOG_PROP_IPPV*/
	XBOOL   oppv;                   /*!< E_XCATALOG_PROP_OPPV*/
    XBOOL       viewed;             /*!< E_XCATALOG_PROP_VIEWED*/
	XBOOL       bIsParentalLock;    /*!< E_XCATALOG_PROP_PARENTAL_LOCK*/
    XBOOL   bIsKeep;                /*!< E_PCDB_PROP_KEEP*/
    XBOOL       bIsUserShareable;   /*!< E_XCATALOG_PROP_IS_RECORDING_SHAREABLE*/
    XBOOL       bIsSystemShareable; /*!< E_XCATALOG_PROP_SYSTEM_SHAREABLE*/
	XPROGHANDLE prog_handle;        /*!< E_XCATALOG_PROP_PROGRAM_HANDLE*/	
	XBOOL       temp;               /*!< E_XCATALOG_PROP_TEMP*/	
	XULONG      signupHandleId;		/*!< E_XCATALOG_PROP_SIGNUP_HANDLE_ID*/
	XULONG      expirationTime;		/*!< E_XCATALOG_PROP_EXPIRATION_TIME*/
	XULONG		durationReal;		/*!< E_XCATALOG_PROP_DURATION_REAL*/
	XBOOL		isSFRB;				/*!< E_XCATALOG_PROP_SAVE_FROM_RB*/   
	XULONG		tag_lb;				/*!< E_XCATALOG_PROP_TAG_INFO (XI64 leftmost 32 bits)*/
	XULONG		tag_ub;				/*!< E_XCATALOG_PROP_TAG_INFO (XI64 rightmost 32 bits)*/
}CTLG_TAG_PARTIAL_ENTRY;

/** @brief _CTLG_PARTIAL_ENTRY */
typedef struct _CTLG_UPDATE_ENTRY
{
    XUCHAR* event_title;            /*!< E_XCATALOG_PROP_EVENT_NAME */
    XUCHAR* event_synopsis;         /*!< E_XCATALOG_PROP_EXT_EVENT_DESCR*/
    XULONG  series_id;              /*!< E_XCATALOG_PROP_SERIES_ID*/
    XULONG  logical_channel;        /*!< E_XCATALOG_PROP_LOGICAL_CHANNEL*/
    XULONG	fed;                    /*!< E_XCATALOG_PROP_FED*/
    XULONG  start_time;             /*!< E_XCATALOG_PROP_START_TIME*/
    XUCHAR  event_genre;            /*!< E_XCATALOG_PROP_GENRE*/
    XUSHORT parental_rating;        /*!< E_XCATALOG_PROP_RATING*/
    XUCHAR  stream_def;             /*!< E_XCATALOG_PROP_STREAM_DEFINITION_TYPE*/
    XBOOL   ippv;                   /*!< E_XCATALOG_PROP_IPPV*/
	XBOOL   oppv;                   /*!< E_XCATALOG_PROP_OPPV*/
    XBOOL   manual_record;          /*!< E_XCATALOG_PROP_MANUAL_RECORD*/
    int     booking_type;           /*!< E_XCATALOG_PROP_BOOKING_TYPE*/
    XBOOL   isIpAsset;              /*!< E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET*/
    XULONG  event_status;           /*!< E_XCATALOG_PROP_EVENT_STATUS*/
    XULONG  download_booking_status;/*!< E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS*/
    XULONG	record_booking_status;  /*!< E_XCATALOG_PROP_RECORD_BOOKING_STATUS*/
    XULONG	rem_booking_status;     /*!< E_XCATALOG_PROP_REMINDER_BOOKING_STATUS*/
    
    XBOOL       viewed;             /*!< E_XCATALOG_PROP_VIEWED*/
	XBOOL       bIsParentalLock;    /*!< E_XCATALOG_PROP_PARENTAL_LOCK*/
    XBOOL       bIsUserShareable;   /*!< E_XCATALOG_PROP_IS_RECORDING_SHAREABLE*/
    XBOOL       bIsSystemShareable; /*!< E_XCATALOG_PROP_SYSTEM_SHAREABLE*/
    XBOOL       bIsStrategy_record; /*!< E_XCATALOG_PROP_STRETEGY_RECORD */
    XBOOL       bIsStrategy_remind; /*!< E_XCATALOG_PROP_STRETEGY_REMIND */
    XPROGRAM_ID	prog_id;            /*!< E_XCATALOG_PROP_PROGRAM_ID*/
	XPROGHANDLE prog_handle;        /*!< E_XCATALOG_PROP_PROGRAM_HANDLE*/	
	XULONG      duration;           /*!< E_XCATALOG_PROP_DURATION*/
	XUCHAR      record_state;       /*!< E_XCATALOG_PROP_RECORD_STATE*/
	XBOOL       temp;               /*!< E_XCATALOG_PROP_TEMP*/	
   
} CTLG_UPDATE_ENTRY;

/** @brief _CTLG_RECORDING_ENTRY */
typedef struct _CTLG_RECORDING_ENTRY
{
	XPROGRAM_ID	prog_id;
	XPROGHANDLE prog_handle; /*!< @brief E_XCATALOG_PROP_PROGRAM_HANDLE*/
	XULONG start_time; /*!< @brief E_XCATALOG_PROP_START_TIME*/
	XULONG duration; /*!< @brief E_XCATALOG_PROP_DURATION*/
	XUCHAR record_state; /*!< @brief E_XCATALOG_PROP_RECORD_STATE*/
	XBOOL  temp; /*!< @brief E_XCATALOG_PROP_TEMP*/	
	int	    channel_id;
} CTLG_RECORDING_ENTRY;

/** @brief _CDL_PARTIAL_ENTRY */
typedef struct _CDL_PARTIAL_ENTRY
{
	XPROGRAM_ID prog_id; /*!< @brief E_XCATALOG_PROP_PROGRAM_ID*/
	XPROGHANDLE prog_handle; /*!< @brief E_XCATALOG_PROP_PROGRAM_HANDLE*/
	XULONG		size;
	XBOOL		is_temp;

} CDL_PARTIAL_ENTRY;

typedef struct _CTLG_RMD_PARTIAL_ENTRY
{

	XPROGRAM_ID	prog_id;
	XPROGHANDLE prog_handle; /*!< @brief E_XCATALOG_PROP_PROGRAM_HANDLE*/
    XULONG      episode_number;
    XULONG      star_rating;
    XULONG      season_number;
    XULONG      audio_format;
    XULONG      aspect_ratio;
    XULONG      year_of_release;
    XUCHAR      country_of_release[PCDB_RMD_COUNTRY_RELEASE_LEN];
    XUCHAR      market_message[PCDB_RMD_MARKET_MSG_MAX_LEN];
    PCDB_RMD_PROG_INFO rmd_info;
} CTLG_RMD_PARTIAL_ENTRY;



/** @brief _CTLG_PARTIAL_TRANSCODE_ENTRY */
typedef struct _CTLG_PARTIAL_TRANSCODE_ENTRY
{
    XUCHAR* event_title;            /*!< E_XCATALOG_PROP_EVENT_NAME */
    XUCHAR* event_synopsis;         /*!< E_XCATALOG_PROP_EXT_EVENT_DESCR*/
    XRECORD_BOOKING_STATUS	    record_booking_status;  
                                    /*!< E_XCATALOG_PROP_RECORD_BOOKING_STATUS*/
    XDOWNLOAD_BOOKING_STATUS    download_booking_status;    
                                    /*!< E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS*/
    XREMINDER_BOOKING_STATUS    reminder_booking_status;
                                    /*!< E_XCATALOG_PROP_REMINDER_BOOKING_STATUS*/
    
    XBOOL   isFailed;               /*!< E_XCATALOG_PROP_IS_FAILED*/
    XBOOL   isTrailer;              /*!< E_XCATALOG_PROP_IS_TRAILER*/    
    XBOOL   isHelpVid;              /*!< E_XCATALOG_PROP_HELP_VIDEO*/
    XBOOL   isMarketingVid;         /*!< E_XCATALOG_PROP_IS_MARKETING_VIDEO*/
    XCONTENT_STATUS content_status; /*!< E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS*/
    F_XBOOKING_TYPE booking_type;   /*!< E_XCATALOG_PROP_BOOKING_TYPE*/
    XBOOL   isRemind;               /*!< E_XCATALOG_PROP_STRATEGY_REMIND*/
    XBOOL   isRecord;               /*!< E_XCATALOG_PROP_STRATEGY_RECORD*/    
    XBOOL   isDownload;             /*!< E_XCATALOG_PROP_IS_DOWNLOAD_EVENT*/
    XBOOL   isIpAsset;              /*!< E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET*/
    XBOOL   isSoftwareDownload;     /*!< E_XCATALOG_PROP_STRATEGY_SOFTWARE_DOWNLOAD*/
    XBOOL   manual_record;          /*!< E_XCATALOG_PROP_MANUAL_RECORD*/
    XULONG  series_id;              /*!< E_XCATALOG_PROP_SERIES_ID*/
    XPROGRAM_ID	prog_id;            /*!< E_XCATALOG_PROP_PROGRAM_ID*/
    XULONG  logical_channel;        /*!< E_XCATALOG_PROP_LOGICAL_CHANNEL*/
    XULONG	fed;                    /*!< E_XCATALOG_PROP_FED*/
    XULONG  start_time;             /*!< E_XCATALOG_PROP_START_TIME*/
    XULONG  duration;               /*!< E_XCATALOG_PROP_DURATION*/
    XUCHAR  event_genre;            /*!< E_XCATALOG_PROP_GENRE*/
    XUSHORT parental_rating;        /*!< E_XCATALOG_PROP_RATING*/
    XUCHAR  stream_def;             /*!< E_XCATALOG_PROP_STREAM_DEFINITION_TYPE*/
    XBOOL   ippv;                   /*!< E_XCATALOG_PROP_IPPV*/
	XBOOL   oppv;                   /*!< E_XCATALOG_PROP_OPPV*/
    XBOOL       viewed;             /*!< E_XCATALOG_PROP_VIEWED*/
	XBOOL       bIsParentalLock;    /*!< E_XCATALOG_PROP_PARENTAL_LOCK*/
    XBOOL   bIsKeep;                /*!< E_PCDB_PROP_KEEP*/
    XBOOL       bIsUserShareable;   /*!< E_XCATALOG_PROP_IS_RECORDING_SHAREABLE*/
    XBOOL       bIsSystemShareable; /*!< E_XCATALOG_PROP_SYSTEM_SHAREABLE*/
	XPROGHANDLE prog_handle;        /*!< E_XCATALOG_PROP_PROGRAM_HANDLE*/	
	XBOOL       temp;               /*!< E_XCATALOG_PROP_TEMP*/	
	XULONG      signupHandleId;		/*!< E_XCATALOG_PROP_SIGNUP_HANDLE_ID*/
	XULONG      expirationTime;		/*!< E_XCATALOG_PROP_EXPIRATION_TIME*/
	XULONG		durationReal;		/*!< E_XCATALOG_PROP_DURATION_REAL*/
	XBOOL		isSFRB;				/*!< E_XCATALOG_PROP_SAVE_FROM_RB*/     
	PCDB_TRANSCODE_BOOKING_STATUS tbkStat; /*!< E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS*/
	XULONG		tCompTime;			/*!< E_XCATALOG_PROP_TRANSFORM_COMPLETION_TIME*/
	XULONG		tResOrder;			/*!< E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER*/
	XULONG		srcpId;				/*!< E_XCATALOG_PROP_SOURCE_PROG_ID*/
	XULONG		tBookingTime;		/*!< E_XCATALOG_PROP_BOOKING_TIME*/
	XBOOL		isStreamable;		/*!< E_XCATALOG_PROP_IS_STREAMABLE*/
	XBOOL		isSideloable;		/*!< E_XCATALOG_PROP_IS_SIDELOADABLE*/
	XULONG		trLsPos;			/*!< E_XCATALOG_PROP_MSP_LIST_POSITION*/
} CTLG_PARTIAL_TRANSCODE_ENTRY;



typedef struct _CTLG_RECORDED_ENTRY
{
	XPROGRAM_ID	prog_id; /*!< @brief E_XCATALOG_PROP_PROGRAM_ID*/
	XPROGHANDLE prog_handle; /*!< @brief E_XCATALOG_PROP_PROGRAM_HANDLE*/
	XULONG	program_size; /*!< @brief E_XCATALOG_PROP_PROGRAM_SIZE*/
} CTLG_RECORDED_ENTRY;


typedef struct _CTLG_TAG_ENTRY
{
	XULONG tag_handle;
	XUCHAR tag_name[XTAG_LIST_MAX_NAME_SIZE];
}CTLG_TAG_ENTRY;

/* 
  Callback that catalog's client (usually XQUOTA-simulator) has to supply in order to be 
  notified on space that should be freed/reserved, based on relevant properties update.
*/
typedef XSTATUS (*QUOTA_FREE_SPACE_CALLBACK) (
								_in_	XULONG		quotaId,
								_in_	XULONG		quotaPart,
								_in_	XULONG		sizeInKB);

typedef XSTATUS (*QUOTA_RESERVE_SPACE_CALLBACK) (
								_in_	XULONG		quotaId,
								_in_	XULONG		quotaPart,
								_in_	XULONG		sizeInKB);


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/**
  @brief Insert an entry into the catalog 
  @param[in, out] pEntry
  @return XSTATUS 
*/
PUBFUNC XSTATUS SQLITE_XCATALOG_SIM_SetEntry(_in_ CTLG_ENTRY *pEntry);

/**
  @brief Insert an entry into the catalog all rest of the fields are hard coded.
  @param[in, out] pEntry
  @return XSTATUS 
*/
PUBFUNC XSTATUS SQLITE_XCATALOG_SIM_SetPvodEntry(CTLG_PARTIAL_ENTRY *pEntry);

/**
  @brief Insert an entry into the catalog all rest of the fields are hard coded.
  @param[in, out] pEntry
  @return XSTATUS 
*/
PUBFUNC XSTATUS SQLITE_XCATALOG_SIM_SetData (_in_ int prog_handle,
									_in_ XCATALOG_PROP prop_num,
									_in_ XDATA *pData /* data to set */);

/**
  @brief Insert an entry into the catalog all rest of the fields are hard coded.
  @param[in, out] pEntry
  @return XSTATUS 
*/
PUBFUNC XSTATUS SQLITE_XCATALOG_SIM_SetPartialEntry(CTLG_PARTIAL_ENTRY *pEntry);

/**
  @brief Insert an entry into the catalog all rest of the fields are hard coded.
  @param[in, out] pEntry
  @return XSTATUS 
*/
PUBFUNC XSTATUS SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(CTLG_PARTIAL_ENTRY *pEntry);

/**
  @brief Insert an entry into the catalog all rest of the fields are hard coded.
  @param[in, out] pEntry
  @return XSTATUS 
*/


PUBFUNC XSTATUS SQLITE_XCATALOG_SIM_SetPartialTranscodeRecordEntry(CTLG_PARTIAL_TRANSCODE_ENTRY *pEntry);

/**
  @brief Insert an entry into the catalog all rest of the fields are hard coded.
  @param[in, out] pEntry
  @return XSTATUS 
*/
PUBFUNC XSTATUS SQLITE_XCATALOG_SIM_SetRMDPartialRecordedEntry(CTLG_RMD_PARTIAL_ENTRY *pEntry);

/**
  @brief Insert an entry into the catalog all rest of the fields are hard coded.
  @param[in, out] pEntry
  @return XSTATUS 
*/
PUBFUNC XSTATUS SQLITE_XCATALOG_SIM_UpdateEntry(CTLG_UPDATE_ENTRY *pEntry);

/**
  @brief Insert an entry into the catalog all rest of the fields are hard coded.
  @param[in, out] pEntry
  @return XSTATUS 
*/
PUBFUNC XSTATUS SQLITE_XCATALOG_SIM_SetRecordingEntry(CTLG_RECORDING_ENTRY *pEntry);
/**
  @brief Insert an entry into the catalog all rest of the fields are hard coded.
  @param[in, out] pEntry
  @return XSTATUS 
*/
PUBFUNC XSTATUS SQLITE_XCATALOG_SIM_SetCDLEntry(CDL_PARTIAL_ENTRY *pEntry);


/**
  @brief Remove an entry from the catalog 
  @param[in] prog_id
  @return XSTATUS 
*/
PUBFUNC XSTATUS SQLITE_XCATALOG_SIM_RemoveEntry(_in_ int prog_id);

/**
  @brief Set number property in teh catalog 
  @param[in] prog_handle
  @param[in] prop_num
  @param[in] val
  @return XSTATUS 
*/
PUBFUNC XSTATUS SQLITE_XCATALOG_SIM_SetPropNumber (
			_in_  XPROGHANDLE prog_handle,
			_in_  XCATALOG_PROP prop_num,
   			_in_  XULONG          val);

/**
  @brief Set number property in the catalog 
  @param[in] id
  @param[out] pProg_handle

  @return XSTATUS 
*/

PUBFUNC XSTATUS SQLITE_XCATALOG_SIM_FindById (
                                   _out_ XPROGHANDLE *pProg_handle,
                                   _in_  XPROGRAM_ID    id);


/**
  @brief Get the catalog-handle of the current opened catalog
  @param[out] pCat_handle

  @return XSTATUS 
*/
PUBFUNC XSTATUS SQLITE_XCATALOG_SIM_GetOpenedCatalogHandle(
									_out_ XCATHANDLE *pCat_handle);

/**
  @brief init some globals variables with default values
*/
PUBFUNC void SQLITE_XCATALOG_SIM_Init(void);


/**
  @brief Set callbacks for getting quota's notifications 
  regarding freed/reserved speace. 
  @param[in] free_callback
  @param[in] reserve_callback

  @return XSTATUS 
*/
PUBFUNC	XSTATUS SQLITE_XCATALOG_SIM_RegisterQuotaNfyCallback(
					_in_	QUOTA_FREE_SPACE_CALLBACK		free_callback,
					_in_	QUOTA_RESERVE_SPACE_CALLBACK	reserve_callback);

PUBFUNC XSTATUS XCATALOG_Test_Stub_ReOpen (_in_out_ XCATHANDLE 	 *pCat_handle,
					                       _in_     const XUCHAR *cat_name);

#endif /*_sqlite_xcatalog_sim_h_*/

