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
#include "pcdb_extif.h"
#include "xsignup.h"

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

/*#define PCDB_SEARCH_TEST*/
#define ILLEGAL_TASK_HANDLE               (0)

/* PCDB Status Error Codes */
#define XSTATUS_PCDB_DB_OPEN_ERROR        ((XSTATUS)(168))
#define	XSTATUS_PCDB_DB_EXEC_ERROR		  ((XSTATUS)(169))  
#define XSTATUS_SCHEMA_CREATE_FAILED      ((XSTATUS)(170))  

#define XSTATUS_INTERNAL_ERROR            ((XSTATUS)(171))  

#define XSTATUS_PCDB_DB_ROW_FETCHED       ((XSTATUS)(172)) 
#define XSTATUS_PCDB_DB_DONE              ((XSTATUS)(173)) 
#define XSTATUS_BAD_HANDLE                ((XSTATUS)(174))  
#define XSTATUS_BAD_PARAMETER             ((XSTATUS)(175))  
#define XSTATUS_PCDB_OUT_OF_MEMORY		  ((XSTATUS)(176))  
#define XSTATUS_IO_ERROR                  ((XSTATUS)(177))  
#define XSTATUS_BUSY                      ((XSTATUS)(178))  
#define XSTATUS_INVALID_SEARCH_SESSION    ((XSTATUS)(179))  
#define XSTATUS_ERROR_INVALID_MEMORY      ((XSTATUS)(180)) 
#define XSTATUS_OS_ERROR                  ((XSTATUS)(181))  
#define XSTATUS_INVALID_CRITERIA		  ((XSTATUS)(182))  
#define XSTATUS_SYSTEM_STRING_ERROR	      ((XSTATUS)(183))  
#define XSTATUS_CLIENT_SESSIONS_FULL      ((XSTATUS)(184))    
#define XSTATUS_SEARCH_SESSION_IN_USE     ((XSTATUS)(185))  
#define XSTATUS_PLUGIN_ERROR              ((XSTATUS)(186))  


#define PCDB_INVALID_VALUE                (-1)
#define PCDB_INVALID_CHAR                 ((XUCHAR)(-1))
#define PCDB_INVALID_SHORT                ((XUSHORT)(-1))
#define PCDB_INVALID_LONG                 ((XULONG)(-1))

#define PCDB_MAX_CATALOG_RECORDS          (1000)

#define PCDB_PROGHANDLE_ILLEGAL           (0xFFFF)

/* These MAX String Lengths exclude the Null Character */
#define PCDB_MAX_EVENT_NAME_LENGTH        (61)
#define PCDB_MAX_EVENT_SYNOPSIS_LENGTH    (256)
#define PCDB_MAX_OTHER_PROP_LENGTH        (100)
#define PCDB_MAX_SEARCH_STRING_LENGTH     (63)

#define PCDB_MAX_ASSET_ID_LENGTH          (XCATALOG_XTV_S_ASSET_ID_LEN)
#define PCDB_MAX_FOLDER_NAME_LENGTH       (XFILE_NAME_MAX_LEN)
#define PCDB_EPG_PRIVATE_DATA_MAX_SIZE    (XCATALOG_EPG_PRIVATE_DATA_MAX_LEN)
#define PCDB_OPPV_CODE_DATA_MAX_SIZE      (XCATALOG_OPPV_CODE_DATA_MAX_LEN)
#define PCDB_MAX_SIGNUP_SHORT_NAME_SIZE   (SIGNUP_SHORT_NAME_SIZE)
#define PCDB_MAX_LOC_EVENT_LENGTH         (24)

#define PCDB_MAX_CONTENT_SRC_URL_LENGTH   (XCATALOG_MAX_CONTENT_SRC_URL_LEN)
#define PCDB_EXT_INFO_STR_LEN             (XCATALOG_EXTENDED_EVENT_INFO_MAX_LEN)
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


/*mask bits for gsrs (genre,sub_genre,rating,stream definition)*/
#define PCDB_GENRE_MASK                   (0xF0000000)
#define PCDB_SUB_GENRE_MASK               (0x0F000000)
#define PCDB_RATING_MASK                  (0x00FFFF00)
#define PCDB_PROP_FLAGS_MASK              (0x000000FF)


#define PCDB_NIBBLE_MASK                  (0x0000000F)
#define PCDB_BYTE_MASK                    (0x000000FF)
#define PCDB_SHORT_MASK                   (0x0000FFFF)
#define PCDB_USHORT_BYTE1_MASK            (0xFF00)
#define PCDB_USHORT_BYTE0_MASK            (0x00FF)

/*shift bits for gsrs for inserting into sqlite table */
#define PCDB_GENRE_SHIFT_BITS             (28)
#define PCDB_SUB_GENRE_SHIFT_BITS         (24)
#define PCDB_RATING_SHIFT_BITS            (8)
#define PCDB_PROPFLAGS_SHIFT_BITS         (0)

