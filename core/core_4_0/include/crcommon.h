/*****************************************************************************
*  Copyright (c) 2004  : NDS - Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  DirecTV Core
*  Task/Module Name    :  XTV Support (Core) (XtvSupt)
*  File Name           :  CRcommon.h
*  Author              :  Marjorie Jones
*  Originated          :  22/03/04
*
*  Description         :  This include file is part of the CRID Resolver. It
*                         contains common defines and types.
*
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.1  $$Author:   pramodm  $$Date:   Nov 24 2005 15:07:14  $
*
******************************************************************************/

#ifndef CR_COMMON_HEADER
#define CR_COMMON_HEADER

/*******************************************************************************
 * CRID RESOLVER TYPES
 *******************************************************************************/

typedef XUSHORT CR_DB_CYCLE_COUNT;
typedef XULONG CR_SEARCH_ID;
typedef XULONG CR_EVENT_ID;
typedef XULONG CR_PUSHCRID_ID;
typedef XULONG CR_MATCH_ID;

/* Type of CRID search */
typedef enum cr_search_type {
     CR_NOT_SET = 0,
     CR_S_CRID,     /* Series CRID */
     CR_P_CRID      /*Push Crid*/
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    ,CR_CSER_CRID      /*Consecutive Event Crid*/
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/
 } CR_SEARCH_TYPE;


/*State of Immediate, Periodic or Push search*/
typedef enum crs_search_state {
    CRS_SEARCH_STATE_NOT_STARTED = 0,
    CRS_SEARCH_STATE_PROGRESS,
    CRS_SEARCH_STATE_COMPLETED,
    CRS_SEARCH_STATE_GET_PUSH_CRIDS /*this is used only for Push search*/
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
   ,CRS_SEARCH_STATE_GET_CSER_CRIDS
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/
} CRS_SEARCH_STATE;

/*Timer types used for Immediate,Periodic(BG) and Push searches*/
typedef enum search_timer_types {
    SEARCH_TIMER_IMM = 0, /*For Immediate search: used for immediate search slice and waiting for group DB*/
    SEARCH_TIMER_BG, /*For Periodic search : used for Periodic search slice*/
    SEARCH_TIMER_COMPLETE_NTFN /*For Periodic and Push search:used to wait for complete
                                 notification to be sent from MHSI*/
} SEARCH_TIMER_TYPES;

/********************************************************
 * Info about matching item to add to matching item store
 ********************************************************/

typedef struct cr_event_data
{
    XUSHORT   event_id;
    XUSHORT   service_id;
    XUSHORT   transport_stream_id;
    XUSHORT   original_network_id;
    XTIME        start_time;
    XULONG     duration;
    XULONG   	ucrid;
    XUSHORT   series_id;
	XULONG    push_id;
    XTIME     upid_exp_time;
    XTIME     exp_time; /*series or xpush exp time */
    /* BDL Info */
    BOOLEAN is_bdl; /* Event is having BDL info or not */
    /* Below members are valid only if is_bdl is TRUE */
    ULONG bdl_ce_position_in_te; /* Content Event position in Transfer Event (from BDL_descriptor) */
    ULONG bdl_content_size_msword; /* most significant word of 64bits content size */
    ULONG bdl_content_size_lsword; /* least significant word of 64bits content size */
    ULONG bdl_content_last_transmission_time; /*last transmission time*/
    ULONG bdl_asset_exp_time; /* asset expiration time */
} CR_EVENT_DATA;

typedef struct _cr_event_data_output_
{
    void   *data;
    ULONG   num_of_results;
} CR_EVENT_DATA_OUTPUT;

#ifdef ENABLE_CAL_SUPPORT

#define CMDC_MAX_NUM_GROUP_EVENTS  	40

