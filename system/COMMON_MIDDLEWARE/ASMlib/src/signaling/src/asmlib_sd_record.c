/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/* ~~~~~~~~ A MODULE'S TALE ~~~~~~~~~~
 * 
 * sd_record.c is in charge of storing the signaling data to storage, today
 * a file using sd_file.h. This is done by registering at init time as a DSD
 * client to get the signaling data. A new thread is used in order to store
 * the signals to the file.
 * sd_record.c gets notifications from 2 source. The first is sd_connection.c
 * which notifys about record starting and ending. This is used in order to 
 * know when to open and close the file. The 2nd is the signals
 * recieved in the callback. All the access to internal data is done from the
 * record module task. 
 * sd_record.c Holds an entry in an array for each open recording. This way
 * when the callback is called, we can know if there's an open file for it.
 * Note that signals can be recieved after the file was closed because the
 * signals are recieved asynchronously.
 * sd_record.c is in charge of assigning the DSD file name, and exposes this
 * name to play.c.
 * Since there is a need to register to DSD during the init process, we need
 * to call SD_RECORD_Init, after the DSD API semphore is created, this is why
 * the call is at the end of the init process.
 */

/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/
#include <string.h>
#include "asm_debug.h"
#include "asmlib_sd_signaling_info.h"
#include "asmlib_sd_record_info.h"
#include "asmlib_sd_record.h"
#include "asmlib_sd_shared_session.h"
#include "asmlib_sd_os_port.h"
#include "asmlib_sd_initerm.h"
#include "asmlib_sd_common.h"
#include "asmlib_mpl_api.h"
#include "asmlib_sd.h"

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/

typedef enum _SD_RECORD_MSG {
	SD_RECORD_MSG_INVALID,
	SD_RECORD_MSG_RECORD_START,
	SD_RECORD_MSG_RECORD_END,
	SD_RECORD_MSG_NEW_SIGNAL,
	SD_RECORD_MSG_FLUSH_TO_DISK,
	SD_RECORD_MSG_CLEAN_SPOTS,
	SD_RECORD_MSG_RECORD_TERM,
	SD_RECORD_MSG_LAST  
} SD_RECORD_MSG;


#define E_ASMLIB_SD_RSI_VALUE_2_STR(type) (((type) == E_ASMLIB_SD_RSI_VALUE_SPLICE) ? "E_ASMLIB_SD_RSI_VALUE_SPLICE" :\
								 (((type) == E_ASMLIB_SD_RSI_VALUE_MATCH_ID_OUT) ? "E_ASMLIB_SD_RSI_VALUE_MATCH_ID_OUT" :\
								 (((type) == E_ASMLIB_SD_RSI_VALUE_MATCH_ID_IN) ? "E_ASMLIB_SD_RSI_VALUE_MATCH_ID_IN" :\
								 (((type) == E_ASMLIB_SD_RSI_VALUE_RULES) ? "E_ASMLIB_SD_RSI_VALUE_RULES" :\
								 (((type) == E_ASMLIB_SD_RSI_VALUE_INDEX) ? "E_ASMLIB_SD_RSI_VALUE_INDEX" :\
								 "! Invalid type !")))))

#define SD_RECORD_MSG_2_STR(type) (((type) == SD_RECORD_MSG_RECORD_START) ? "SD_RECORD_MSG_RECORD_START" :\
								 (((type) == SD_RECORD_MSG_RECORD_END) ? "SD_RECORD_MSG_RECORD_END" :\
								 (((type) == SD_RECORD_MSG_NEW_SIGNAL) ? "SD_RECORD_MSG_NEW_SIGNAL" :\
								 (((type) == SD_RECORD_MSG_FLUSH_TO_DISK) ? "SD_RECORD_MSG_FLUSH_TO_DISK" :\
								 (((type) == SD_RECORD_MSG_CLEAN_SPOTS) ? "SD_RECORD_MSG_CLEAN_SPOTS" :\
								 (((type) == SD_RECORD_MSG_RECORD_TERM) ? "SD_RECORD_MSG_RECORD_TERM" :\
								 "! Invalid type !"))))))

typedef struct _SD_RECORD_RECORD_START_DATA
{
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession;
	ASM_COMMON_SESSION_HANDLE recordSession;
} SD_RECORD_RECORD_START_DATA;

typedef struct _SD_RECORD_RECORD_END_DATA
{
    ASM_COMMON_SESSION_HANDLE recordSession;
} SD_RECORD_RECORD_END_DATA;

typedef struct _SD_RECORD_CLEAN_DATA
{
	ASM_COMMON_SESSION_HANDLE recordSession;
} SD_RECORD_CLEAN_DATA;

typedef struct _SD_RECORD_SIGNAL_DATA
{
    ASMLIB_SD_EVENT_EXT *p_event;
} SD_RECORD_SIGNAL_DATA;

typedef struct _SD_RECORD_RASP_RECIEVED_DATA
{
    ASM_COMMON_SESSION_HANDLE recordSession;
}SD_RECORD_RASP_RECIEVED_DATA;

typedef struct _SD_RECORD_MESSAGE
{
    SD_RECORD_MSG tag;
    union
    {
		SD_RECORD_RECORD_START_DATA recStart;
		SD_RECORD_RECORD_END_DATA recEnd;
		SD_RECORD_SIGNAL_DATA signal;
		SD_RECORD_RASP_RECIEVED_DATA rasp_recieved;
		SD_RECORD_CLEAN_DATA recClean;
    } data;
} SD_RECORD_MESSAGE;


typedef struct _SD_RECORD_SPOT
{
	bool is_set;
	uint32_t mask; /*ASMLIB_SD_RSI_VALUE*/
	ASMLIB_SD_MATCH_ID match_id;
	ASMLIB_SD_MATCH_COUNTER match_counter; 
	ASMLIB_SD_RECORD_INDEX_EVENT out_index_event;           
	ASMLIB_SD_RECORD_SPLICE_EVENT splice_out_event;           
	ASMLIB_SD_RECORD_RULES_EVENT rules_out_event;  
	ASMLIB_SD_RECORD_INDEX_EVENT in_index_event; 
	bool is_out_point_already_saved; /* to avoid saving out point twice if index_in didn't arrive */
}SD_RECORD_SPOT;

typedef struct _SD_RECORD_ENTRY {
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession;
	ASM_COMMON_SESSION_HANDLE recordSession;
	SD_RECORD_SPOT *record_spots;
	uint8_t dataFlushBuffer[ASMLIB_SD_MAX_RECORDED_INFO_SIZE];
	uint8_t *p_cursor;
	uint32_t bytesWritten;
	bool is_append_point_recorded; /* until append point is recorded, we don't start writing data to the disk */
	xint64_t append_packet_number;
	xint64_t last_in_point_pts;
} SD_RECORD_ENTRY;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static ASMLIB_SD_CLIENT_ID SdRecordClientId=ASMLIB_SD_CLIENT_ID_INVALID;
static ASMLIB_SD_CLIENT_ID SdRecordRASPClientId=ASMLIB_SD_CLIENT_ID_INVALID;
static bool SdRecordIsInitialized = false;
static SD_QUEUE_HANDLE  SdRecordQHandle;
sem_t      SdRecordQSem;
sem_t     SdRecordThreadSem;
static SYSTEMUTIL_CTX_Context		SdRecordContextHandle;
static SYSTEMUTIL_THR_Thread_t		SdRecordThread;
static uint32_t max_num_interlacing_spots=0u; 
static uint32_t max_num_simultaneous_records=0u; 

static MEMMAN_API_MemoryPoolHandle* DsdMemoryPool = NULL;
static MEMMAN_API_Allocator* DsdEntriesAllocator = NULL;
static MEMMAN_API_Allocator* DsdSpotsAllocator = NULL;

static SD_RECORD_SPOT *RecordSpotsPool;
static SD_RECORD_ENTRY *Entries;

static bool is_signal_exception_enabled=false;

ASM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Private functions definitions 
\*****************************************************************************/