#define PCDB_MAX_NIBBLE_VAL               (0x0F)

#define PCDB_MAX_EXT_EVENT_DESC              (1)  
#define PCDB_MAX_DIR_PATH_LENGTH             (8)
#define PCDB_MAX_BOOKING_DEVICE_SIZE         (32)
#define PCDB_MAX_CHANNEL_NAME_LENGTH         (61)
#define PCDB_MAX_SCHEMA_NAME_LEN             (30)
#define PCDB_PURCHASE_PACKETS_DATA_MAX_SIZE  (300)


/*mask bits for exracting genre/subgenre information from catalog */
#define PCDB_XCAT_GENRE_MASK_BITS	         (0x00F0)
#define PCDB_XCAT_SUB_GENRE_MASK_BITS        (0x000F)	
#define PCDB_XCAT_GENRE_SHIFT                (0x04) /*shift bits for exracting 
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
                                   | PCDB_SEARCH_PROP_FLAG_3D_EVENT)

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

#define PCDB_INTEGER_STRING_LEN     (12)

#define PCDB_XPUSH_SERIESNAME_DELIM               (0x8C)       /* ASCII value of XPUSH Delimiter*/ 
#define PCDB_XPUSH_CHAPTER_DELIM                  (0x8D)       /* ASCII value of XPUSH Delimiter*/ 
#define PCDB_XPUSH_EPISODE_DELIM                  (0x8E)       /* ASCII value of XPUSH Delimiter*/ 

/*convert to lower case macro*/
#define PCDB_LOWER_CASE(x,y) 	if((65 <= x) && (x<= 90)) y= x+32; else y = x;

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
typedef enum _pcdb_ctlg_table_fields_
{
	PCDB_CTLG_TABLE_ROWID  = 0,
	PCDB_CTLG_TABLE_EVENT_NAME,
	PCDB_CTLG_TABLE_EVENT_SYNOPSIS,
	PCDB_CTLG_TABLE_GSRF,
	PCDB_CTLG_TABLE_BOOKING_TYPE,
	PCDB_CTLG_TABLE_BASE_TYPE,
	PCDB_CTLG_TABLE_BOOKING_SOURCE,
	PCDB_CTLG_TABLE_START_TIME,
	PCDB_CTLG_TABLE_PROG_ID,           /* Program Handle */
	PCDB_CTLG_TABLE_SERIES_ID,
	PCDB_CTLG_TABLE_CRITERIA,
	PCDB_CTLG_TABLE_LOGICAL_CHANNEL_NO,
	PCDB_CTLG_TABLE_FED,
	PCDB_CTLG_TABLE_END_TIME,
	PCDB_CTLG_TABLE_RECORD_STATUS,
	PCDB_CTLG_TABLE_DOWNLOAD_STATUS,
	PCDB_CTLG_TABLE_REMINDER_STATUS,
	PCDB_CTLG_TABLE_CONTENT_STATUS,
	PCDB_CTLG_TABLE_PDL_CONTENT_TYPE,
	PCDB_CTLG_TABLE_XLOCATOR,
	PCDB_CTLG_TABLE_NON_SEARCHABLE_FIELDS,
	PCDB_CTLG_TABLE_LANGUAGE_CODE
	/* Program ID given by XTV */
} PCDB_CTLG_TABLE_FIELDS;

#define PCDB_CTLG_TABLE_MAX_COLUMNS (PCDB_CTLG_TABLE_LANGUAGE_CODE)

typedef struct _PCDB_SCHEMA_NON_SEARCHABLE_FIELDS
{
	XULONG             programSizeInKB;
    XULONG             secondary_flags;
    XULONG             utcTimeOffset;
    XULONG             eventDuration;
    XULONG             bookingTime;
    XULONG             diskQuotaId;
    XULONG             startTimeExt;
    XULONG             recordStartTime;
	XSIGNUP_HANDLE     signupHandle;
    XULONG             durationReal;
    XULONG             expirationTime;
    XULONG             localPlayPosition;
#ifdef XTVSER_FEATURE_MRDVR_PCDB_SUPPORT
    XULONG             ucridID;                 /* MRDVR prop*/
    XULONG             groupProgId;             /* MRDVR prop*/
    XULONG             pvodExpiryTime;          /* MRDVR prop*/
    XULONG             med;                     /* MRDVR prop*/
    XULONG             remotePlayPosition;      /* MRDVR prop*/
    XULONG             ipvodExpiryDate;         /* MRDVR prop*/
    XULONG             offerId;                 /* MRDVR prop*/
    XULONG             disk_EstSize;            /* MRDVR prop*/
#endif  /* XTVSER_FEATURE_MRDVR_PCDB_SUPPORT*/
    XRECORD_REASON     recordReason;
    RECORD_STATE       recordState;
    X_SERVICE_TYPE     serivceType;
#ifdef XTVSER_FEATURE_MRDVR_PCDB_SUPPORT
    XUSHORT            fecmId;                  /* MRDVR prop*/                                //2                    /*2 bytes*/
#endif  /* XTVSER_FEATURE_MRDVR_PCDB_SUPPORT*/
    XUCHAR             dir[PCDB_MAX_DIR_PATH_LENGTH];                  /*8 bytes*/ 
    XUCHAR             bookingDevice[PCDB_MAX_BOOKING_DEVICE_SIZE];    /*32 bytes*/
    XUCHAR             channelName[PCDB_MAX_CHANNEL_NAME_LENGTH + 1];  /*61*/
} PCDB_SCHEMA_NON_SEARCHABLE_FIELDS;