typedef struct cal_cr_event_data
{
    XUSHORT   event_id;
    XUSHORT   service_id;
    XUSHORT   transport_stream_id;
    XUSHORT   original_network_id;
    XTIME        start_time;
    XULONG     duration;
    XULONG   	ucrid;
    XUSHORT   series_id;
    XULONG    push_id;
    XTIME     upid_exp_time;
    XTIME     series_exp_time; /*series exp time */
    XTIME     push_exp_time; /*xpush exp time */
    /* BDL Info */
    BOOLEAN is_bdl; /* Event is having BDL info or not */
    /* Below members are valid only if is_bdl is TRUE */
    ULONG bdl_ce_position_in_te; /* Content Event position in Transfer Event (from BDL_descriptor) */
    ULONG bdl_content_size_msword; /* most significant word of 64bits content size */
    ULONG bdl_content_size_lsword; /* least significant word of 64bits content size */
    ULONG bdl_content_last_transmission_time; /*last transmission time*/
    ULONG bdl_asset_exp_time; /* asset expiration time */
} CAL_CR_EVENT_DATA;
#endif


typedef struct cr_push_event_data
{
    XUSHORT   event_id;
    XUSHORT   service_id;
    XUSHORT   transport_stream_id;
    XUSHORT   original_network_id;
    XTIME        start_time;
    XULONG     duration;
    XULONG   	push_id;
	XULONG   	ucrid;
    XTIME        exp_time;
} CR_PUSH_EVENT_DATA;

/* Enumeration type to define what happens when requests are made to add items to stores */
typedef enum _CR_STORE_UPDATE_TYPE
{
    CR_NEW_ITEM = 0,
    CR_CHANGED_ITEM,
    CR_ITEM_NOT_ADDED,
    CR_NOT_OK
} CR_STORE_UPDATE_TYPE;

typedef struct cr_matched_event
{
    CR_SEARCH_ID searchId;
    CR_EVENT_DATA eventData;
} CR_MATCHED_EVENT;

typedef struct cr_matched_event_list_item
{
   CR_MATCHED_EVENT matchedEvent;
   MEMORY_TAG       nextMatchedEvent;
} CR_MATCHED_EVENT_LIST_ITEM;

/********************************************************
 * Info about Push CRID to add to Push CRID store
 ********************************************************/
typedef struct cr_pushcrid_data
{
    CR_PUSH_EVENT_DATA push_event_data;
} CR_PUSHCRID_DATA;

typedef struct cr_pushcrid_list_item
{
   CR_PUSHCRID_DATA pushCridData;
   MEMORY_TAG       nextPushCrid;
} CR_PUSHCRID_LIST_ITEM;

/*****************************************************************************
 *  Description:  Information returned from the search request store
 *****************************************************************************/
typedef struct srs_request_item {
	CR_SEARCH_TYPE      type;            /* Search type */
	CR_SEARCH_ID        searchId;        /* unique search ID */
	XULONG              crid_id;

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
	SERVICE_REF        service;
	XULONG            start_time;
	XULONG            duration;
	XULONG            start_guard_duration;
	XULONG            end_guard_duration;
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

} SRS_REQUEST_ITEM;

/* ENHANCED_DB_CRID_SEARCH */
 #define MAX_CRIDS_IN_ONE_SLICE (5)

 /* This structure will be use when Immediate search is kick off
 * request_item - This contain series crid to search matching event in DB
 * total_result ---limit of search result */
 typedef struct imm_series_cdb_request_item {
     USHORT total_result;
     USHORT db_indx;
     STATUS (*DoSeariesEventMatches)(CR_EVENT_DATA event_data,CR_SEARCH_TYPE search_type);
     SRS_REQUEST_ITEM request_item;
} IMM_SERIES_CDB_REQUEST_ITEM;

/* This structure will be use when periodic search is kick off
* request_item - This contain the list of series crid to search matching event in DB
* day_index  - Day index for which search has to run
* limit ---limit of search result */
 typedef struct periodic_crid_cdb_request_item {
     USHORT limit;
     USHORT number_of_crid;
     USHORT day_index;
     USHORT db_indx;
     STATUS (*DoSeariesEventMatches)(CR_EVENT_DATA event_data,CR_SEARCH_TYPE search_type);
     SRS_REQUEST_ITEM request_item[MAX_CRIDS_IN_ONE_SLICE];
} PERIODIC_SERIES_CDB_REQUEST_ITEM;

