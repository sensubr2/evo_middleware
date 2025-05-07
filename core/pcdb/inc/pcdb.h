/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Compact Database
*  Task/Module Name    : PCDB
*  File Name           :
*  Author              : Jithendra 
*  Creation Date       :
*
*  Description         : Internal Interface exposed by PCDB
*
******************************************************************************/
#ifndef _PCDB_H_
#define _PCDB_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"

#ifdef PCDB_DIRECT_DEBUG
#include "pcdb_direct_debug.h"
#endif

#include "xporting.h"
#include "xtvfsapi.h"
#include "xtvser_common.h"
#include "tv_core.h"
#include "xtv1_037.h"
#include "alarm.h"
#include "xtvtypes.h"
#include "pcdbif.h"
#include "xsignup.h"
#include "pcdbif_rmd.h"

#include "pcdbif_live.h"
#include "pcdbif_pvr.h"
#include "pcdbif_ext.h"
#include "pcdb_config.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define PCDB_XERR_JMP(expression) \
    do { \
	if (!(expression)) { \
	    goto __XDEBUG_EXIT_LABEL; \
	} \
    } while(0)

#define PCDB_SET_JMP(stat,err) \
    do { \
        stat = (err); \
	    goto __XDEBUG_EXIT_LABEL; \
    } while(0)

#define PCDB_MILLISECS_PER_SEC   (1000)
    
    
#define PCDB_IS_IN_MIN_UPDATE_DELAY \
                    (((X_NDS_OS_Get_Time_In_Ticks() - lastupdatetimeinticks) \
                    * (PCDB_MILLISECS_PER_SEC/X_NDS_OS_Time_Tick_Per_Sec())) \
                    < PCDB_MIN_UPDATE_DELAY_IN_MS)


/*#define PCDB_SEARCH_TEST*/
#define PCDB_ILLEGAL_TASK_HANDLE               (0)
#define PCDB_DB_OPEN                                    (0x00000001)
#define PCDB_INSERT_STMT                                (0x00000002)
#define PCDB_SELECT_STMT                                (0x00000004)
#define PCDB_DELETE_USING_PROG_ID_STMT                  (0x00000008)
#define PCDB_SET_DB_ELEMENT_STATE(db_state, element)    (db_state ^= element)
#define PCDB_DB_STMT_LEN								(256)
#define PCDB_DB_UPDATE_STMT_LEN							(512)
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
/* Size of the string that holds the search table (per session)name */
#define SEARCH_TABLE_NAME_SIZE                          (50)
#endif
//#define PCDB_TIMER_ID_ILLEGAL                           (0xFF)
//#define PCDB_MAX_UPDATE_QUERY_LENGTH                    (100)
//#define PCDB_QUERY_INTERLEAVE_TIMER_VALUE               (200)

#define PCDB_LEN_128                      (128)

#define PCDB_INVALID_VALUE                (-1)
#define PCDB_INVALID_CHAR                 ((XUCHAR)(-1))
#define PCDB_INVALID_SHORT                ((XUSHORT)(-1))
#define PCDB_INVALID_LONG                 ((XULONG)(-1))
#define PCDB_INVALID_MASK                 (0)

#ifdef XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE

    #ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
        #define PCDB_MAX_CATALOG_RECORDS          (XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE * 2) /* Max Catalog recordings + Max Catalog transcoded entries. */
    #else
        #define PCDB_MAX_CATALOG_RECORDS          (XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE)
    #endif

#else  /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
#define PCDB_MAX_CATALOG_RECORDS          (2000) /* 1000 recordings + 1000 transcoded entries. 
                                                                                This has to change if the no of entries in catalog increases */
#else
#define PCDB_MAX_CATALOG_RECORDS          (1000) /* 1000 recordings. */
#endif

#endif /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */

#define PCDB_PROGHANDLE_ILLEGAL           (0xFFFF)

#ifdef SUPPORT_EXTENDED_EVENT_INFO
#define PCDB_MAX_STRING_LEN               (PCDB_EXT_INFO_STR_LEN)
#else 
#define PCDB_MAX_STRING_LEN               (PCDB_MAX_CONTENT_SRC_URL_LENGTH)
#endif

/* Pcdb booking type */
#define PCDB_BOOKING_TYPE_UNDEF           (0x00)
#define PCDB_BOOKING_TYPE_PDL             (0x01)
#define PCDB_BOOKING_TYPE_PUSH            (0x02)
#define PCDB_BOOKING_TYPE_REC             (0x04)

//#define PCDB_MAX_OFFLINE_CACHE_SESSIONS   (3)

/*mask bits for gsrs (genre,sub_genre,rating,stream definition)*/
#define PCDB_GENRE_MASK                   (0xF0000000)
#define PCDB_SUB_GENRE_MASK               (0x0F000000)
#define PCDB_RATING_MASK                  (0x00FFFF00)
#define PCDB_PROP_FLAGS_MASK              (0x000000FF)


#define PCDB_NIBBLE_MASK                  (0x0000000F)
#define PCDB_UPPER_NIBBLE_MASK			  (0x000000F0)
#define PCDB_BYTE_MASK                    (0x000000FF)
#define PCDB_SHORT_MASK                   (0x0000FFFF)
#define PCDB_USHORT_BYTE1_MASK            (0xFF00)
#define PCDB_USHORT_BYTE0_MASK            (0x00FF)