/* task main function */
static void* SdRecordThreadMain(void  *p_user_data);
/* return whether the entry is valid */
static bool SdRecordIsEntryValid(const SD_RECORD_ENTRY* p_entry);
/* find a new entry in the table */
static SD_RECORD_ENTRY* SdRecordGetNewEntry(void);
/* set entry as clear */
static void SdRecordClearEntry(SD_RECORD_ENTRY* p_entry);
/* clear all entries */
static void SdRecordClearEntries(void);
/* find entry with this hSharedSession */
static SD_RECORD_ENTRY* SdRecordGetEntryBySharedSessionHandle(ASMLIB_SHARED_SESSION_HANDLE hSharedSession);
/* find entry with this recordSession */
static SD_RECORD_ENTRY* SdRecordGetEntryByRecordSessionHandle(ASM_COMMON_SESSION_HANDLE recordSession);
/* callback registered in DSD client to get signals */
static void SdRecordSignalingCallback(ASMLIB_SD_CLIENT_ID  client_handle,ASMLIB_SD_EVENT_EXT *p_event);
/* handle new signal */
static void SdRecordHandleNewSignalMsg(const SD_RECORD_MESSAGE *p_msg);
/* clean all the signals stored in the buffers (record expection occured) */
static void SdRecordHandleCleanSpots(const SD_RECORD_MESSAGE *p_msg);
/* register to get signals and "flush" notifications */
static void SdRecordHandleAsyncInit(void);
/* prepare new record entry */
static void SdRecordHandleRecordStartMsg(const SD_RECORD_MESSAGE *p_msg);
/* close record entry */
static void SdRecordHandleRecordEndMsg(const SD_RECORD_MESSAGE *p_msg);
/* is mask full */
static bool SdRecordIsMaskFull(const uint32_t mask);
/* is "out" part of the mask full */
static bool SdRecordIsOutMaskFull(const uint32_t mask);
/* callback for RASP events notifications (trigger to write data to disk) */
static void SdRecordRASPReceievedCallback(ASMLIB_SD_CLIENT_ID  client_handle,
										  void *user_data);
static void SdRecordHandleRecordTerm(bool *p_is_running);
static SD_RECORD_SPOT* SdRecordFreeAndGetOldestSpot(const SD_RECORD_ENTRY* p_record);

static SYSTEM_STATUS SdRecordSaveUchar(
     SD_RECORD_ENTRY *pEntry, 
     const uint8_t *p_one_uchar);
static SYSTEM_STATUS SdRecordSaveUlong(
     SD_RECORD_ENTRY *pEntry, 
     const uint32_t *p_one_ulong);
static SYSTEM_STATUS SdRecordSaveXI64(
     SD_RECORD_ENTRY *pEntry, 
     const xint64_t *p_one_xi64);
static SYSTEM_STATUS SdRecordMoveCurser(
     SD_RECORD_ENTRY *pEntry,
     int n);
static SYSTEM_STATUS SdRecordSaveDataToBuffer(
     SD_RECORD_ENTRY *pEntry,
	 const uint8_t *p_data,
     int n);



/*****************************************************************************\
  \Functions implementations 
\*****************************************************************************/
/*===========================================================================*/
/* true only if all the match data is received */
static bool SdRecordIsMaskFull(const uint32_t mask)
{
	bool res;
	res = (
		((mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_IN)>0u) &&
		((mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_RULES)>0u) &&
		((mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_SPLICE)>0u) &&
		((mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_OUT)>0u));
	return res;
}
/*===========================================================================*/
static bool SdRecordIsOutMaskFull(const uint32_t mask)
{
	bool res;
	res = (
		((mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_RULES)>0u) &&
		((mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_SPLICE)>0u) &&
		((mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_OUT)>0u));
	return res;

}

/*===========================================================================*/
static bool SdRecordIsEntryValid(const SD_RECORD_ENTRY* p_entry) {
	bool res;
	res = (p_entry->recordSession != ASM_COMMON_SESSION_HANDLE_INVALID);
	return res;
	
}
/*===========================================================================*/
static SD_RECORD_ENTRY* SdRecordGetNewEntry() {
	
	uint32_t i = 0u;
	SD_RECORD_ENTRY* p_ret = NULL;

	for (i=0u; i<max_num_simultaneous_records; i++) {
		if (!SdRecordIsEntryValid(&Entries[i])) {
			p_ret = &Entries[i];
			break;
		}
	}

	return p_ret;
}

/*===========================================================================*/
static void SdRecordCleanSpot(SD_RECORD_SPOT* record_spot) {
	
	record_spot->is_set = false;
	record_spot->is_out_point_already_saved = false;
	record_spot->mask = (uint32_t)E_ASMLIB_SD_RSI_VALUE_INVALID;
	record_spot->match_id = ASMLIB_SD_MATCH_ID_INVALID;
	record_spot->match_counter = ASMLIB_SD_MATCH_COUNTER_INVALID;
	memset(&(record_spot->in_index_event),0,sizeof(ASMLIB_SD_RECORD_INDEX_EVENT));
	memset(&(record_spot->out_index_event),0,sizeof(ASMLIB_SD_RECORD_INDEX_EVENT));
	memset(&(record_spot->splice_out_event),0,sizeof(ASMLIB_SD_RECORD_SPLICE_EVENT));
	memset(&(record_spot->rules_out_event),0,sizeof(ASMLIB_SD_RECORD_RULES_EVENT));
}
/*===========================================================================*/
static void SdRecordClearEntry(SD_RECORD_ENTRY* p_entry) {
	uint32_t i=0u;
	p_entry->recordSession = ASM_COMMON_SESSION_HANDLE_INVALID;
	p_entry->hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
	for(i=0u; i<max_num_interlacing_spots; i++)
	{
		SdRecordCleanSpot(&p_entry->record_spots[i]);
	}
	p_entry->bytesWritten = 0u;
	memset(p_entry->dataFlushBuffer,0,ASMLIB_SD_MAX_RECORDED_INFO_SIZE/*sizeof(ASMLIB_SD_RECORD_EVENT)*/);
	p_entry->p_cursor = (uint8_t*)(p_entry->dataFlushBuffer);
	p_entry->is_append_point_recorded=false;
	p_entry->append_packet_number=i64zero;
	p_entry->last_in_point_pts=i64zero;	
}
/*===========================================================================*/
static void SdRecordClearEntries()
{
	uint32_t i = 0u;

	for (i=0u; i<max_num_simultaneous_records; i++) {
		SdRecordClearEntry(&Entries[i]);
	}
}
/*===========================================================================*/
static SD_RECORD_ENTRY* SdRecordGetEntryByRecordSessionHandle(ASM_COMMON_SESSION_HANDLE recordSession) {
    
	uint32_t i = 0u;
	SD_RECORD_ENTRY* p_ret = NULL;

	DIAG_DECLARE_FUNCTION("SdRecordGetEntryByRecordSessionHandle");
	
	for (i=0u; i<max_num_simultaneous_records; i++) {
		if (SdRecordIsEntryValid(&Entries[i]) && (Entries[i].recordSession==recordSession)) {
			p_ret = &Entries[i];
			ASM_LOG_HIGH_REPORT_2("Found recordSession:%u, entry:%d", recordSession, i);
			break;
		}
	}
	return p_ret;    
}
/*===========================================================================*/
static SD_RECORD_ENTRY* SdRecordGetEntryBySharedSessionHandle(ASMLIB_SHARED_SESSION_HANDLE hSharedSession)
{
	uint32_t i = 0u;
	SD_RECORD_ENTRY* p_ret = NULL;

	DIAG_DECLARE_FUNCTION("SdRecordGetEntryBySharedSessionHandle");

	for (i=0u; i<max_num_simultaneous_records; i++) {
		if (SdRecordIsEntryValid(&Entries[i]) && (Entries[i].hSharedSession==hSharedSession)) {
			p_ret = &Entries[i];
			ASM_LOG_HIGH_REPORT_2("Found hSharedSession:%u, entry:%d", hSharedSession, i);
			break;
		}
	}
	return p_ret;    
}
/*===========================================================================*/
static SD_RECORD_SPOT* SdRecordGetSpotByMatchId(const SD_RECORD_ENTRY* p_record,ASMLIB_SD_MATCH_ID match_id)
{
	uint32_t i = 0u;
	SD_RECORD_SPOT* p_ret = NULL;

	DIAG_DECLARE_FUNCTION("SdRecordGetSpotByMatchId");

	for (i=0u; i<max_num_interlacing_spots; i++) {
		if ((p_record->record_spots[i].is_set) && (p_record->record_spots[i].match_id==match_id)) {
			p_ret = &p_record->record_spots[i];
			ASM_LOG_HIGH_REPORT_2("Found spot:%d, match_id:%d", i, match_id);
			break;
		}
	}
	return p_ret;    
}
/*===========================================================================*/
static SD_RECORD_SPOT* SdRecordGetFreeSpot(const SD_RECORD_ENTRY* p_record)
{
	uint32_t i = 0u;
	SD_RECORD_SPOT* p_ret = NULL;

	DIAG_DECLARE_FUNCTION("SdRecordGetFreeSpot");

	for (i=0u; i<max_num_interlacing_spots; i++) {
		if (!(p_record->record_spots[i].is_set)) {
			p_ret = &p_record->record_spots[i];
			break;
		}
	}
	return p_ret;    
}
/*===========================================================================*/
static SD_RECORD_SPOT* SdRecordFreeAndGetOldestSpot(const SD_RECORD_ENTRY* p_record)
{
    uint32_t i = 0u;
    SD_RECORD_SPOT* p_ret = NULL;
    ASMLIB_SD_MATCH_COUNTER oldest_match_counter=0xffffffff;

    DIAG_DECLARE_FUNCTION("SdRecordFreeOldestSpot");

    /* oldest spot is with smallest match counter */
    for (i=0u; i<max_num_interlacing_spots; i++) {
        if ((p_record->record_spots[i].is_set) && 
            (p_record->record_spots[i].match_counter <= oldest_match_counter)) 
        {
            p_ret = &p_record->record_spots[i];
            oldest_match_counter = p_record->record_spots[i].match_counter;
        }
    }
    if (p_ret!=NULL) 
    {
        SdRecordCleanSpot(p_ret);
    }

    return p_ret; 
}