/* Properties that are stored in DB for every event */
typedef struct _pcdb_prog_info_
{
	XUSHORT								program_handle;
	XUSHORT								logical_channel_no;
    XULONG 								gsrf;   /*genre, subgenre, rating, prop flags*/
	XULONG								start_time;
	XULONG								series_id;
	XULONG								criteria;
	XULONG								fed;
	XULONG								end_time;
    XULONG								lang_code;
	XPROGRAM_ID							program_id;
    PCDB_RECORD_STATUS                  record_status;
    PCDB_DOWNLOAD_STATUS	            download_status;
    PCDB_REMINDER_STATUS                reminder_status;
    PCDB_CONTENT_STATUS                 content_status;
    PCDB_PDL_CONTENT_TYPE               content_type;
    PCDB_BOOKING_TYPE	                pcdb_booking_type;
    PCDB_BASE_BOOKING_TYPE              pcdb_base_type;
    PCDB_BOOKING_SOURCE                 pcdb_booking_source;
	PCDB_SCHEMA_NON_SEARCHABLE_FIELDS	non_searchable_fields;
    XUCHAR                              locEvent[PCDB_MAX_LOC_EVENT_LENGTH];
    XUCHAR								synopsis[PCDB_MAX_EVENT_SYNOPSIS_LENGTH];
	XUCHAR								event_name[PCDB_MAX_EVENT_NAME_LENGTH];
    XUCHAR                              bIsCollapsed;
    XUCHAR                              relScore;
} PCDB_PROG_INFO;

/* Xclient Catalog Related Notifications 
   Information */
typedef struct _pcdb_xcatalog_notify_info
{
    XPROGRAM_ID program_id;
    XULONG      notify_reason;
	XULONG		updated_prop;
} PCDB_XCATALOG_NOTIFY_INFO;

typedef struct _PCDB_Sem_Info_
{
    XULONG      thread_id;
	XULONG		numLocks;
    void*       sem;
}PCDB_SEM;

typedef PCDB_SEM* PCDB_SEM_HNDL;


/*****************************************************************************\
  \Variables
\*****************************************************************************/
extern PCDB_SEM_HNDL	 updateSemaphoreHandle;							
extern XSIGNUP_LIST_HANDLE    PCDB_SignupHandle;

/* error codes */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/

/* PCDB Initializations and Update Functions */
PUBFUNC XSTATUS   PCDB_InitResources(void);
PUBFUNC XSTATUS   PCDB_SendMessage(XMSG* msg);
PUBFUNC XSTATUS   PCDB_RecieveMessage(XMSG* msg);
PUBFUNC XSTATUS   PCDB_CreateDB(void);
PUBFUNC XSTATUS   PCDB_TermDB(void);

PUBFUNC XSTATUS PCDB_NotifyRegister(_out_ XCLIENT_ID* client_id);

PUBFUNC void      PCDB_HandleCatalogEvent(void);
PUBFUNC XSTATUS   PCDB_PopulateDatabase(void);
PUBFUNC XSTATUS   PCDB_Retrieve_type_n_status(_out_ PCDB_PROG_INFO*   pEventInfo,
                                            _in_  XPROGHANDLE       programHandle);

PUBFUNC XSTATUS   PCDB_InsertIntoCtlgTable(_in_ PCDB_PROG_INFO* pProg_info);
PUBFUNC XSTATUS   PCDB_RetrieveProgInfo(_out_ PCDB_PROG_INFO*   pProg_info,
										_in_ XPROGHANDLE programHandle);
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

#ifdef PCDB_LOCK_DBG
    #define PCDB_Lock(x)  0; \
        XDEBUG_LOW_REPORT_0(0u,"Locking"); \
        PCDB_LockSem(x)

    #define PCDB_Unlock(x)  0; \
        XDEBUG_LOW_REPORT_0(0u,"Unlocking"); \
        PCDB_UnlockSem(x)
#else 

    #define PCDB_Lock(x)  PCDB_LockSem(x)

    #define PCDB_Unlock(x)  PCDB_UnlockSem(x)
#endif

#endif /*_PCDB_H_*/