#define PCDB_B_TYPE_VAL(x)                (1 << (x-1))
#define PCDB_SET_BIT_REMIND				  PCDB_B_TYPE_VAL(PCDB_BOOK_TYPE_REMINDER)
#define PCDB_SET_BIT_RECORD				  PCDB_B_TYPE_VAL(PCDB_BOOK_TYPE_RECORDING)
#define PCDB_SET_BIT_SW_DOWNLOAD		  PCDB_B_TYPE_VAL(PCDB_BOOK_TYPE_SW_DOWNLOAD)
#define PCDB_SET_BIT_DOWNLOAD			  PCDB_B_TYPE_VAL(PCDB_BOOK_TYPE_DOWNLOAD)
#define PCDB_SET_BIT_RB_ONLY			  PCDB_B_TYPE_VAL(PCDB_BOOK_TYPE_RB_ONLY)
#define PCDB_SET_BIT_PRIME                PCDB_B_TYPE_VAL(PCDB_BOOK_TYPE_PRIME)
#define PCDB_SET_BIT_REM_N_REC			  (PCDB_SET_BIT_REMIND | PCDB_SET_BIT_RECORD)
#define PCDB_SET_BIT_REM_N_RB             (PCDB_SET_BIT_REMIND | PCDB_SET_BIT_RB_ONLY)
#define PCDB_SET_BIT_REM_N_PRIME          (PCDB_SET_BIT_REMIND | PCDB_SET_BIT_PRIME)
#define PCDB_SET_BIT_REC_N_PRIME          (PCDB_SET_BIT_RECORD | PCDB_SET_BIT_PRIME)

/*shift bits for gsrs for inserting into sqlite table */
#define PCDB_GENRE_INSERT_SHIFT_BITS      (24) /*while inserting, Genre/SubGenre inserted together*/
#define PCDB_GENRE_SHIFT_BITS             (28)
#define PCDB_SUB_GENRE_SHIFT_BITS         (24)
#define PCDB_RATING_SHIFT_BITS            (8)
#define PCDB_PROPFLAGS_SHIFT_BITS         (0)

#define PCDB_MAX_EXT_EVENT_DESC              (1)  
#define PCDB_MAX_BOOKING_DEVICE_SIZE         (32)

#ifdef XTVSER_CHAR_SET_UNICODE
#define PCDB_MAX_CHANNEL_NAME_LENGTH         (61)
#else
#define PCDB_MAX_CHANNEL_NAME_LENGTH         (30)
#endif

#define PCDB_MAX_SCHEMA_NAME_LEN             (30)


/*mask bits for exracting genre/subgenre information from catalog */
#define PCDB_XCAT_GENRE_MASK_BITS	         (0x00F0)
#define PCDB_XCAT_SUB_GENRE_MASK_BITS        (0x000F)	
#define PCDB_XCAT_GENRE_SHIFT                (4) /*shift bits for exracting 
													genre information from catalog */

/*Whether the event is set for linking (using the series mechanism) */
#define PCDB_SEC_PROP_SERIES_STRATEGY_FLAG      (0x01)

/*Whether the program was added by the EIT link mechanism*/
#define PCDB_SEC_PROP_IS_LINKED_FLAG            (0x02)

#define PCDB_SEC_PROP_PDL_PLAYABLE_FLAG         (0x04)
/*Whether a reminder is set for the event*/
#define PCDB_SEC_PROP_REM_SET_FLAG              (0x08)

/*Whether purchase packets are valid*/
#define PCDB_SEC_PROP_PURCHASE_PACK_VALID_FLAG  (0x10)        /* MRDVR prop*/

/*Whether fully viewed*/
#define PCDB_SEC_PROP_FULLY_VIEWED_FLAG         (0x20)

/*Whether event is playing*/
#define PCDB_SEC_PROP_IS_PLAYING_FLAG           (0x40)

/*Whether HeadEnd Purchase Valid*/
#define PCDB_SEC_PROP_HEP_VALID_FLAG            (0x80)        /* MRDVR prop*/



#define PCDB_PBAG_STREAM_DEF_MASK (PCDB_SEARCH_PROP_FLAG_SD_EVENT \
                                   | PCDB_SEARCH_PROP_FLAG_HD_EVENT \
                                   | PCDB_SEARCH_PROP_FLAG_3D_EVENT \
                                   | PCDB_SEARCH_PROP_FLAG_UHD_4K_EVENT \
                                   | PCDB_SEARCH_PROP_FLAG_UHD_HDR10_EVENT \
                                   | PCDB_SEARCH_PROP_FLAG_UHD_HDR10_PLUS_EVENT \
                                   | PCDB_SEARCH_PROP_FLAG_UHD_HLG_EVENT)

#define PCDB_PBAG_PPV_STAT_FLAGS_MASK (PCDB_SEARCH_PROP_FLAG_IPPV \
                                       | PCDB_SEARCH_PROP_FLAG_OPPV  )

#define PCDB_PBAG_EVENT_TYPE_MASK (PCDB_SEARCH_PROP_FLAG_PUSH      |  \
                                   PCDB_SEARCH_PROP_FLAG_PDL       |  \
                                   PCDB_SEARCH_PROP_FLAG_MAN_RECORD|  \
                                   PCDB_SEARCH_PROP_FLAG_EPG_RECORD|  \
                                   PCDB_SEARCH_PROP_FLAG_SER_RECORD|  \
                                   PCDB_SEARCH_PROP_FLAG_REMINDER   )