/*===========================================================================*/
static void SdRecordSignalingCallback (ASMLIB_SD_CLIENT_ID  client_handle, ASMLIB_SD_EVENT_EXT *p_event)
{
	SD_RECORD_MESSAGE msg;
	SYSTEM_STATUS stat  = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SdRecordSignalingCallback");

	msg.tag = SD_RECORD_MSG_NEW_SIGNAL;
	msg.data.signal.p_event = p_event;
	
    stat = SD_OS_PORT_SendMessage(&SdRecordQHandle,
				    (void *)&msg,
				    sizeof(msg));
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));

ASM_EXIT_POINT
;
}

/*===========================================================================*/
static void SdRecordHandleCleanSpots(const SD_RECORD_MESSAGE *p_msg)
{
	uint32_t i = 0u;
	SD_RECORD_ENTRY* p_entry = NULL;

	DIAG_DECLARE_FUNCTION("SdRecordHandleCleanSpots");

	p_entry = SdRecordGetEntryByRecordSessionHandle(p_msg->data.recClean.recordSession);

	/* if record connection was closed, not an error */
	if (!p_entry) {
		ASM_LOG_LOW_REPORT_0("No current recording in this shared session.Ignoring signal");
		ASM_JMP_GO_S(p_entry); 
	}

	/* find spots in use and free them */
	for (i=0u; i<max_num_interlacing_spots; i++) 
	{
		if (p_entry->record_spots[i].is_set) 
		{
			ASM_LOG_LOW_REPORT_2("Found spot to clean:%d, match_id:%d.", i, p_entry->record_spots[i].match_id);
			SdRecordCleanSpot(&p_entry->record_spots[i]);  
		}
	}
	
	/* append point should be recorded when record connection is restarted */
	p_entry->is_append_point_recorded=false;

	ASM_EXIT_POINT

	return;

}