#ifdef XPUSH_USED
 typedef struct push_cdb_request_item {
     USHORT total_result;
     USHORT day_index;
     USHORT db_indx;
#ifdef FEATURE_PPVR_SUPPORT
     STATUS (*DoPushCridCheck)(CR_EVENT_DATA event_data,CR_SEARCH_TYPE search_type);
#else
     USHORT (*DoPushCridCheck)(UBYTE *extended_info,CR_EVENT_DATA event_data,USHORT length);
#endif
} PUSH_CDB_REQUEST_ITEM;
#endif

typedef XCHAR * CR_SEARCH_STRING_PTR;

#define BYTE_CONTENT_TAG  		(1)
#define BYTES_UPID_DATA 		(6)
#define BYTES_SERIES_DATA 		(4)
#define MIN_BYTES_PUSH_DATA 	(6)
#define MIN_BYTES_PULL_DATA 	(6)
#define MAX_SERIES_ID_LENGTH	(2)
#define MAX_UPID_LENGTH 		(4)
#define MAX_PUSH_ID_LENGTH 	(4)
#define MAX_PULL_ID_LENGTH 	(4)
#ifndef MAX_NUM_REPEAT_INFO_PER_EVENT
#define MAX_NUM_REPEAT_INFO_PER_EVENT  (7)
#endif
#define TOTAL_MAX_REPEAT_INFO_LENGTH    (MAX_NUM_REPEAT_INFO_PER_EVENT * 14) /* 14 bytes per repeat info */
#define MAX_REPEAT_INFO_LENGTH          (12)
#ifdef SKEVT_B_SCHEDULE
#define MAX_BDL_INFO_LENGTH             (15)
#else
#define MAX_BDL_INFO_LENGTH             (13)
#endif
#define MAX_RECORD_REPLAY_INFO_LENGTH   (2)

#define UPID_MASK 				(0x80)
#define SERIES_MASK 			(0x40)
#define PUSH_MASK 				(0x20)
#define PULL_MASK 				(0x10)
#define REPEAT_INFO_MASK		(0x08)
#define EXTENDED_INFO_MASK      (0x04)
#define BDL_INFO_MASK           (0x02)
#define RECORD_REPLAY_INFO_MASK (0x01)

#define INVALID_SEARCH_TAG (0xFFFF) /*Invalid search tag value*/

#define MAX_PENDING_HANDLES (400)

#define MAX_MATCHING_EVENTS (400)

#define EMPTY_HANDLE         (INVALID_SEARCH_TAG)

#define MASK_SET        0x00
#define MASK_RESET      0x01

#define MAX_PUSHCRIDS   (200)         /* Max space (in records) for Pushcrid store */


#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE

#define MAX_CE_CRIDS   (200)         /* Max space (in records) for CE crid store */

#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

/*******************************************************************************
	EXTERNAL FUNCTION PROTOTYPES
*******************************************************************************/

/* Function to post message to Search task to carry out immediate CRID search */
STATUS CrsDoImmediateSearch(CR_SEARCH_ID search_id, UBYTE source_task);

/* Function to post message to Search task to remove references to a CRID search */
STATUS CrsRemoveSearch(CR_SEARCH_ID search_id, UBYTE source_task);

/* Function to post message to Search task to carry out periodic CRID search */
STATUS CrsDoPeriodicSearch(UBYTE source_task);

PUBFUNC STATUS CrsDoPushEventSearch(CR_SEARCH_ID search_id, UBYTE source_task);

/* Function to post message to Interface task that Search task is initialised */
void CriSearchInitialised(UBYTE source_task);

/* Function to post message to Interface task about new event */
STATUS CriMatchingEvent(MEMORY_TAG matchedEventList, UBYTE source_task);

/*Function to retrieve the Extended info stored in the EIT_EVT_NORM*/
STATUS ExtractExtendedInfo(DVB_EVENT_REF event_ref, DATA_IN_EX_INFO *data_in_ex_info);