#define PCDB_PBAG_EVENT_STATE_FLAG_MASK (PCDB_SEARCH_PROP_STATE_BOOKED| \
                                    PCDB_SEARCH_PROP_STATE_RECORDING  | \
                                    PCDB_SEARCH_PROP_STATE_RECORDED   | \
                                    PCDB_SEARCH_PROP_STATE_TO_DOWNLOAD| \
                                    PCDB_SEARCH_PROP_STATE_DOWNLOADING| \
                                    PCDB_SEARCH_PROP_STATE_DOWNLOADED | \
                                    PCDB_SEARCH_PROP_STATE_PARTIAL    | \
                                    PCDB_SEARCH_PROP_STATE_FAILED       ) 

#define PCDB_GROUP_TYPE_VOD_SERIES  ((int)PCDB_GROUP_TYPE_LAST - 1)

#define PCDB_DEFAULT_VALUE         (0) 

/*convert to lower case macro*/
#define PCDB_LOWER_CASE(x,y) 	if((65 <= x) && (x<= 90)) y= x+32; else y = x;

typedef enum _PCDB_SERIES_GROUP_
{
    PCDB_SERIES_GROUP_UNDEF  =   0,
    PCDB_SERIES_GROUP_VALID,
    PCDB_SERIES_GROUP_INVALID,
    PCDB_SERIES_GROUP_LAST
} PCDB_SERIES_GROUP;

typedef enum _PCDB_SIGNUP_GROUP_
{
    PCDB_SIGNUP_GROUP_UNDEF  =   0,
    PCDB_SIGNUP_GROUP_VALID,
    PCDB_SIGNUP_GROUP_INVALID,
    PCDB_SIGNUP_GROUP_LAST
} PCDB_SIGNUP_GROUP;

#if (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE)	|| \
    defined(PCDB_DIRECT_DEBUG)	
#define PCDB_DEBUG_ENABLE
#endif

typedef struct _pcdb_program_id_queue_
{
    XPROGRAM_ID elem_arr[PCDB_MAX_CATALOG_RECORDS];
    XSHORT      first_elem_index;
    XUSHORT     num_elems;
} PCDB_PROGRAM_ID_QUEUE;

/* Enumerations to map the fields stored in catalog table */
/*the position of ename and XLOCATOR should not be changed in any tables.
 it is assumed that both tables have same indices for both these fields*/
typedef enum _pcdb_ctlg_table_fields_
{
    PCDB_CTLG_TABLE_ROWID  = 0,
    PCDB_CTLG_TABLE_EVENT_NAME,
    PCDB_CTLG_TABLE_XLOCATOR,	
    PCDB_CTLG_TABLE_GSRF,
    PCDB_CTLG_TABLE_BOOKING_TYPE,
    PCDB_CTLG_TABLE_BASE_TYPE,
    PCDB_CTLG_TABLE_BOOKING_SOURCE,
    PCDB_CTLG_TABLE_START_TIME,
    PCDB_CTLG_TABLE_PROG_ID,           /* Program ID given by XTV */
    PCDB_CTLG_TABLE_CRITERIA,
    PCDB_CTLG_TABLE_LOGICAL_CHANNEL_NO,
    PCDB_CTLG_TABLE_REMINDER_STATUS,
    PCDB_CTLG_TABLE_LANGUAGE_CODE,    
    PCDB_CTLG_TABLE_DURATION_REAL,	    		
    PCDB_CTLG_TABLE_EXTENDED_CRITERIA,
    PCDB_CTLG_TABLE_EVENT_SYNOPSIS,	
    PCDB_CTLG_TABLE_SERIES_ID,
    PCDB_CTLG_TABLE_FED,
    PCDB_CTLG_TABLE_END_TIME,
    PCDB_CTLG_TABLE_RECORD_STATUS,
    PCDB_CTLG_TABLE_DOWNLOAD_STATUS,
    PCDB_CTLG_TABLE_CONTENT_STATUS,
    PCDB_CTLG_TABLE_PDL_CONTENT_TYPE,
    PCDB_CTLG_TABLE_EXPIRATION_TIME,
    PCDB_CTLG_TABLE_SERIES_GROUP,
    PCDB_CTLG_TABLE_SIGNUP_GROUP,
    PCDB_CTLG_TABLE_DOWNLOAD_END_TIME,
    PCDB_CTLG_TABLE_SIGNUP_HANDLE_ID,
    PCDB_CTLG_TABLE_PDL_RESUME_ORDER,
    PCDB_CTLG_TABLE_SERVICE_NAME,    
    PCDB_CTLG_TABLE_REC_START_TIME,
    PCDB_CTLG_TABLE_SYNP_LANG_CODE,
    PCDB_CTLG_TABLE_TAG_INFO_LB,
    PCDB_CTLG_TABLE_TAG_INFO_UB,
    PCDB_CTLG_TABLE_PDL_LIST_POSITION,
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
    PCDB_CTLG_TABLE_GROUP_ID,
    PCDB_CTLG_TABLE_GROUP_TYPE,
    PCDB_CTLG_TABLE_SUBGROUP_ID,
#endif	
#ifdef XTVSER_FEATURE_METADATA
    PCDB_CTLG_TABLE_EPISODE_NUMBER,
    PCDB_CTLG_TABLE_SEASON_NUMBER,
#endif	
    PCDB_CTLG_TABLE_EPG_INFO,
    PCDB_CTLG_TABLE_SERVICE_TYPE_MASK,
    PCDB_CTLG_TABLE_NON_SEARCHABLE_FIELDS,
    PCDB_CTLG_TABLE_ARCHIVE_CONTENT,
    PCDB_CTLG_TABLE_MAX_COLUMNS = PCDB_CTLG_TABLE_ARCHIVE_CONTENT
    
} PCDB_CTLG_TABLE_FIELDS;