/*===========================================================================*/
static void SdRecordHandleNewSignalMsg (const SD_RECORD_MESSAGE *p_msg)
{
    SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
	SD_RECORD_ENTRY* p_entry = NULL;
	SD_RECORD_SPOT* p_matching_spot=NULL;
    ASMLIB_SD_EVENT_EXT *p_signaling_data;
	bool need_clean_spot = false;
	uint32_t header_len=0u;
	uint32_t data_len=0u;
	uint32_t data_version=ASMLIB_SD_RECORD_FORMAT_VERSION; 
	uint32_t data_format = (uint32_t)E_ASMLIB_SD_DATA_FORMAT_TAG_INVALID;
	xint64_t out_pts = i64zero;
	xint64_t minMainDurationPts = i64zero;
	xint64_t diffInOutPts = i64zero;

	DIAG_DECLARE_FUNCTION("SdRecordHandleNewSignalMsg");

	p_signaling_data = p_msg->data.signal.p_event;
	
	ASM_LOG_LOW_REPORT_3("Signal arrived. hSharedSession=%d match_id=%d, type_mask=%s", 
		p_signaling_data->hSharedSessionHandle,
		p_signaling_data->signaling_data_ext.match_id, 
		ASM_SESSION_EVENT_TYPE_2_STR(p_signaling_data->signaling_data_ext.event_type_mask));
	p_entry = SdRecordGetEntryBySharedSessionHandle(p_signaling_data->hSharedSessionHandle);
	
	/* if record connection was closed, not an error */
	if (!p_entry) 
	{
		ASM_LOG_LOW_REPORT_0("No current recording in this shared session.Ignoring signal");
		ASM_JMP_GO_S(p_entry); 
	}

	/* for append point write data to MPL and exit */
	if (p_signaling_data->signaling_data_ext.region_type==E_ASMLIB_SD_REGION_TYPE_APPEND) 
	{
		ASM_ERR_CHECK_RAISE((p_signaling_data->signaling_data_ext.event_type_mask==ASM_SESSION_EVENT_TYPE_INDEX_EVENT), stat, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
		ASM_ERR_CHECK_RAISE((p_signaling_data->signaling_data_ext.p_index_event.point_type==E_ASMLIB_SD_POINT_APPEND_POINT), stat, ASM_COMMON_PLAYLIST_STATUS_INVALID_PARAMS);
		
		/* prepare buffer to write the data */
		memset(p_entry->dataFlushBuffer,0,ASMLIB_SD_MAX_RECORDED_INFO_SIZE/*sizeof(ASMLIB_SD_RECORD_EVENT)*/);
		p_entry->p_cursor = (uint8_t*)(p_entry->dataFlushBuffer);
		p_entry->bytesWritten = 0u;
	
		/* fill data buffer */
		
		/* write data_version */
		stat=SdRecordSaveUlong(p_entry,&data_version);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
		/* compute data_len */ 
		header_len=8u+4u; /* version+data_format(append or rsi)+data_len */
		data_len = 16U/* time_offset and packet_number */;
		
		/* write data format */
		data_format = (uint32_t)E_ASMLIB_SD_DATA_FORMAT_TAG_APPEND;
		stat=SdRecordSaveUlong(p_entry,&data_format);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));

		/* write data_len */
		stat=SdRecordSaveUlong(p_entry,&data_len);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));

		/* write data */
		stat=SdRecordSaveXI64(p_entry,&p_signaling_data->signaling_data_ext.p_index_event.rap_before_splice->packet_number);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
		
		stat=SdRecordSaveXI64(p_entry,&p_signaling_data->signaling_data_ext.p_index_event.rap_before_splice->time_offset);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));

		/* check that computed size and actual size same */
		ASM_LOG_LOW_REPORT_2("Expected_len=%u Actual_len=%u",
			(header_len+data_len),p_entry->bytesWritten);
		ASM_ERR_AB((header_len+data_len)==p_entry->bytesWritten);

		/* write to disk */
		ASM_LOG_MIL_DYNAMIC_RECORD_STORE_SPLICE_INFO(p_entry->recordSession,
			p_signaling_data->signaling_data_ext.p_index_event.rap_before_splice->time_offset,
			i64zero);
		stat=ASMLIB_MPL_API_SaveData(p_entry->recordSession,
			p_entry->bytesWritten,
			(uint8_t *)p_entry->dataFlushBuffer,
			i64zero/* append point must be saved at packet 0 */);
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
		
		/* clean buffer */
		ASM_LOG_LOW_REPORT_1("Recorded this signal buffer with bytes=%d:",p_entry->bytesWritten);
		ASMLIB_SD_DEBUG_PRINT_BUFFER(p_entry->dataFlushBuffer, p_entry->bytesWritten, 1024u, HIGH_REPORT)/*lint !e946 pointer arithmetics and relations inside one buffer - is allowed */
			
		memset(p_entry->dataFlushBuffer,0,ASMLIB_SD_MAX_RECORDED_INFO_SIZE/*sizeof(ASMLIB_SD_RECORD_EVENT)*/);
		p_entry->p_cursor = (uint8_t*)(p_entry->dataFlushBuffer);
		p_entry->bytesWritten = 0u;
		
		p_entry->append_packet_number=p_signaling_data->signaling_data_ext.p_index_event.rap_before_splice->packet_number;
		p_entry->is_append_point_recorded=true;

		ASM_JMP_GO_S(p_signaling_data->signaling_data_ext.region_type!=E_ASMLIB_SD_REGION_TYPE_APPEND);
	}

	/* RSI data */

	p_matching_spot=SdRecordGetSpotByMatchId(p_entry,p_signaling_data->signaling_data_ext.match_id);
	if (!p_matching_spot) 
	{
		/* first signal in the match should be rules (or splice, if signal exception is not enabled)*/
		if ((!(((uint32_t)p_signaling_data->signaling_data_ext.event_type_mask & (uint32_t)ASM_SESSION_EVENT_TYPE_RULES_EVENT)>0u) && is_signal_exception_enabled) 
			|| (((!(((uint32_t)p_signaling_data->signaling_data_ext.event_type_mask & (uint32_t)ASM_SESSION_EVENT_TYPE_RULES_EVENT)>0u) 
			&& !(((uint32_t)p_signaling_data->signaling_data_ext.event_type_mask & (uint32_t)ASM_SESSION_EVENT_TYPE_SPLICE_EVENT)>0u) && !is_signal_exception_enabled))))
		{
			ASM_LOG_LOW_REPORT_1("Rules/Splice didn't arrive for match=%d.Ignoring signal",p_signaling_data->signaling_data_ext.match_id);
			ASM_ERR_GO(p_matching_spot); 
		}
		else
		{
			/* allocate new spot */
			p_matching_spot=SdRecordGetFreeSpot(p_entry);
			if (!p_matching_spot) 
			{
				ASM_LOG_ERROR_0("No free spots. Free oldest spot!");
				p_matching_spot=SdRecordFreeAndGetOldestSpot(p_entry);
			}
			ASM_ERR_AB(p_matching_spot);
			p_matching_spot->is_set=true;
			p_matching_spot->match_counter = p_signaling_data->signaling_data_ext.match_counter;
			p_matching_spot->match_id=p_signaling_data->signaling_data_ext.match_id;
			p_matching_spot->mask = (uint32_t)E_ASMLIB_SD_RSI_VALUE_INVALID;
		}
	}
	
	/* Check if the order of signals arrived is correct. Store signal if yes,
	otherwise clean the match and throw signal */
	switch(p_signaling_data->signaling_data_ext.event_type_mask) 
	{
	case ASM_SESSION_EVENT_TYPE_RULES_EVENT:
		/* must be first signal in the match */
		if (is_signal_exception_enabled) 
		{
			ASM_ERR_GO(p_matching_spot->mask==(uint32_t)E_ASMLIB_SD_RSI_VALUE_INVALID);
		}
		else
		{
			ASM_ERR_GO(p_matching_spot->mask==(uint32_t)E_ASMLIB_SD_RSI_VALUE_SPLICE);
		}
		
		p_matching_spot->rules_out_event.payload_length=*(p_signaling_data->signaling_data_ext.p_rules_event.payload_length);
		memcpy(p_matching_spot->rules_out_event.rules_payload,
			p_signaling_data->signaling_data_ext.p_rules_event.rules_payload,
			(size_t)p_matching_spot->rules_out_event.payload_length);	
		p_matching_spot->mask |= (uint32_t)E_ASMLIB_SD_RSI_VALUE_RULES;
		break;
	case ASM_SESSION_EVENT_TYPE_SPLICE_EVENT:
		/* if splice_in, throw. if splice_out, check that rules arrived */
		if ((!((p_matching_spot->mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_RULES)>0u) && is_signal_exception_enabled) ||
			(!((p_matching_spot->mask==(uint32_t)E_ASMLIB_SD_RSI_VALUE_INVALID)) && !((p_matching_spot->mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_RULES)>0u) && !is_signal_exception_enabled))
		{
			ASM_LOG_LOW_REPORT_2("Splice_out arrived for match=%d with no rules!Current mask=%d.Ignoring and cleaning spot.",
				p_matching_spot->match_id,p_matching_spot->mask);
			need_clean_spot=true;
			ASM_ERR_GO((p_matching_spot->mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_RULES)>0u);
			ASM_ERR_GO((p_matching_spot->mask==(uint32_t)E_ASMLIB_SD_RSI_VALUE_INVALID));
		}
		if (p_signaling_data->signaling_data_ext.p_splice_event.point_type==E_ASMLIB_SD_POINT_OUT_POINT) 
		{
			ASM_LOG_LOW_REPORT_0("Splice_out E_ASMLIB_SD_POINT_OUT_POINT arrived.");
			p_matching_spot->splice_out_event.point_type=p_signaling_data->signaling_data_ext.p_splice_event.point_type;
			p_matching_spot->splice_out_event.duration =*p_signaling_data->signaling_data_ext.p_splice_event.duration;
			p_matching_spot->splice_out_event.splice_point_pts =*p_signaling_data->signaling_data_ext.p_splice_event.splice_point_pts;
			p_matching_spot->mask |= (uint32_t)E_ASMLIB_SD_RSI_VALUE_SPLICE;
		}
		else
		{
			ASM_LOG_LOW_REPORT_1("Splice_in E_ASMLIB_SD_POINT_IN_POINT for match=%d. Ignoring.",p_matching_spot->match_id);
		}
		break;
	case ASM_SESSION_EVENT_TYPE_INDEX_EVENT:
		if (p_signaling_data->signaling_data_ext.p_index_event.point_type==E_ASMLIB_SD_POINT_OUT_POINT) 
		{
			/* for index_out, check that rules and splice arrived */
			if (!((p_matching_spot->mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_RULES)>0u) || 
				!((p_matching_spot->mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_SPLICE)>0u)) 
			{
				ASM_LOG_LOW_REPORT_2("Index_out arrived for match=%d with no rules and splice!Current mask=%d.Ignoring and cleaning spot.",
					p_matching_spot->match_id, p_matching_spot->mask);
				need_clean_spot=true;
				ASM_ERR_GO((p_matching_spot->mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_RULES)>0u);
				ASM_ERR_GO((p_matching_spot->mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_SPLICE)>0u);
			}
			if(xint64_t_cmp(&p_entry->last_in_point_pts, &i64zero)!= 0)
			{
				out_pts = p_signaling_data->signaling_data_ext.p_index_event.rap_before_splice->pts;
				ASM_LOG_LOW_REPORT_2("Out pts = (%d,%u)", xint64_t_high(&out_pts), xint64_t_low(&out_pts));
				ASM_LOG_LOW_REPORT_2("In pts = (%d,%u)", xint64_t_high(&p_entry->last_in_point_pts), xint64_t_low(&p_entry->last_in_point_pts));
				minMainDurationPts = i32_to_xint64_t(0, (uint32_t)SD_GetAsmlibMinimumMainDurationPts());
				diffInOutPts = xint64_t_sub(&out_pts, &p_entry->last_in_point_pts);
				if((xint64_t_cmp(&diffInOutPts, &i64zero) > 0) && (ASMLIB_SD_IsClosePTSPoint(&p_entry->last_in_point_pts, &out_pts)==false) && (xint64_t_cmp(&diffInOutPts, &minMainDurationPts)<0))
				{
					ASM_LOG_LOW_REPORT_1("OUT_PTS of SPOT is less than %d sec from IN_PTS of next spot, ignoring and cleaning spot", SD_GetAsmlibMinimumMainDurationPts());
					need_clean_spot = true;
					ASM_ERR_GO(need_clean_spot != true);
				} 
			}
			ASM_LOG_LOW_REPORT_0("Updating out point");
			p_matching_spot->out_index_event.rap_before_splice.time_offset=p_signaling_data->signaling_data_ext.p_index_event.rap_before_splice->time_offset;
			p_matching_spot->out_index_event.rap_before_splice.packet_number=p_signaling_data->signaling_data_ext.p_index_event.rap_before_splice->packet_number;
			p_matching_spot->out_index_event.rap_before_splice.pts=p_signaling_data->signaling_data_ext.p_index_event.rap_before_splice->pts;
			p_matching_spot->mask |= (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_OUT;
		}
		else
		{
			/* for index_in, check that the mask (with this new one) is full */
			if (!((p_matching_spot->mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_RULES)>0u) || 
				!((p_matching_spot->mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_SPLICE)>0u) ||
				!((p_matching_spot->mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_OUT)>0u)) 
			{
				ASM_LOG_LOW_REPORT_2("Index_in arrived for match=%d with no rules,splice_out and index_out!Current mask=%d.Ignoring and cleaning spot.",
					p_matching_spot->match_id, p_matching_spot->mask);
				need_clean_spot=true;
				ASM_ERR_GO((p_matching_spot->mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_RULES)>0u);
				ASM_ERR_GO((p_matching_spot->mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_SPLICE)>0u);
				ASM_ERR_GO((p_matching_spot->mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_OUT)>0u);
			}
			p_matching_spot->in_index_event.rap_before_splice.time_offset=p_signaling_data->signaling_data_ext.p_index_event.rap_before_splice->time_offset;
			p_matching_spot->in_index_event.rap_before_splice.packet_number=p_signaling_data->signaling_data_ext.p_index_event.rap_before_splice->packet_number;
			p_matching_spot->in_index_event.rap_before_splice.pts=p_signaling_data->signaling_data_ext.p_index_event.rap_before_splice->pts;
			p_matching_spot->mask |= (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_IN;
			p_entry->last_in_point_pts = p_signaling_data->signaling_data_ext.p_index_event.rap_before_splice->pts;
			ASM_LOG_LOW_REPORT_2("Last in point pts = (%d,%u)", xint64_t_high(&p_entry->last_in_point_pts), xint64_t_low(&p_entry->last_in_point_pts));
		}
		break;
	default:
		break;
	}

ASM_EXIT_POINT

	if((p_matching_spot!=NULL) && need_clean_spot)
	{
		ASM_LOG_LOW_REPORT_1("Cleaning the spot %d", p_matching_spot);
		SdRecordCleanSpot(p_matching_spot);
	}

	/* notify DSD the we're done using the p_event pointer */
	stat = ASMLIB_SD_FreeEvent(p_msg->data.signal.p_event);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));

}