void SetImmediateSearchState (CRS_SEARCH_STATE search_state);

void SetBackgroundSearchState (CRS_SEARCH_STATE search_state);

void CrCreatePushCridStore (void);

void CrCreateMatchingEventStore (void); /*This function creates and initialises the Matching Events Store */


#ifdef XPUSH_USED
void SetPushCridSearchState (CRS_SEARCH_STATE search_state);
#endif

STATUS CrAddPushCrid(CR_PUSH_EVENT_DATA event_data, CR_STORE_UPDATE_TYPE * action);
STATUS CriPushCRID(MEMORY_TAG pushCridList, UBYTE source_task);

#if defined (ENABLE_MHSI_SUPPORT)
STATUS UpdateSearchFlagInCridStore(ULONG search_mask, ULONG mask_state);
void UpdateMatchingEventStateInStore(const SHORT match_ev_index, BOOLEAN state);
STATUS UpdateSearchFlagForCridInCridStore(CR_SEARCH_ID search_id, ULONG search_mask, ULONG mask_state);
void UpdateSearchState(ULONG search_mask);
STATUS ResumeSearch (void);
CRS_SEARCH_STATE GetImmediateSearchState (void);
CRS_SEARCH_STATE GetBackgroundSearchState (void);
#ifdef XPUSH_USED
CRS_SEARCH_STATE GetPushCridSearchState (void);
PUBFUNC STATUS CrsGetPushCrids(UBYTE source_task);
PUBFUNC STATUS CrsNotifyPushPendingSearch(UBYTE source_task);
STATUS DoRetrievePushCrids(void);
STATUS DoPushEventSearch (void);
#endif

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE

CRS_SEARCH_STATE GetCSERCridSearchState (void);
void SetCSERCridSearchState (CRS_SEARCH_STATE search_state);

#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

STATUS DoPeriodicSearchSlice (void);
STATUS SetSearchTimer (ULONG *search_timer,ULONG delay, ULONG event);
STATUS ClearSearchTimer(SEARCH_TIMER_TYPES search_timer_type);
#endif

#if defined (ENABLE_MHSI_SUPPORT)
void SetSegmentUpdated(BOOLEAN set_value);
BOOLEAN IsSegmentUpdated(void);
void SetGroupDBPending(BOOLEAN set_val);
BOOLEAN IsGroupDBPending(void);
BOOLEAN IsGroupDBAvailable(void);
ULONG GetImmediateSearchEndTime (void);
ULONG GetPeriodicSearchEndTime (void);
void SetSegmentCompleteNotification(BOOLEAN set_value);
BOOLEAN IsSegmentCompleteNotification(void);
#endif

#if ((defined(ENABLE_OOB_SUPPORT) || defined (IP_CMDC_SI_CLIENT)) && !defined (ENABLE_EMD_SUPPORT))
STATUS AddOOBEventToStoreAndList(CR_EVENT_DATA *event_data, CR_SEARCH_ID search_tag);
void ReportOOBEventMatches(void);
#endif

STATUS DBM_Get_First_Event_Info(SERVICE_REF service_ref, ULONG event_start_time,
                                        CR_EVENT_DATA *event_data);

STATUS DBM_Get_Next_Event_Info(CR_EVENT_DATA *event_data);

USHORT DBM_GetNumServices(void);

USHORT DBM_GetNumDVBServices(void);


STATUS DBM_GetNextService(SERVICE_REF *service_ref);

STATUS DBM_GetFirstService(SERVICE_REF *service_ref);

#ifdef IP_CMDC_SI_CLIENT
STATUS CAL_Get_Event_Info(CAL_CR_EVENT_DATA *event_data, ULONG event_start_time,
                                                                        ULONG *event_indx);

USHORT CAL_GetNumServices(void);

STATUS CAL_GetNextService(SERVICE_REF *service_ref);

STATUS CAL_GetFirstService(SERVICE_REF *service_ref);
#endif


#endif /* CR_COMMON_HEADER */