/*the position of ename and XLOCATOR should not be changed in any tables.
 it is assumed that both tables have same indices for both these fields*/
typedef enum _pcdb_pctlg_table_fields_
{
    PCDB_PCTLG_TABLE_ROWID  = 0,
    PCDB_PCTLG_TABLE_EVENT_NAME,
    PCDB_PCTLG_TABLE_XLOCATOR,
    PCDB_PCTLG_TABLE_GSRF,
    PCDB_PCTLG_TABLE_BOOKING_TYPE,
    PCDB_PCTLG_TABLE_BASE_TYPE,
    PCDB_PCTLG_TABLE_BOOKING_SOURCE,
    PCDB_PCTLG_TABLE_START_TIME,
    PCDB_PCTLG_TABLE_PROG_ID,           /* Program ID given by XTV  */
    PCDB_PCTLG_TABLE_CRITERIA,
    PCDB_PCTLG_TABLE_LOGICAL_CHANNEL_NO,
    PCDB_PCTLG_TABLE_REMINDER_STATUS,
    PCDB_PCTLG_TABLE_LANGUAGE_CODE,
    PCDB_PCTLG_TABLE_DURATION,
    PCDB_PCTLG_TABLE_EXTENDED_CRITERIA,    
    PCDB_PCTLG_TABLE_MAX_COLUMNS = PCDB_CTLG_TABLE_EXTENDED_CRITERIA
} PCDB_PCTLG_TABLE_FIELDS;

/* Enumerations to map the fields stored in the update catalog table*/
typedef enum _pcdb_ctlg_update_table_fields_
{
	PCDB_CTLG_UPDATE_TABLE_ROW_ID			    = 0,
    PCDB_CTLG_UPDATE_TABLE_SEQUENCE_NUMBER      = 1,
    PCDB_CTLG_UPDATE_TABLE_PROGRAM_ID           = 2,
    PCDB_CTLG_UPDATE_TABLE_PROPERTY_NUMBER      = 3,
    PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE    = 4,
#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT    
    PCDB_CTLG_UPDATE_TABLE_TRANSCODE_PROGRAM_ID = 5,
#endif    
#ifdef  XTVSER_FEATURE_SIDELOADING_SUPPORT 
    PCDB_CTLG_UPDATE_TABLE_MAX_COLUMNS          = PCDB_CTLG_UPDATE_TABLE_TRANSCODE_PROGRAM_ID,
#else
    PCDB_CTLG_UPDATE_TABLE_MAX_COLUMNS          = PCDB_CTLG_UPDATE_TABLE_NOTIFICATION_TYPE,   
#endif 
//Rathna to change this to remove the nmbering and put the "PCDB_CTLG_UPDATE_TABLE_TRANSCODE_PROGRAM_ID" on top
} PCDB_CTLG_UPDATE_TABLE_FIELDS;

/* For update notifications related to tagging , tag handle will take the place of program id */
#ifdef XTVSER_FEATURE_XTAG
#define PCDB_CTLG_UPDATE_TAG_HANDLE PCDB_CTLG_UPDATE_TABLE_PROGRAM_ID
#endif

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT

/* Enumerations to map the fields stored in the transcode table*/
typedef enum _pcdb_ctlg_transcode_table_fields_
{
    PCDB_CTLG_TRANSCODE_TABLE_ROWID             = 0,
    PCDB_CTLG_TRANSCODE_TABLE_PROGRAM_ID        = 1,        
    PCDB_CTLG_TRANSCODE_TABLE_BOOKING_STATUS    = 2,
    PCDB_CTLG_TRANSCODE_TABLE_COMPLETION_TIME   = 3,
    PCDB_CTLG_TRANSCODE_TABLE_SESSION_STATE     = 4,
    PCDB_CTLG_TRANSCODE_TABLE_LIST_POSITION     = 5,
    PCDB_CTLG_TRANSCODE_TABLE_SRC_PROGRAM_ID    = 6,
    PCDB_CTLG_TRANSCODE_TABLE_MAX_COLUMNS       = PCDB_CTLG_TRANSCODE_TABLE_SRC_PROGRAM_ID
}PCDB_CTLG_TRANSCODE_TABLE_FIELDS;

typedef enum _pcdb_transcode_map_table_fields_
{
	PCDB_TRANSCODE_MAP_TABLE_ROWID				= 0,
    PCDB_TRANSCODE_MAP_TABLE_TRANSCODE_ID       = 1,
    PCDB_TRANSCODE_MAP_TABLE_REC_PROG_ID        = 2    
}PCDB_TRANSCODE_MAP_TABLE_FIELDS;

#endif

#ifdef XTVSER_FEATURE_XTAG 

/* Enumerations to map the fields stored in the tag table*/
typedef enum _pcdb_tag_table_fields_
{
    PCDB_TAG_TABLE_ROWID               = 0,
    PCDB_TAG_TABLE_TAG_HANDLE          = 1,
	PCDB_TAG_TABLE_LANGUAGE_CODE       = 2,
    PCDB_TAG_TABLE_TAG_NAME            = 3    
}PCDB_TAG_FIELDS;

#endif