/*===========================================================================*/
static void SdRecordHandleAsyncInit()
{
	DIAG_DECLARE_FUNCTION("SdRecordHandleAsyncInit");

	ASM_ERR_GO(SdRecordIsInitialized==false);

	SdRecordIsInitialized = true;

	ASM_EXIT_POINT

	return;

}

/*===========================================================================*/
static void SdRecordRASPReceievedCallback(ASMLIB_SD_CLIENT_ID  client_handle,
										  void *user_data)
{
	SD_RECORD_MESSAGE msg;
	SYSTEM_STATUS stat  = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SdRecordRASPReceievedCallback");
	
	ASM_LOG_LOW_REPORT_0("Start.");

	msg.tag = SD_RECORD_MSG_FLUSH_TO_DISK;
	msg.data.rasp_recieved.recordSession = (ASM_COMMON_SESSION_HANDLE)user_data; /*lint !e923 expose general data type to make user_data generic */
	
    stat = SD_OS_PORT_SendMessage(&SdRecordQHandle,
				    (void *)&msg,
					sizeof(msg));
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	
	ASM_EXIT_POINT
		return;
	
}

/*===========================================================================*/
/* Full OUT Spot will be found when entering the spot and Full Spot (Full IN spot) will be found when exiting the spot.
 * Both OUT and IN Spot will be found incase of B2B spot.
 * Format of data written on to disk:
 * -----------------------------------
 * data_version              4(bytes)   Record format version, currently defined to zero
 * data_format               4          E_ASMLIB_SD_DATA_FORMAT_TAG_RSI
 * data_len                  4          (Full Spot - 48bytes, Out spot - 65+rules_len, Full spot + out spot- 77+rules_len)
 * write_mask                4          (Full Spot - E_ASMLIB_SD_RSI_VALUE_MATCH_ID_IN | E_ASMLIB_SD_RSI_VALUE_INDEX,
 *                                      Out Spot = E_ASMLIB_SD_RSI_VALUE_MATCH_ID_OUT | E_ASMLIB_SD_RSI_VALUE_INDEX |
 *                                                 E_ASMLIB_SD_RSI_VALUE_RULES | E_ASMLIB_SD_RSI_VALUE_SPLICE,
 *                                      IN & OUT Spot - all above set
 * if (IN SPOT)
 *     data_field_tag        4          E_ASMLIB_SD_RSI_TAG_INDEX
 *     data_field_len        4          24 (8 bytes pts, 8bytes packet_number, 8bytes time_offset)
 *     splice_pts            8
 *     packet_number         8
 *     time_offset           8
 * else - OUT SPOT
 *     data_field_tag        4          E_ASMLIB_SD_RSI_TAG_INDEX
 *     data_field_len        4          24 (8bytes pts, 8bytes packet_number, 8bytes time_offset)
 *     splice_pts            8
 *     packet_number         8
 *     time_offset           8
 * if (IN SPOT)
 *     data_field_tag        4          E_ASMLIB_SD_RSI_TAG_MATCH_ID_IN
 *     data_field_len        4          length of match_id
 *     match_id              4
 * if (OUT SPOT)
 *     data_field_tag        4          E_ASMLIB_SD_RSI_TAG_MATCH_ID_OUT
 *     data_field_len        4          length of match_id
 *     match_id              4
 * if (SPLICE) - Will be set in case of OUT SPOT
 *     data_field_tag        4          E_ASMLIB_SD_RSI_VALUE_SPLICE
 *     data_field_len        4          17 (1byte - splice point type, 8bytes pts, 8bytes duration)
 *     splice_point_type     1          IN or OUT
 *     splice_point_pts      8
 *     splice_point_duration 8
 * if (RULES) - Will be set in case if IN SPOT
 *     data_field_tag        4          E_ASMLIB_SD_RSI_VALUE_RULES
 *     data_field_len        4          rules length
 *     rules               
 */
