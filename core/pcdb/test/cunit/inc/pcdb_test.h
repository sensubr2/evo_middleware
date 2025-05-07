#ifndef _PCDB_TEST_H_
#define _PCDB_TEST_H_

#include "x37_ctlg.h"
#include "pcdbif.h"
#include "sqlite_xcatalog_sim.h"
#include "pcdb.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define TEST_NUM_CRIETERIA 7


#define INVALID_SRCH_HNDL       (0xFFFFFFFF)


#define PCDB_TEST_TASK_NAME		"PCDB_TESTTASK"
#define PCDB_TEST_TASK_PRIORITY 	      (221)
#define PCDB_TEST_TASK_STACK_SIZE   	 (4048)
#define PCDB_TEST_MESSAGE_QUEUE_SIZE  	   (30)
#define PCDB_TEST_TASK_MSG_SIZE	   sizeof(XMSG)
#define PCDB_TEST_ILLEGAL_HANDLE 		   	(0)



typedef enum _ePCDB_TEST_EVENTS	{
	PCDB_TEST_EVENT_INVALID = 49,
	PCDB_TEST_EVENT_TEST_INIT = 50,
	PCDB_TEST_EVENT_TEST_START,
	PCDB_TEST_EVENT_TIMEOUT,
	PCDB_TEST_EVENT_SEARCH_RETRESULTS,
    PCBB_TEST_EVENT_DELETE_PROGRAM,
	PCDB_TEST_EVENT_TEST_STOP,
}ePCDB_TEST_EVENTS;


typedef enum _PCDB_TEST_SEARCH_FIELDS_{
    SEARCH_STRING_FIELD_EVENT_TITLE         = 0X0001,
    SEARCH_STRING_FIELD_SYNOPSIS            = 0X0002,
    SEARCH_STRING_FIELD_LOCATOR_EVENT       = 0X0004,
    
    SEARCH_ENUM_FIELD_CRITERIA_BITS         = 0X0008, /* PCDB_PARAM_TYPE_STREAM_DEFINITION,
                                                       PCDB_PARAM_TYPE_PPV_STAT,            
                                                       PCDB_PARAM_TYPE_IS_3D_EVENT,         
                                                       PCDB_PARAM_TYPE_IS_VIEWED,           
                                                       PCDB_PARAM_TYPE_IS_EVENT_LOCKED,     
                                                       PCDB_PARAM_TYPE_IS_KEEP,
                                                       PCDB_PARAM_TYPE_IS_USER_SHAREABLE,         
                                                       PCDB_PARAM_TYPE_IS_SYSTEM_SHAREABLE */
    SEARCH_NUM_FIELD_SERIES_ID              = 0X0010,
    SEARCH_NUM_FIELD_PROGRAM_ID             = 0X0020,
    SEARCH_NUM_FIELD_LOGICAL_CHANNEL        = 0x0040,
    SEARCH_NUM_FIELD_FED                    = 0x0080,
    SEARCH_NUM_FIELD_START_TIME             = 0x0100,
    SEARCH_NUM_FIELD_END_TIME               = 0x0200,
    SEARCH_NUM_FIELD_PARENTAL_RATING        = 0x0400,
    SEARCH_NUM_FIELD_GENRE                  = 0x0800,
    SEARCH_NUM_FIELD_SUB_GENRE              = 0x1000,
    SEARCH_ENUM_FIELD_RECORD_STATUS         = 0X2000,
    SEARCH_ENUM_FIELD_PDL_DOWNLOAD_STATUS   = 0X4000,
    SEARCH_ENUM_FIELD_REMINDER_STATUS       = 0X8000,
    SEARCH_ENUM_FIELD_PDL_CONTENT_TYPE      = 0X00010000,
    SEARCH_ENUM_FIELD_CONTENT_STATUS        = 0X00020000,
    SEARCH_ENUM_FIELD_BOOKING_TYPE          = 0X00040000,
    SEARCH_ENUM_FIELD_BASE_BOOKING_TYPE     = 0X00080000,
    SEARCH_ENUM_FIELD_BOOKING_SOURCE        = 0X00100000    
}PCDB_TEST_SEARCH_FIELDS;

typedef struct _PCDB_TEST_NS_FIELDS
{
	XULONG             programSizeInKB;
    XULONG             secondary_flags;
    XULONG             utcTimeOffset;
    XULONG             bookingTime;
    XULONG             diskQuotaId;
    XULONG             startTimeExt;
    XULONG             recordStartTime;
    XULONG             durationReal;
	XSIGNUP_HANDLE     signup_handle;
	XULONG             dummy1;
	XULONG             dummy2;
    XULONG             localPlayPosition;

    XRECORD_REASON     recordReason;
    RECORD_STATE       recordState;
    X_SERVICE_TYPE     serivceType;

    XUCHAR             dir[PCDB_MAX_DIR_PATH_LENGTH];                  /*8 bytes*/ 
    XUCHAR             bookingDevice[PCDB_MAX_BOOKING_DEVICE_SIZE];    /*32 bytes*/
    XUCHAR             channelName[PCDB_MAX_CHANNEL_NAME_LENGTH + 1];  /*61*/
} PCDB_TEST_NS_FIELDS;