#ifdef    XTVSER_FEATURE_GROUP_PROP_IN_HDD
/* Enumerations to map the fields stored in the tag table*/
typedef enum _pcdb_group_table_fields_
{
    PCDB_GROUP_TABLE_ROWID         = 0,
    PCDB_GROUP_TABLE_GROUP_ID      = 1,
	PCDB_GROUP_TABLE_GROUP_STR     = 2,
    PCDB_GROUP_TABLE_INVALID       = 3    
}PCDB_GROUP_TABLE_FIELDS;

#define PCDB_GROUP_FIELD_ID "g_Id"
#define PCDB_GROUP_FIELD_STR "g_Str"
#define PCDB_GROUP_FIELD_TYPE "g_Typ"

#endif
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT

/* Properties that are stored in the DB for a transcode event*/
typedef struct _pcdb_transcode_prog_info
{
    XPROGRAM_ID                         program_id;
    PCDB_TRANSCODE_BOOKING_STATUS       booking_status;   
    XULONG                              completion_time;
    XULONG                              session_state;
    XULONG                              list_position;
    XPROGRAM_ID                         src_program_id;
}PCDB_TRANSCODE_PROG_INFO;

typedef struct _pcdb_transcode_map_table_info
{
    XPROGRAM_ID                         trans_prog_id;
    XPROGRAM_ID                         rec_prog_id;
}PCDB_TRANSCODE_MAP_TABLE_INFO;

typedef struct _pcdb_transcode_prog_hndls
{
    XPROGHANDLE                     transProgHandles[XCATALOG_MAX_TRANS_PROFILE_IDS];
    XULONG                              transProgCount;
}PCDB_TRANSCODE_PROG_HNDL_LIST;

typedef struct _pcdb_transcode_signup_profile_ids_
{
    XUSHORT count;
    XULONG transcode_profiles[MAX_TRANSCODE_PROFILES];
}PCDB_TRANSCODE_SIGNUP_PROFILE_IDS;

#endif


typedef struct _PCDB_SCHEMA_NON_SEARCHABLE_FIELDS
{
	XULONG             programSizeInKB;
    XULONG             secondary_flags;
    XULONG             utcTimeOffset;
    XULONG             bookingTime;
    XULONG             diskQuotaId;
    XULONG             startTimeExt;
    XULONG             eventDuration;
    XULONG             localPlayPosition;
#ifdef XTVSER_FEATURE_MRDVR_PCDB_SUPPORT
    XULONG             ucridID;                 /* MRDVR prop*/
    XULONG             pvodExpiryTime;          /* MRDVR prop*/
    XULONG             med;                     /* MRDVR prop*/
    XULONG             remotePlayPosition;      /* MRDVR prop*/
    XULONG             ipvodExpiryDate;         /* MRDVR prop*/
    XULONG             offerId;                 /* MRDVR prop*/
#endif  /* XTVSER_FEATURE_MRDVR_PCDB_SUPPORT*/
	XULONG			   assetId;
	XULONG             groupProgId;             
	XULONG             disk_EstSize;            
    XRECORD_REASON     recordReason;
    RECORD_STATE       recordState;
    X_SERVICE_TYPE     serivceType;
#ifdef XTVSER_FEATURE_MRDVR_PCDB_SUPPORT
    XUSHORT            fecmId;                  /* MRDVR prop*/    /*2 bytes*/
#endif  /* XTVSER_FEATURE_MRDVR_PCDB_SUPPORT*/
    XUSHORT            signupHandleRow;
	XUSHORT            pdl_catalogue_id;         
    XUCHAR             dir[PCDB_MAX_DIR_PATH_LENGTH];                  /*8 bytes*/ 
    XUCHAR             bookingDevice[PCDB_MAX_BOOKING_DEVICE_SIZE];    /*32 bytes*/
} PCDB_SCHEMA_NON_SEARCHABLE_FIELDS;

#ifdef XTVSER_FEATURE_XTAG
/* Structure containing  the tag handles that the program is associated with */
typedef struct _pcdb_tag_handles_
{
    XULONG  tag_hdl[XTAG_MAX_TAGS];
    XUSHORT count;
}PCDB_TAG_HANDLES;
#endif