static void SdRecordHandleRASPRecievedMsg(const SD_RECORD_MESSAGE *p_msg)
{ 
    SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
	uint32_t i = 0u;
	SD_RECORD_ENTRY* p_entry = NULL;
	SD_RECORD_SPOT* in_point_spot=NULL;
	SD_RECORD_SPOT* out_point_spot=NULL;
	ASMLIB_SD_MATCH_COUNTER minimal_match_counter=ASMLIB_SD_MATCH_COUNTER_INVALID;
	bool in_point_found=false;
	bool out_point_found=false;
	uint32_t data_version=ASMLIB_SD_RECORD_FORMAT_VERSION; 
    uint32_t header_len=0u;
	uint32_t data_len=0u;
	xint64_t position_by_time=i64zero;
	xint64_t packet_num=i64zero;
	uint32_t final_rsi_mask=(uint32_t)E_ASMLIB_SD_RSI_VALUE_INVALID; /* values that are actually written to disk */
	uint32_t data_field_tag=(uint32_t)E_ASMLIB_SD_RSI_TAG_INVALID;
	uint32_t data_field_len=0u;
	uint8_t splice_point_type;
	uint32_t data_format = (uint32_t)E_ASMLIB_SD_DATA_FORMAT_TAG_RSI;

	DIAG_DECLARE_FUNCTION("SdRecordHandleRASPRecievedMsg");

	p_entry = SdRecordGetEntryByRecordSessionHandle(p_msg->data.rasp_recieved.recordSession);
	
	/* if record connection was closed, not an error */
	if (!p_entry) {
		ASM_LOG_LOW_REPORT_0("No current recording in this shared session.Ignoring signal");
		ASM_JMP_GO_S(p_entry); 
	}

	/* find full in point */
	for (i=0u; ((i<max_num_interlacing_spots) && (in_point_found==false)); i++) 
	{
		if (p_entry->record_spots[i].is_set) 
		{
			if(SdRecordIsMaskFull(p_entry->record_spots[i].mask))
			{
				ASM_LOG_LOW_REPORT_2("Found full spot:%d, match_id:%d. Flushing in-point.", i, p_entry->record_spots[i].match_id);
				in_point_spot = &p_entry->record_spots[i];
				in_point_found=true;
				minimal_match_counter=p_entry->record_spots[i].match_counter;
				final_rsi_mask |= (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_IN;
			}
		}
	}
	/* find full out point */
	for (i=0u; ((i<max_num_interlacing_spots) && (out_point_found==false)); i++) {
		if ((p_entry->record_spots[i].is_set) && 
			(p_entry->record_spots[i].is_out_point_already_saved==false) &&
			(p_entry->record_spots[i].match_counter!=minimal_match_counter)) /* to avoid taking same spot as in-point */
		{
			if(SdRecordIsOutMaskFull(p_entry->record_spots[i].mask))
			{
				/* tbd - clean out out_point if we are here and it was already saved (means index arrived and splice_in not)*/
				ASM_LOG_LOW_REPORT_2("Found full out spot:%d, match_id:%d. Flushing out-point.", i, p_entry->record_spots[i].match_id);
				out_point_spot = &p_entry->record_spots[i];
				out_point_found=true;
				ASM_ERR_AB(p_entry->record_spots[i].match_counter>minimal_match_counter);
				if (!in_point_found) 
				{
					minimal_match_counter=p_entry->record_spots[i].match_counter;
				}
				else
				{
					/* out and in point index should be the same */
					ASM_ERR_AB(in_point_spot->in_index_event.rap_before_splice.time_offset==out_point_spot->out_index_event.rap_before_splice.time_offset);
				}
				final_rsi_mask |= (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_OUT;
				final_rsi_mask |= (uint32_t)E_ASMLIB_SD_RSI_VALUE_RULES;
				final_rsi_mask |= (uint32_t)E_ASMLIB_SD_RSI_VALUE_SPLICE;
				p_entry->record_spots[i].is_out_point_already_saved=true;
				
			}
		}
	}
	

	ASM_JMP_GO((in_point_spot!=NULL) || (out_point_spot!=NULL));
	final_rsi_mask |= (uint32_t)E_ASMLIB_SD_RSI_VALUE_INDEX;

	/* prepare buffer to write the data */
	memset(p_entry->dataFlushBuffer,0,ASMLIB_SD_MAX_RECORDED_INFO_SIZE/*sizeof(ASMLIB_SD_RECORD_EVENT)*/);
	p_entry->p_cursor = (uint8_t*)(p_entry->dataFlushBuffer);
	p_entry->bytesWritten = 0u;
	
	/* fill data buffer */
	
	/* write data_version */
	stat=SdRecordSaveUlong(p_entry,&data_version);
	ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));

	/* write data_format_tag */
	stat=SdRecordSaveUlong(p_entry,&data_format);
	ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));

	/* compute data_len */ 
	header_len=8u+4u; /* version+data_format_tag+data_len */
	data_len = 4u/*rsi_mask*/+ 4u/* data_tag */ + 4u/*data_len*/ + 24U/*index_event*/;
	if ((final_rsi_mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_IN)>0u) 
	{
		data_len+=8u; /* data_tag and data_len */
		data_len+=4u;/*in_match_id*/
	}
	
	if ((final_rsi_mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_MATCH_ID_OUT)>0u) 
	{
		data_len+=8u; /* data_tag and data_len */
		data_len+=4u;/*out_match_id*/
	}
	if ((final_rsi_mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_SPLICE)>0u) 
	{
		data_len+=8u; /* data_tag and data_len */
		data_len+=1u/*point_type*/+8u/*splice_point_pts*/+8u/*duration*/;
	}
	if ((final_rsi_mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_RULES)>0u)
	{
		data_len+=8u; /* data_tag and data_len */
		data_len+=out_point_spot->rules_out_event.payload_length;
	}
	/* write data_len */
	stat=SdRecordSaveUlong(p_entry,&data_len);
	ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
	/* write mask */
	stat=SdRecordSaveUlong(p_entry,&final_rsi_mask);
	ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
	
	/*  write index event */
	if (in_point_spot) 
	{
		data_field_tag=(uint32_t)E_ASMLIB_SD_RSI_TAG_INDEX;
		stat=SdRecordSaveUlong(p_entry,&data_field_tag);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
		data_field_len=24u;
		stat=SdRecordSaveUlong(p_entry,&data_field_len);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
		
		stat=SdRecordSaveXI64(p_entry,&in_point_spot->in_index_event.rap_before_splice.pts);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
		
		stat=SdRecordSaveXI64(p_entry,&in_point_spot->in_index_event.rap_before_splice.packet_number);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
		
		stat=SdRecordSaveXI64(p_entry,&in_point_spot->in_index_event.rap_before_splice.time_offset);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
		position_by_time = in_point_spot->in_index_event.rap_before_splice.time_offset;
		packet_num = in_point_spot->in_index_event.rap_before_splice.packet_number;
		/* subtract append point packet_number in order to give to MDI packet_number without offset (it will add append offset by itself) */
		packet_num=xint64_t_sub(&packet_num,&p_entry->append_packet_number);
	}
	else
	{
		data_field_tag=(uint32_t)E_ASMLIB_SD_RSI_TAG_INDEX;
		stat=SdRecordSaveUlong(p_entry,&data_field_tag);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
		data_field_len=24u;
		stat=SdRecordSaveUlong(p_entry,&data_field_len);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));

		stat=SdRecordSaveXI64(p_entry,&(out_point_spot->out_index_event.rap_before_splice.pts));
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));

		stat=SdRecordSaveXI64(p_entry,&(out_point_spot->out_index_event.rap_before_splice.packet_number));
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));

		stat=SdRecordSaveXI64(p_entry,&(out_point_spot->out_index_event.rap_before_splice.time_offset));
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));

		position_by_time = out_point_spot->out_index_event.rap_before_splice.time_offset;
		packet_num = out_point_spot->out_index_event.rap_before_splice.packet_number;
		/* subtract append point packet_number in order to give to MDI packet_number without offset (it will add append offset by itself) */
		packet_num=xint64_t_sub(&packet_num,&p_entry->append_packet_number);
	}
	/* if in_found, write in_match_id */
	if (in_point_found) 
	{
		data_field_tag=(uint32_t)E_ASMLIB_SD_RSI_TAG_MATCH_ID_IN;
		stat=SdRecordSaveUlong(p_entry,&data_field_tag);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
		data_field_len=sizeof(ASMLIB_SD_MATCH_ID);
		stat=SdRecordSaveUlong(p_entry,&data_field_len);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));

		stat=SdRecordSaveUlong(p_entry,&in_point_spot->match_id);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
	}
	/* if out_found, write out_match_id */
	if (out_point_found) 
	{
		data_field_tag=(uint32_t)E_ASMLIB_SD_RSI_TAG_MATCH_ID_OUT;
		stat=SdRecordSaveUlong(p_entry,&data_field_tag);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
		data_field_len=sizeof(ASMLIB_SD_MATCH_ID);
		stat=SdRecordSaveUlong(p_entry,&data_field_len);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));

		stat=SdRecordSaveUlong(p_entry,&out_point_spot->match_id);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
	}
	/* splice */
	if ((final_rsi_mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_SPLICE)>0u)
	{
		data_field_tag=(uint32_t)E_ASMLIB_SD_RSI_TAG_SPLICE;
		stat=SdRecordSaveUlong(p_entry,&data_field_tag);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
		
		data_field_len= 1u+8u+8u;
		stat=SdRecordSaveUlong(p_entry,&data_field_len);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));

		splice_point_type=(uint8_t)out_point_spot->splice_out_event.point_type;
		ASM_LOG_LOW_REPORT_1("Saves splice point_type=%u",splice_point_type);
		stat=SdRecordSaveUchar(p_entry,&splice_point_type);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
		

		stat=SdRecordSaveXI64(p_entry,&out_point_spot->splice_out_event.splice_point_pts);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));

		stat=SdRecordSaveXI64(p_entry,&out_point_spot->splice_out_event.duration);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
	}
	
	/* rules */
	if ((final_rsi_mask & (uint32_t)E_ASMLIB_SD_RSI_VALUE_RULES)>0u)
	{
		data_field_tag=(uint32_t)E_ASMLIB_SD_RSI_TAG_RULES;

		stat=SdRecordSaveUlong(p_entry,&data_field_tag);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));

		data_field_len=out_point_spot->rules_out_event.payload_length;
		ASM_LOG_LOW_REPORT_1("Saved payload_length=%u",
			out_point_spot->rules_out_event.payload_length);
		stat=SdRecordSaveUlong(p_entry,&data_field_len);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
		ASM_LOG_LOW_REPORT_0("Saved rules_payload:");
		ASMLIB_SD_DEBUG_PRINT_BUFFER(out_point_spot->rules_out_event.rules_payload, data_field_len, 1024u, HIGH_REPORT)/*lint !e946 pointer arithmetics and relations inside one buffer - is allowed */
		stat=SdRecordSaveDataToBuffer(p_entry,out_point_spot->rules_out_event.rules_payload,(int)data_field_len);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
	}
	/* check that computed size and actual size same */
	ASM_LOG_LOW_REPORT_2("Expected_len=%u Actual_len=%u",
		(header_len+data_len),p_entry->bytesWritten);
	ASM_ERR_AB((header_len+data_len)==p_entry->bytesWritten);

	/* clean in spot if found */
	if (in_point_spot) 
	{    
		ASM_LOG_LOW_REPORT_0("Cleaning in-spot.");
		SdRecordCleanSpot(in_point_spot);  
	}
	/* clean older spots, as they will never become full */
	for (i=0u; i<max_num_interlacing_spots; i++) {
		if ((p_entry->record_spots[i].is_set) && (p_entry->record_spots[i].match_counter<minimal_match_counter)) {
			ASM_LOG_LOW_REPORT_2("Found old spot to clean:%d, match_id:%d.", i, p_entry->record_spots[i].match_id);
			SdRecordCleanSpot(&(p_entry->record_spots[i]));
		}
	}
	
	/* if append point still wasn't recorded, don't record this signal */
	ASM_ERR_GO(p_entry->is_append_point_recorded==true);

	ASM_LOG_MIL_DYNAMIC_RECORD_STORE_SPLICE_INFO(p_entry->recordSession,
		position_by_time,
		packet_num);
	/* write to disk */
	stat=ASMLIB_MPL_API_SaveData(p_entry->recordSession,
		p_entry->bytesWritten,
		(uint8_t *)p_entry->dataFlushBuffer,
		packet_num);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));

	/* clean buffer */

	ASM_LOG_LOW_REPORT_1("Recorded this signal buffer with bytes=%d:",p_entry->bytesWritten);
	ASMLIB_SD_DEBUG_PRINT_BUFFER(p_entry->dataFlushBuffer, p_entry->bytesWritten, 1024u, HIGH_REPORT)/*lint !e946 pointer arithmetics and relations inside one buffer - is allowed */

	memset(p_entry->dataFlushBuffer,0,ASMLIB_SD_MAX_RECORDED_INFO_SIZE/*sizeof(ASMLIB_SD_RECORD_EVENT)*/);
	p_entry->p_cursor = (uint8_t*)(p_entry->dataFlushBuffer);
	p_entry->bytesWritten = 0u;
	

	ASM_EXIT_POINT

    return;
	
}
/*===========================================================================*/
static void SdRecordHandleRecordStartMsg(const SD_RECORD_MESSAGE *p_msg)
{	
	SD_RECORD_ENTRY* p_entry = NULL;
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SdRecordHandleRecordStartMsg");
	
        p_entry	= SdRecordGetNewEntry();
	ASM_ERR_AB(p_entry!=NULL);
	
	/* copy params to entry */
	p_entry->hSharedSession = p_msg->data.recStart.hSharedSession;
	p_entry->recordSession = p_msg->data.recStart.recordSession;
	
	if(SdRecordClientId==ASMLIB_SD_CLIENT_ID_INVALID)
	{
		ASM_LOG_LOW_REPORT_0("Calling SD_RegisterSignalingCallback");
		stat = ASMLIB_SD_RegisterSignalingCallback(SdRecordSignalingCallback,
			&SdRecordClientId);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));

		ASM_LOG_LOW_REPORT_2("ASMLIB_SD_RegisterSignalingCallback returned stat=0x%x SdRecordClientId=%d",stat,SdRecordClientId);
	}

	if(SdRecordRASPClientId==ASMLIB_SD_CLIENT_ID_INVALID)
	{
		ASM_LOG_LOW_REPORT_0("Calling ASMLIB_SD_RegisterRASPRecievedCallback");
		stat = ASMLIB_SD_RegisterRASPRecievedCallback(SdRecordRASPReceievedCallback,
			&SdRecordRASPClientId);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
		ASM_LOG_LOW_REPORT_2("ASMLIB_SD_RegisterRASPRecievedCallback returned stat=0x%x SdRecordRASPClientId=%d",stat,SdRecordRASPClientId);
	}
	
	
	ASM_EXIT_POINT
		;
}
	