typedef struct _PCDB_TEST_SEARCHABLE_FIELDS_{
    XUSHORT program_handle;
    XUSHORT logical_channel_no;
    XULONG gsrf; /*genre, subgenre, rating, prop flags*/
    XULONG start_time;
    XULONG series_id;
    XULONG criteria;
    XULONG fed;
    XULONG end_time;
    XULONG lang_code;
    XPROGRAM_ID program_id;
    PCDB_RECORD_STATUS record_status;
    PCDB_DOWNLOAD_STATUS download_status;
    PCDB_REMINDER_STATUS reminder_status;
    PCDB_CONTENT_STATUS content_status;
    PCDB_PDL_CONTENT_TYPE content_type;
    PCDB_BOOKING_TYPE pcdb_booking_type;
    PCDB_BASE_BOOKING_TYPE pcdb_base_type;
    PCDB_BOOKING_SOURCE pcdb_booking_source;
    PCDB_TEST_NS_FIELDS non_searchable_fields;
    XUCHAR locEvent[PCDB_MAX_LOC_EVENT_LENGTH];
    XUCHAR synopsis[PCDB_MAX_EVENT_SYNOPSIS_LENGTH];
    XUCHAR event_name[PCDB_MAX_EVENT_NAME_LENGTH];
    XUCHAR bIsCollapsed;
    XUCHAR relScore;
}PCDB_TEST_SEARCHABLE_FIELDS;

typedef struct _test_configure_ {
    PCDB_TEST_SEARCHABLE_FIELDS program_info;
    PCDB_TEST_SEARCH_FIELDS  search_fields;
}test_configure;


typedef struct _pcdb_test_case_struct_  {
    PCDB_SEARCH_PARAM*      pSearchParam;
    PCDB_SESSION_HANDLE     hPcdbSession;
    PCDB_SEARCH_STATUS      Start_ClBk_Stat;
    XULONG                  collapse_id;
    XBOOL                   bsearchComplete;
    XBOOL                   bsearchStopped;
    XBOOL                   bIsTestSuccess;
    test_configure          test_config;
}pcdb_test_case_struct;

typedef struct _test_thread_handle{
	ePCDB_TEST_EVENTS   eEvent;
    XULONG              thread_handle;
    XUSHORT             SessionIdx;
}test_thread_handle;

typedef struct _PCDB_TestTimerST	{
	ePCDB_TEST_EVENTS   eEvent;
    XULONG              thread_handle;
    XUSHORT             SessionIdx;
	XULONG              milli;
    XULONG              StartTime;
	XBOOL               bIsSsnUsed;
	XBOOL               bTimerRunning;
}PCDB_TestTimerST;

/*typedef struct _pcdb_rmd_prog_info_
{
    PCDB_RMD_MEDIA_DATA             media_data;
    PCDB_RMD_AUDIO_LANGUAGE_LIST    audio_lang_list;
    PCDB_RMD_SUBTITLE_LANGUAGE_LIST subtitle_lang_list;
    PCDB_RMD_EVENT_CRITIC_LIST      event_critic_list;
    PCDB_RMD_AWARD_LIST             award_list;
    PCDB_RMD_KEYWORD_TAG            keyword_tag;
    PCDB_RMD_CREDIT                 rmd_credit;
} PCDB_RMD_PROG_INFO;
*/

/** @brief _CTLG_PARTIAL_ENTRY */


extern pcdb_test_case_struct gpcdbTestStruct[];
extern XUSHORT  pcdb_max_testcases;
extern PCDB_CLIENT_HANDLE hPcdbTestClientHandle;
extern CTLG_PARTIAL_ENTRY gXcatTestStruct[];
//extern CTLG_RMD_PARTIAL_ENTRY  rmd_cat_entry[];

/*****************************************************************************\
 \Function Declerations
\*****************************************************************************/


PUBFUNC XSTATUS PCDB_Test_start(XUSHORT test_case_id);
PUBFUNC void PCDB_TestCase_init(void);

PUBFUNC XSTATUS PCDB_Test_SetTimer(PCDB_TestTimerST stTestTimer);

XSTATUS PCDB_Test_Plugin_register(void);
//XSTATUS PCDB_Test_ValidateCrieteria(XUSHORT SessionIndex);
//XSTATUS PCDB_Test_Plugin_CreateSession(XUSHORT Test_Case_ID);
//XSTATUS PCDB_Test_Plugin_StartSearch(XUSHORT Test_Case_ID);
//XSTATUS PCDB_Test_Plugin_StopSearch(XUSHORT Test_Case_ID);
//XSTATUS PCDB_Test_Plugin_CloseSearch(XUSHORT Test_Case_ID);
//XSTATUS PCDB_Test_Plugin_RetrieveResults(XUSHORT     Test_Case_ID);
//XSTATUS PCDB_Test_Plugin_ExpandResults(XUSHORT   Test_Case_ID);

PUBFUNC void PCDBTest_UpdateDBentry(void);

XSTATUS PCDB_Test_session_start(void);
XSTATUS PCDB_Test_Update(void);




#endif /* _PCDB_TEST_H_ */