/* Properties that are stored in DB for every event */
typedef struct _pcdb_prog_info_
{
	XUSHORT								program_handle;
	XUSHORT								logical_channel_no;
    XUSHORT                             numberOfViewed;/*If this info is for a collapsed item tells the number of viewed items*/
    XUSHORT                             numberOfCollapsed;
    XULONG 								gsrf;   /*genre, subgenre, rating, prop flags*/
	XULONG								start_time;
	XULONG								series_id;
    XULONG                              signuphandle_id;
	XULONG								criteria;
	XULONG								fed;
	XULONG								end_time;
    XULONG                              download_endtime;
    XULONG                              pdlResumeOrder;
    XULONG                              durationReal;
	XULONG                              expiration_time;
    XULONG                              signup_group;
    XULONG                              series_group;    
    XULONG								lang_code;
	XULONG								synp_lang_code;
    XULONG								rec_start_time;
    XULONG                              extndCriteria;
    XULONG                              pdlListPosition;   
    XULONG                              epgInfo;
    XULONG                              serviceType;
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
    XULONG                              group_Id;
    XULONG                              subgroup_Id;
#endif
#ifdef XTVSER_FEATURE_METADATA
    XULONG                              episode_number;
    XULONG                              season_number;
#endif
    PCDB_GROUP_TYPE                     group_Type;
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    PCDB_TRANSCODE_PROG_INFO            transProgInfo;
    PCDB_TRANSCODE_PROG_HNDL_LIST		transProgHandleList;
    PCDB_TRANSCODE_SIGNUP_PROFILE_IDS   transcodeSignupProfiles;
#endif 
#ifdef XTVSER_FEATURE_XTAG
    XULONG                              tag_lb; /* leftmost 32 bits of XI64 value of E_XCATALOG_PROP_TAG_INFO */
    XULONG                              tag_ub; /* rightmost 32 bits of XI64 value of E_XCATALOG_PROP_TAG_INFO */ 
    PCDB_TAG_HANDLES                    tag_result; /*contains the tag handles that the program is associated with */
#endif 
	XPROGRAM_ID							program_id;
    PCDB_RECORD_STATUS                  record_status;
    PCDB_DOWNLOAD_STATUS	            download_status;
    PCDB_REMINDER_STATUS                reminder_status;
    PCDB_CONTENT_STATUS                 content_status;
    PCDB_PDL_CONTENT_TYPE               content_type;
    PCDB_BOOKING_TYPE	                pcdb_booking_type;
    PCDB_BASE_BOOKING_TYPE              pcdb_base_type;
    PCDB_BOOKING_SOURCE                 pcdb_booking_source;
    PCDB_ARCHIVE_STATE                  pcdb_archive_state;
	PCDB_SCHEMA_NON_SEARCHABLE_FIELDS	non_searchable_fields;
    XUCHAR                              serviceName[PCDB_MAX_CHANNEL_NAME_LENGTH];  /*61/ 30*/
    XUCHAR                              locEvent[PCDB_MAX_LOC_EVENT_LENGTH];
    XUCHAR								synopsis[PCDB_MAX_EVENT_SYNOPSIS_LENGTH];
#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
    XUCHAR                              group_string[XCATALOG_CONTENT_ID_MAX_LEN];
    XUCHAR                              subgroup_string[XCATALOG_CONTENT_ID_MAX_LEN];
#endif
	XUCHAR								event_name[PCDB_MAX_EVENT_NAME_LENGTH];
    XUCHAR                              bIsCollapsed;
    XUCHAR                              relScore;
} PCDB_PROG_INFO;


#ifdef XTVSER_FEATURE_XTAG

typedef struct _pcdb_tag_info_
{
    XTAG_TAG_HANDLE          tag_handle;
    XCHAR                    tag_name[XTAG_MAX_TAG_NAME_LENGTH];
	XULONG					 lang_code;
}PCDB_TAG_INFO;

#endif

typedef struct _pcdb_live_prog_info_
{
	XUSHORT								program_handle;
    XUSHORT						  		logical_channel_no;
	XULONG 								gsrf;   /*genre, subgenre, rating, prop flags*/
    XULONG						  		start_time;
    XULONG                              			extndCriteria;
    XPROGRAM_ID					  		program_id;
    XULONG						  		criteria;
    XULONG						  		duration;
    PCDB_REMINDER_STATUS                reminder_status;
    PCDB_BOOKING_TYPE	                pcdb_booking_type;
    PCDB_BASE_BOOKING_TYPE            	pcdb_base_type;
    PCDB_BOOKING_SOURCE                	pcdb_booking_source;
    XUCHAR                              locEvent[PCDB_MAX_LOC_EVENT_LENGTH];
    XUCHAR						  		event_name[PCDB_MAX_EVENT_NAME_LENGTH];
	XULONG								lang_code;
	XUCHAR                              relScore;
} PCDB_LIVE_PROG_INFO;

typedef struct _pcdb_rmd_prog_info_
{
    PCDB_RMD_MEDIA_DATA             media_data;
    PCDB_RMD_AUDIO_LANGUAGE_LIST    audio_lang_list;
    PCDB_RMD_SUBTITLE_LANGUAGE_LIST subtitle_lang_list;
    PCDB_RMD_EVENT_CRITIC_LIST      event_critic_list;
    PCDB_RMD_AWARD_LIST             award_list;
    PCDB_RMD_KEYWORD_TAG            keyword_tag;
    PCDB_RMD_CREDIT                 rmd_credit;
} PCDB_RMD_PROG_INFO;

/* Xclient Catalog Related Notifications 
   Information */
typedef struct _pcdb_xcatalog_notify_info
{
    XPROGRAM_ID program_id;
    XULONG      notify_reason;
	XULONG		updated_prop;
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
    XPROGRAM_ID transcode_program_id;
#endif
} PCDB_XCATALOG_NOTIFY_INFO;

typedef struct _PCDB_Sem_Info_
{
    XULONG      thread_id;
	XULONG		numLocks;
    void*       sem;
}PCDB_SEM;

typedef enum _PCDB_INT_ST_
{
    E_PCDB_INT_ST_UNDEF					= 0,	/*!< @brief No available status */
    E_PCDB_INT_ST_INITIALIZED,              	/*!< @brief initialized*/        
    E_PCDB_INT_ST_DB_CREATED,
    
/*  E_PCDB_INT_ST_LIV_RES_READY,*/
    E_PCDB_INT_ST_LIVSCHEMA_READY,
    E_PCDB_INT_ST_POPULATING_LIVE_DB,   /*!< @brief Live Database is being populated */
    E_PCDB_INT_ST_POPULATED_LIVE_DB,    /*!< @brief Live Database is ready */
    E_PCDB_INT_ST_LIVSCHEMA_FLUSHED,

/*  E_PCDB_INT_ST_PVR_RES_READY,*/    
    E_PCDB_INT_ST_PVRSCHEMA_READY,    
    E_PCDB_INT_ST_POPULATING_PVR_DB,    /*!< @brief PVR Database is being populated */
    E_PCDB_INT_ST_POPULATED_PVR_DB,     /*!< @brief PVR Database is ready */
    E_PCDB_INT_ST_PVRSCHEMA_FLUSHED,
    
    E_PCDB_INT_ST_DB_KILLED,

    E_PCDB_INT_ST_LAST_VALUE						/*!< @brief Dummy last value */
}PCDB_INT_ST;