/*===========================================================================*/
static void SdRecordHandleRecordEndMsg(const SD_RECORD_MESSAGE *p_msg)
{	
	SD_RECORD_ENTRY* p_entry;

	DIAG_DECLARE_FUNCTION("SdRecordHandleRecordEndMsg");
	p_entry	= SdRecordGetEntryByRecordSessionHandle(p_msg->data.recEnd.recordSession);
	ASM_ERR_GO(p_entry!=NULL);
	
	SdRecordClearEntry(p_entry);
	
	ASM_EXIT_POINT
		;
}

/*===========================================================================*/
static void *SdRecordThreadMain(void  *p_user_data)
{
    bool                  is_running = true;
    SD_RECORD_MESSAGE			   msg;
    SYSTEM_STATUS                status = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SdRecordThread");

	ASM_LOG_LOW_REPORT_0("Aquiring SdRecordThreadSem");
	status=SD_OS_PORT_AcquireSemaphore(&SdRecordThreadSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_LOW_REPORT_0("Releasing SdClientThreadSem");
    status=SD_OS_PORT_ReleaseSemaphore(&SdRecordThreadSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
    /* At this point the thread id is guaranteed to be valid */
	
	/* This call will release the INITERM semaphore and allow the next thread
       to be created */
	SD_INITERM_ThreadIsUp("sd_record_thread");

	/* finish init on own thread before releasing SD_Init call */
	SdRecordHandleAsyncInit();

    /* Start running the server until a server termination request is received */
    while (is_running)
    {
     	/* block until a request is received */
		status = SD_OS_PORT_GetMessage(
			&SdRecordQHandle,
			(void *)&msg,
			sizeof(msg));
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

		ASM_LOG_LOW_REPORT_1("Got message: %s", SD_RECORD_MSG_2_STR(msg.tag));

		switch (msg.tag)
		{
			case SD_RECORD_MSG_RECORD_TERM:
				SdRecordHandleRecordTerm(&is_running);
				break;
			case SD_RECORD_MSG_RECORD_START:
				SdRecordHandleRecordStartMsg(&msg);
				break;

			case SD_RECORD_MSG_RECORD_END:
				SdRecordHandleRecordEndMsg(&msg);
				break;

			case SD_RECORD_MSG_NEW_SIGNAL:
				SdRecordHandleNewSignalMsg(&msg);
				break;
			case SD_RECORD_MSG_FLUSH_TO_DISK:
				SdRecordHandleRASPRecievedMsg(&msg);
				break;
			case SD_RECORD_MSG_CLEAN_SPOTS:
				SdRecordHandleCleanSpots(&msg);
				break;
			case SD_RECORD_MSG_INVALID:
			case SD_RECORD_MSG_LAST:
				ASM_ERR_AB(msg.tag!=SD_RECORD_MSG_INVALID);
				ASM_ERR_AB(msg.tag!=SD_RECORD_MSG_LAST);
				break;
		}
    } /* while (is_running) */

	status=SD_OS_PORT_DestroyThread(&SdRecordQHandle,&SdRecordThread,&SdRecordContextHandle);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
    SD_INITERM_ThreadIsDown("sd_record_thread");
	
	ASM_LOG_HIGH_REPORT_0("SD Record thread down");

ASM_EXIT_POINT
    return NULL;
}

/*===========================================================================*/
SYSTEM_STATUS SD_RECORD_Init() 
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	uint32_t  i=0u;

	DIAG_DECLARE_FUNCTION("SD_RECORD_Init");

	ASM_LOG_LOW_REPORT_0("Start.");

	DsdMemoryPool = GetDsdMemoryPoolHandle();
	max_num_interlacing_spots = SD_GetMaxSimultaneousSpots();
	max_num_simultaneous_records = SD_GetMaxAsmlibSharedSessions()*SD_GetMaxAsmlibRecordSessionsInSharedSession();
	is_signal_exception_enabled = SD_GetIsSignalExceptionEnabled();
	ASM_LOG_LOW_REPORT_3("max_num_interlacing_spots=%d max_num_simultaneous_records=%d is_signal_exception_enabled=%d",
		max_num_interlacing_spots,max_num_simultaneous_records,is_signal_exception_enabled);

	DsdEntriesAllocator = MEMMAN_API_CreateAllocatorP(DsdMemoryPool,(((uint32_t)sizeof(SD_RECORD_ENTRY)))/* elemSize */,
		  max_num_simultaneous_records/* elemNumber */, 0U  /* numberIncrement - we do not allow any further memory use*/);

	if(DsdEntriesAllocator == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
	DsdSpotsAllocator = MEMMAN_API_CreateAllocatorP(DsdMemoryPool,(((uint32_t)sizeof(SD_RECORD_SPOT)))/* elemSize */,
		(max_num_simultaneous_records*max_num_interlacing_spots)/* elemNumber */, 0U  /* numberIncrement - we do not allow any further memory use*/);
	
	if(DsdSpotsAllocator == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
	Entries = MEMMAN_API_AllocElementP(DsdMemoryPool,DsdEntriesAllocator);
	if(Entries == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
	
	RecordSpotsPool = MEMMAN_API_AllocElementP(DsdMemoryPool,DsdSpotsAllocator);
	if(RecordSpotsPool == NULL)
	{
		status = ASM_COMMON_SESSION_STATUS_MEMORY_ALLOCATION_FAIL;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(status));
		ASM_ERR_OK_GO(status);
	}
	for(i=0u; i<max_num_simultaneous_records; i++)
	{
		Entries[i].record_spots = &(RecordSpotsPool[i*max_num_interlacing_spots]);
	} 

	SdRecordClearEntries();

    status=SD_OS_PORT_CreateSemaphore(&SdRecordQSem, 1u);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    /* lock the semaphore so that the background thread will block until the
       BgThreadMsgQhandle is valid */
	status=SD_OS_PORT_CreateSemaphore(&SdRecordThreadSem, 1u);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_LOW_REPORT_0("Aquiring SdRecordThreadSem");
	status=SD_OS_PORT_AcquireSemaphore(&SdRecordThreadSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    /* Create the SD Reactor's thread */
    status = SD_OS_PORT_CreateThread(
	"DSD_RECORD_THREAD",
	SdRecordThreadMain,
	E_SD_OS_PORT_THREAD_TYPE_RECORD,
	sizeof(SD_RECORD_MESSAGE),
	&SdRecordQHandle,
	&SdRecordContextHandle,
	&SdRecordThread);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

	ASM_LOG_LOW_REPORT_0("Releasing SdRecordThreadSem");
    status=SD_OS_PORT_ReleaseSemaphore(&SdRecordThreadSem);
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    /* this call will block until thread is up */
    SD_INITERM_ThreadCreated("sd_record_thread");

ASM_EXIT_POINT
    return status;

}


/*===========================================================================*/
SYSTEM_STATUS SD_RECORD_Term()
{
	SYSTEM_STATUS         status = ASM_COMMON_STATUS_OK;
    SD_RECORD_MESSAGE msg;
	void* record_thread_return;

	DIAG_DECLARE_FUNCTION("SD_RECORD_Term");

	ASM_LOG_LOW_REPORT_0("Start.");

    msg.tag = SD_RECORD_MSG_RECORD_TERM;

    status = SD_OS_PORT_SendMessage(&SdRecordQHandle,
				    (void *)&msg,
				    sizeof(msg));
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

	/*join thread will callling thread in order to release memory pool*/
	status = SYSTEMUTIL_THR_Join(&SdRecordThread, &record_thread_return);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	/* delete context */
	status = SYSTEMUTIL_CTX_ContextDestroy(SdRecordContextHandle);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

ASM_EXIT_POINT
    return status;

}

static void SdRecordHandleRecordTerm(bool *p_is_running)
{ 
    uint32_t i = 0u;
	SYSTEM_STATUS stat;

	DIAG_DECLARE_FUNCTION("SdRecordHandleRecordTerm");

	if(SdRecordClientId!=ASMLIB_SD_CLIENT_ID_INVALID)
	{
		/* call SD_UnRegister() */
		stat = ASMLIB_SD_UnRegisterSignalingCallback(SdRecordClientId);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
		SdRecordClientId=ASMLIB_SD_CLIENT_ID_INVALID;
	}
	if(SdRecordRASPClientId!=ASMLIB_SD_CLIENT_ID_INVALID)
	{
		stat = ASMLIB_SD_UnRegisterRASPRecievedCallback(SdRecordRASPClientId);
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
		SdRecordRASPClientId=ASMLIB_SD_CLIENT_ID_INVALID;
	}

	SdRecordIsInitialized=false;

    /* time to stop the loop, and exit this thread */
    *p_is_running = false;
	
	/* validity check */
	if((DsdMemoryPool == NULL) || (Entries == NULL) || (RecordSpotsPool== NULL)
		|| (DsdSpotsAllocator == NULL) || (DsdEntriesAllocator==NULL))
	{
		stat = ASM_COMMON_SESSION_STATUS_INVALID_PARAMS;
		ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
		ASM_ERR_OK_GO(stat);
	}
	
	/* deallocate RecordSpotsPool */
	for (i = 0u; i < max_num_simultaneous_records; i++)
	{
		Entries[i].record_spots = NULL;
	}  
	stat = MEMMAN_API_FreeElementP(DsdMemoryPool, DsdSpotsAllocator, RecordSpotsPool);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
	RecordSpotsPool=NULL;
	stat = MEMMAN_API_DestroyAllocatorP(DsdMemoryPool, DsdSpotsAllocator);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
	DsdSpotsAllocator = NULL;
	
	/* deallocate Entries */ 
	stat = MEMMAN_API_FreeElementP(DsdMemoryPool, DsdEntriesAllocator, Entries);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
	Entries=NULL;
	stat = MEMMAN_API_DestroyAllocatorP(DsdMemoryPool, DsdEntriesAllocator);
	ASM_ASSERT(SYSTEM_STATUS_IS_OK(stat));
	DsdEntriesAllocator = NULL;
	
	DsdMemoryPool = NULL;

ASM_EXIT_POINT

    /* deallocate all common resources */
    ASM_LOG_HIGH_REPORT_0("SD_Record closes SdRecordQSem");
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(SD_OS_PORT_DestroySemaphore(&SdRecordQSem)));
	
    return;
}

/*===========================================================================*/
SYSTEM_STATUS SD_RECORD_RecordStart(ASMLIB_SHARED_SESSION_HANDLE hSharedSession,
									ASM_COMMON_SESSION_HANDLE recordSession)
{
	SD_RECORD_MESSAGE msg;
	SYSTEM_STATUS stat  = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SD_RECORD_RecordStart");

	ASM_LOG_LOW_REPORT_2("Start. hSharedSession:%d, recordSession:%u", 
		hSharedSession, recordSession);

	ASM_ERR_CHECK_RAISE((SdRecordIsInitialized == true),stat,ASM_COMMON_STATUS_FAILURE);
	
	msg.tag = SD_RECORD_MSG_RECORD_START;
	msg.data.recStart.hSharedSession=hSharedSession;
	msg.data.recStart.recordSession=recordSession;

    stat = SD_OS_PORT_SendMessage(&SdRecordQHandle,
				    (void *)&msg,
				    sizeof(msg));
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));

ASM_EXIT_POINT
	return stat;
}
/*===========================================================================*/
SYSTEM_STATUS SD_RECORD_RecordEnd(ASM_COMMON_SESSION_HANDLE recordSession)
{
	SD_RECORD_MESSAGE msg;
	SYSTEM_STATUS stat  = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SD_RECORD_RecordEnd");

	ASM_LOG_LOW_REPORT_1("Start. recordSession:%u", recordSession);
	
	msg.tag = SD_RECORD_MSG_RECORD_END;
	msg.data.recEnd.recordSession = recordSession;

    stat = SD_OS_PORT_SendMessage(&SdRecordQHandle,
				    (void *)&msg,
				    sizeof(msg));
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));