typedef PCDB_SEM* PCDB_SEM_HNDL;

typedef enum _PCDB_SCHEMA_TYPE	{
	PCDB_SCHEMA_TYPE_LIVE = 1,
	PCDB_SCHEMA_TYPE_PVR  = 2,
}PCDB_SCHEMA_TYPE;



/*****************************************************************************\
  \Variables
\*****************************************************************************/
extern XCATHANDLE               PCDB_CatalogHandle;
extern XCHAR*					PCDB_XCatalogName;
extern XCLIENT_ID               PCDB_ClientId;
extern PCDB_SEM_HNDL	        updateSemaphoreHandle;							
extern XSIGNUP_LIST_HANDLE      PCDB_SignupHandle;
#ifdef XTVSER_FEATURE_XTAG
extern XTAG_VIEW_HANDLE			PCDB_XTagHandle;
#endif
extern XCHAR*                   schema_table_name;
extern XCHAR*					liveTable;
extern XCHAR*					pvrTable;
extern XCHAR*					dropLiveTbl;
extern XULONG				    currentPcdbMode;
extern PCDB_INT_ST              pcdb_state;
extern XBOOL                    bIsPVR_Res_Initialized;
extern XBOOL                    bIsLive_Res_Initialized;
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
extern XCHAR*	                transcode_table_name;
#endif

extern XBOOL                    timerSet;
extern ALARM_REL                PCDBTimer;
extern PCDB_UPDATE_SEQ_NO       sequence_number;
extern XULONG                   lastupdatetimeinticks;
extern PCDB_PROGRAM_ID_QUEUE	programIdQueue;

#ifdef XTVSER_FEATURE_PLANNER_OFFLINE_CACHE
	extern XUSHORT                  offline_Cache_ssn_count;
#endif

#ifdef XTVSER_FEATURE_GROUP_PROP_IN_HDD
extern XCHAR* Group_Table;
#endif
/* error codes */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
/*List of function pointers for live and pvr retreive result functionality*/
extern XSTATUS (*PCDB_StartRetriveResultForProgIdInternal)(
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ const XPROGRAM_ID         program_id,
                            _in_ PCDB_CALLBACK_TYPE        eCallBk_type); 
extern XSTATUS (*PCDB_StopRetriveResultForProgIdInternal) (
                            _in_ const PCDB_SESSION_HANDLE session_handle,
                            _in_ const XPROGRAM_ID         program_id,
                            _in_ PCDB_CALLBACK_TYPE        eCallBk_type); 
extern XSTATUS (*PCDB_GetPropDataInternal)(
                        _in_ const PCDB_SESSION_HANDLE session_handle,
                        _in_ XPROGRAM_ID program_id,
                        _in_ PCDB_PROP prop_num,
                        _out_ XDATA *pData);
extern XSTATUS (*PCDB_GetPropStringInternal) (
                        _in_ const PCDB_SESSION_HANDLE session_handle,
                        _in_ XPROGRAM_ID program_id,
                        _in_ PCDB_PROP prop_num,
                        _in_out_ PCDB_STRING_DATA *pStr);
extern XSTATUS (*PCDB_GetPropLongInternal) (
						_in_ const PCDB_SESSION_HANDLE session_handle,
						_in_ XPROGRAM_ID program_id,
						_in_ PCDB_PROP prop_num,
						_out_ XULONG *pVal );
extern XSTATUS (*PCDB_GetPropShortInternal) (
						_in_ const PCDB_SESSION_HANDLE session_handle,
						_in_ XPROGRAM_ID program_id,
						_in_ PCDB_PROP prop_num,
						_out_ XUSHORT *pVal );
extern XSTATUS (*PCDB_GetPropCharInternal) (
						_in_ const PCDB_SESSION_HANDLE session_handle,
						_in_ XPROGRAM_ID program_id,
						_in_ PCDB_PROP prop_num,
						_out_ XUCHAR *pVal );
extern XSTATUS (*PCDB_GetPropBoolInternal) (
						_in_ const PCDB_SESSION_HANDLE session_handle,
						_in_ XPROGRAM_ID program_id,
						_in_ PCDB_PROP prop_num,
						_out_ XBOOL *pVal );
extern XSTATUS (*PCDB_GetPropXI64Internal) (
						_in_ const PCDB_SESSION_HANDLE session_handle,
						_in_ XPROGRAM_ID program_id,
						_in_ PCDB_PROP prop_num,
						_out_ XI64 *pVal );

/* PCDB Initializations and Update Functions */

PUBFUNC XSTATUS PCDB_InitPVRHandler(void);
PUBFUNC XSTATUS   PCDB_InitPvrResources(void);
PUBFUNC XSTATUS   PCDB_SendMessage(XMSG* msg);
PUBFUNC XSTATUS   PCDB_RecieveMessage(XMSG* msg);
PUBFUNC XSTATUS   PCDB_CreateDB(void);
PUBFUNC XSTATUS	  PCDB_FlushPVRSchema(void);
PUBFUNC XSTATUS   PCDB_TermDB(void);

PUBFUNC XSTATUS   PCDB_TermResources(void);

PUBFUNC XSTATUS   PCDB_XClientNotifyRegister(_out_ XCLIENT_ID* client_id);
PUBFUNC void      PCDB_HandleXCatEvent(void);

PUBFUNC XSTATUS   PCDB_Update_GetUpdatetableCount(PCDB_UPDATE_SEQ_NO seq_num,
                                                XULONG*            count);

PUBFUNC XSTATUS   PCDB_PopulatePvrDatabase(void);
PUBFUNC XSTATUS   PCDB_Retrieve_type_n_status(_out_ PCDB_PROG_INFO*   pEventInfo,
                                            _in_  XPROGHANDLE       programHandle,
											_in_ XCATHANDLE			catHandle);

PUBFUNC XSTATUS   PCDB_InsertIntoPvrDBCtlgTable(_in_ PCDB_PROG_INFO* pProg_info);

#ifdef XTVSER_FEATURE_XTAG
PUBFUNC XSTATUS PCDB_InsertIntoTagTable(_in_ PCDB_TAG_INFO* pTag_info);
PUBFUNC XSTATUS   PCDB_PopulateTagTable(void);
#endif
PUBFUNC XSTATUS   PCDB_RetrieveProgInfo(_out_ PCDB_PROG_INFO*   pProg_info,
										_in_ XPROGHANDLE programHandle,
										_in_ XCATHANDLE catHandle);

#ifdef XTVSER_FEATURE_LIVE_DB_SUPPORT
PUBFUNC void PCDB_InitPCatalogModule(void);
PUBFUNC void PCDB_InitPClientModule(void);
PUBFUNC XSTATUS   PCDB_InitLiveHandler(void);
PUBFUNC XSTATUS   PCDB_InitLiveResources(void);
PUBFUNC XSTATUS	  PCDB_FlushLiveSchema(void);
PUBFUNC XSTATUS   PCDB_PClientNotifyRegister(_out_ XCLIENT_ID* client_id);
PUBFUNC void      PCDB_HandlePCatEvent(void);
PUBFUNC XSTATUS   PCDB_PopulateLiveDBInternal(void);
PUBFUNC XSTATUS   PCDB_InsertIntoLiveDBCtlgTable(_in_ PCDB_LIVE_PROG_INFO*    pEventInfo);
PUBFUNC XSTATUS   PCDB_RetrieveLiveDBProgInfo(_out_ PCDB_LIVE_PROG_INFO*   pEventInfo,
										_in_ XPROGHANDLE programHandle);
PUBFUNC XSTATUS   PCBD_PCATALOG_GetEventRef (XCATHANDLE 	cat_handle,
							XPROGHANDLE 	prog_handle,
							XLOCATOR_EVENT 	*event_ref);
#endif

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT

PUBFUNC XSTATUS   PCDB_RetrieveTranscodeProgInfo(_out_ PCDB_TRANSCODE_PROG_INFO*   pTranscode_info,
										_in_ XPROGHANDLE trans_Prog_Handle);
PUBFUNC XSTATUS   PCDB_InsertIntoTranscodeTable(_in_ PCDB_TRANSCODE_PROG_INFO* pTranscode_info);

#endif

/*PUBFUNC XSTATUS   PCDB_Notify(_in_ E_PSC_EVENT event,
							  _in_ PSC_EVENT_DATA * pEventData);*/
/* Task Functions */
void              PCDB_Task(void* pdata);
PUBFUNC XSTATUS   PCDB_CreateTask(void);
PUBFUNC XSTATUS   PCDB_InitSemaphores(void);
PUBFUNC XSTATUS   PCDB_DestroySemaphores(void);
PUBFUNC XSTATUS   PCDB_LockSem(PCDB_SEM_HNDL sem_handle);
PUBFUNC XSTATUS   PCDB_UnlockSem(PCDB_SEM_HNDL sem_handle);
PUBFUNC void      PCDB_HandleTimerFire(void);

/*PCDB_Search Functions*/
PUBFUNC XSTATUS   PCDB_Search_Start(XULONG ssnIndex);
PUBFUNC XSTATUS   PCDB_Search_Continue(XULONG ssnIndex);
PUBFUNC XSTATUS	  PCDB_Search_Stop(XULONG  ssnIndex);

/* PCDB Utility Functions */
PUBFUNC XSTATUS PCDB_SetTimerFunction(void);

/* PCDB Function to create Update_Table */
PUBFUNC XSTATUS PCDB_CreateUpdateCtlgSchema(void);

#ifdef PCDB_LOCK_DBG        //Sahana add this to makefile so tha we can enable like PCDB_DD
    #define PCDB_Lock(x)  0; \
        XDEBUG_LOW_REPORT_2(0u,"Locking(Sem:%u) from %u,",x,X_NDS_OS_Get_Task_Handle()); \
        PCDB_LockSem(x)

    #define PCDB_Unlock(x)  0; \
        XDEBUG_LOW_REPORT_2(0u,"Unlocking(Sem:%u) from %u,",x,X_NDS_OS_Get_Task_Handle()); \
        PCDB_UnlockSem(x)
#else 

    #define PCDB_Lock(x)  PCDB_LockSem(x)

    #define PCDB_Unlock(x)  PCDB_UnlockSem(x)
#endif

#endif /*_PCDB_H_*/