ASM_EXIT_POINT
	return stat;
}

/*===========================================================================*/
SYSTEM_STATUS SD_RECORD_RecordCleanSpots(ASM_COMMON_SESSION_HANDLE recordSession)
{
	SD_RECORD_MESSAGE msg;
	SYSTEM_STATUS stat  = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SD_RECORD_RecordCleanSpots");

	ASM_LOG_LOW_REPORT_1("Start. recordSession:%u", recordSession);

	msg.tag = SD_RECORD_MSG_CLEAN_SPOTS;
	msg.data.recClean.recordSession = recordSession;

	stat = SD_OS_PORT_SendMessage(&SdRecordQHandle,
		(void *)&msg,
		sizeof(msg));
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));

	ASM_EXIT_POINT
		return stat;
}

/*===========================================================================*/
static SYSTEM_STATUS SdRecordSaveUchar(
     SD_RECORD_ENTRY *pEntry, 
     const uint8_t *p_one_uchar)
{
    SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;

    DIAG_DECLARE_FUNCTION("SdRecordSaveUchar");

    *(pEntry->p_cursor)=*p_one_uchar;
    
    stat = SdRecordMoveCurser(pEntry, 1); 
    ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
    
ASM_EXIT_POINT
    return stat;
}

static SYSTEM_STATUS SdRecordSaveUlong(
     SD_RECORD_ENTRY *pEntry, 
     const uint32_t *p_one_ulong)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
    uint8_t oneChar;
	uint32_t ulong_data;
    int i;
    
	DIAG_DECLARE_FUNCTION("SdRecordSaveUlong");

	ulong_data = *p_one_ulong;
    
    for (i=0; i<4; i++)
    {
		oneChar = (uint8_t)((ulong_data & 0xFF000000) >> 24);
		ulong_data <<= 8;
		stat = SdRecordSaveUchar(pEntry, &oneChar); 
		ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
    }

ASM_EXIT_POINT
    return stat;
}

static SYSTEM_STATUS SdRecordSaveXI64(
     SD_RECORD_ENTRY *pEntry, 
     const xint64_t *p_one_xi64)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
    uint32_t low;
	int32_t high;
    
	DIAG_DECLARE_FUNCTION("SdRecordSaveXI64");

	high=SD_XI64Hi(p_one_xi64);
	low=SD_XI64Low(p_one_xi64);
    
	stat = SdRecordSaveUlong(pEntry, (uint32_t*)&high); 
	ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));
	stat = SdRecordSaveUlong(pEntry, &low); 
	ASM_ERR_GO(SYSTEM_STATUS_IS_OK(stat));	

ASM_EXIT_POINT
    return stat;
}

/** 
 * @brief move the parser forword or backwords (negitave n values) n bytes. 
 * The function will make sure that buffer boundries aren't passed.
 * @pre 
 * 
 * @param p_parser 
 * @param n 
 * 
 * @return 
 * 
 * @temporal synchronous/asynchronous, immediate/long 
 * @sa 
 */
static SYSTEM_STATUS SdRecordMoveCurser(
     SD_RECORD_ENTRY *pEntry,
     int n)
{
    SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
    int bytesWrittenInt = (int)pEntry->bytesWritten + n;
 
	DIAG_DECLARE_FUNCTION("SdRecordMoveCurser");

	ASM_ERR_CHECK_RAISE((bytesWrittenInt >= 0 ), stat, ASM_COMMON_STATUS_FAILURE);
    ASM_ERR_CHECK_RAISE(((uint32_t)bytesWrittenInt < ASMLIB_SD_MAX_RECORDED_INFO_SIZE), stat, ASM_COMMON_STATUS_FAILURE);

    (pEntry->p_cursor) += n;
	pEntry->bytesWritten = (uint32_t)bytesWrittenInt;
    
ASM_EXIT_POINT
    return stat;
}

static SYSTEM_STATUS SdRecordSaveDataToBuffer(
     SD_RECORD_ENTRY *pEntry,
	 const uint8_t *p_data,
     int n)
{
    SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
    int bytesWrittenInt = (int)pEntry->bytesWritten + n;
 
	DIAG_DECLARE_FUNCTION("SdRecordSaveDataToBuffer");

	ASM_ERR_CHECK_RAISE((bytesWrittenInt >= 0), stat, ASM_COMMON_STATUS_FAILURE);
    ASM_ERR_CHECK_RAISE(((uint32_t)bytesWrittenInt <= ASMLIB_SD_MAX_RECORDED_INFO_SIZE/*sizeof(ASMLIB_SD_RECORD_EVENT)*/), stat, ASM_COMMON_STATUS_FAILURE);

	memcpy(pEntry->p_cursor,p_data,(size_t)n);
    (pEntry->p_cursor) += n;
	pEntry->bytesWritten = (uint32_t)bytesWrittenInt;
    
ASM_EXIT_POINT
    return stat;

}












