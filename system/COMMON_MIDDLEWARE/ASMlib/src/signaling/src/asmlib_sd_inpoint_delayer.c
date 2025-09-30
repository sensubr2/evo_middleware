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
 * 
 */

/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/
#include "asmlib_sd_common.h"
#include "asmlib_sd_inpoint_delayer.h"
#include "asmlib_sd_reactor.h"
#include "systemtime.h"
#include "systemalarm.h"
#include <string.h>

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/
typedef struct _SD_INPOINT_DELAYER_ENTRY {
	ASMLIB_SD_EVENT *p_event;
	SD_SHARED_SESSION *p_session; /* p_session should remain before alarm for test environment */
	SYSTEMALARM_ALARM_HANDLE alarm;
	bool is_valid;
} SD_INPOINT_DELAYER_ENTRY;

#define SD_INPOINT_DELAYER_MAX_ENTRIES (2) /* no overlape between ads supported */

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static SD_INPOINT_DELAYER_ENTRY Entries[SD_INPOINT_DELAYER_MAX_ENTRIES];

ASM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Private functions definitions 
\*****************************************************************************/
static void SdipdClearEntry(SD_INPOINT_DELAYER_ENTRY *p_entry);
static SD_INPOINT_DELAYER_ENTRY* SdipdFindByAlarm(SYSTEMALARM_ALARM_HANDLE p_alarm/*ALARM_REL *p_alarm*/);
static SD_INPOINT_DELAYER_ENTRY* SdipdFindBySession(const SD_SHARED_SESSION *p_session);
static SD_INPOINT_DELAYER_ENTRY* SdipdAllocateEntry(void);
static void SdipdAlarmCb(SYSTEMALARM_ALARM_HANDLE handle,uint32_t user_data_handle);
static void ReactorCallback( SD_REACTOR_NFY_DATA nfy_data);
/*****************************************************************************\
  \Functions implementations 
\*****************************************************************************/
 SYSTEM_STATUS SD_INPOINT_DELAYER_Init(void)
{
	int i = 0;

	DIAG_DECLARE_FUNCTION("SD_INPOINT_DELAYER_Init");

	ASM_LOG_LOW_REPORT_0( "Start");
		
	for (i=0; i<SD_INPOINT_DELAYER_MAX_ENTRIES; i++) {
		SdipdClearEntry(&Entries[i]);
	}
	return ASM_COMMON_STATUS_OK;
}
/*===========================================================================*/
 SYSTEM_STATUS SD_INPOINT_DELAYER_Term(void)
{
	int i = 0;

	DIAG_DECLARE_FUNCTION("SD_INPOINT_DELAYER_Term");

	ASM_LOG_LOW_REPORT_0( "Start");
		
	for (i=0; i<SD_INPOINT_DELAYER_MAX_ENTRIES; i++) {
		(void)SD_INPOINT_DELAYER_Cancel(Entries[i].p_session);
		/* if failed, try next entry */
	}
	return ASM_COMMON_STATUS_OK;
}
/*===========================================================================*/
 SYSTEM_STATUS SD_INPOINT_DELAYER_Delay( ASMLIB_SD_EVENT *p_event,
										  SD_SHARED_SESSION *p_session,
										  uint32_t delay)
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
	SD_INPOINT_DELAYER_ENTRY* p_entry = NULL;
	SYSTEM_STATUS system_status;
	SYSTEMALARM_ALARM_INFO    info;

	DIAG_DECLARE_FUNCTION("SD_INPOINT_DELAYER_Delay");
	
	ASM_LOG_LOW_REPORT_3( "session:%p, delay (milli):%u, event:%p",
		 p_session, delay, p_event);
	SD_COMMON_PRINT_SESSIONS(p_session,SD_GetMaxAsmlibSessionsInSharedSession())

	ASM_LOG_LOW_REPORT_2( "session:%p, shortened delay (milli):%u", p_session, delay);
	
	/* find new entry */
	p_entry = SdipdAllocateEntry();
	if (!p_entry) {
		stat = ASM_COMMON_STATUS_FAILURE;
		ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));
	}

	/* save variables */
	p_entry->p_event = p_event;
	p_entry->p_session = p_session;

	/* set alarm for delaying in point */
	info.alarm_data.rel_info.callback = SdipdAlarmCb;
	info.alarm_data.rel_info.timeout = delay;
	info.alarm_data.rel_info.is_repeating = false;
	/*info.alarm_data.rel_info.user_data = (uint32_t)p_session; */
	info.is_absolute = false;
	system_status = SYSTEMALARM_Set (&info, &(p_entry->alarm));
	stat = (system_status==SYSTEMALARM_STATUS_OK) ? ASM_COMMON_STATUS_OK : ASM_COMMON_STATUS_FAILURE;

	ASM_LOG_LOW_REPORT_4( "Set alarm. sys_stat:0x%x, alarm:%d, delay:%u, session:%p", 
		system_status, &(p_entry->alarm), delay, p_entry->p_session);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));

	

ASM_EXIT_POINT
	return stat;
}
/*===========================================================================*/
 SYSTEM_STATUS SD_INPOINT_DELAYER_Cancel(const SD_SHARED_SESSION *p_session) 
{
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
	SD_INPOINT_DELAYER_ENTRY* p_entry = NULL;
	int zero=0;

	DIAG_DECLARE_FUNCTION("SD_INPOINT_DELAYER_Cancel");

	ASM_LOG_LOW_REPORT_1("Cancel session:%p", p_session);
	if (!p_session) {
		ASM_LOG_LOW_REPORT_1("Already canceled session:%p", p_session);
		ASM_JMP_GO_S(zero);
	}
	SD_COMMON_PRINT_SESSIONS(p_session,SD_GetMaxAsmlibSessionsInSharedSession())

    /* find entry */
	p_entry = SdipdFindBySession(p_session);
	if (!p_entry) {
		/* not an error case, alarm has been cleared already */
		ASM_LOG_LOW_REPORT_1( "Already canceled session:%p", p_session);
		ASM_JMP_GO_S(zero);
	}

	/* clear alarm and event */
	ASM_LOG_LOW_REPORT_2( "Cancelling alarm:%p, event:%p", &p_entry->alarm, p_entry->p_event);

    (void)SYSTEMALARM_Cancel(p_entry->alarm);

	stat = SD_SHARED_SESSION_ReleaseEventBuffer(p_entry->p_session, p_entry->p_event);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));

	/* clear entry */
	SdipdClearEntry(p_entry);

ASM_EXIT_POINT
	return stat;
}
 /*===========================================================================*/
 SYSTEM_STATUS SD_INPOINT_DELAYER_TriggerPendingDelay(const SD_SHARED_SESSION *p_session) 
 {
     SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;
     SD_REQUEST  req;
     SD_INPOINT_DELAYER_ENTRY* p_entry = NULL;
     int zero=0;

     DIAG_DECLARE_FUNCTION("SD_INPOINT_DELAYER_TriggerPendingDelay");

     ASM_ERR_GO(p_session!=NULL);
     ASM_LOG_LOW_REPORT_1("Triggering session:%d", p_session->shared_session_handle);
     
     /* find entry */
     p_entry = SdipdFindBySession(p_session);
     if (!p_entry) {
         /* not an error case, alarm has been cleared already */
         ASM_LOG_LOW_REPORT_1( "Already cancelled session:%p", p_session);
         ASM_JMP_GO_S(zero);
     }

     ASM_LOG_LOW_REPORT_1( "cancelling inpoint alarm:%d", p_entry->alarm);
     stat=SYSTEMALARM_Cancel(p_entry->alarm);
     stat = ASM_COMMON_STATUS_OK; /* nothing to do if failed */

     req.tag = E_SD_REQ_INPOINT_ALARM;
     req.params.inpoint_alarm.p_alarm = p_entry->alarm;

     ASM_ERR_OK_GO(SD_REACTOR_CallMeNow(ReactorCallback, NULL, &req, sizeof(req)));

     ASM_EXIT_POINT

     ASM_LOG_LOW_REPORT_1( "End. stat=0x%x", stat);
     return stat;

 }
/*===========================================================================*/
 bool SD_INPOINT_DELAYER_IsPending( const SD_SHARED_SESSION *p_session)
{
	SD_INPOINT_DELAYER_ENTRY* p_entry = NULL;
	bool ret = false;

	DIAG_DECLARE_FUNCTION("SD_INPOINT_DELAYER_IsPending");
	
	p_entry = SdipdFindBySession(p_session);
	
	ret = p_entry ? true : false;

	ASM_LOG_LOW_REPORT_2( "isPending(%d), session:%p", ret, p_session);

	return ret;
}
/*===========================================================================*/
static void SdipdClearEntry(SD_INPOINT_DELAYER_ENTRY *p_entry) {
	memset((void*)p_entry, 0, sizeof(*p_entry));
	p_entry->is_valid = false;
}
/*===========================================================================*/
static SD_INPOINT_DELAYER_ENTRY* SdipdFindByAlarm(SYSTEMALARM_ALARM_HANDLE p_alarm/*ALARM_REL *p_alarm*/)
{
	int i = 0;
	SD_INPOINT_DELAYER_ENTRY* p_entry = NULL;
	
	for (i=0; i<SD_INPOINT_DELAYER_MAX_ENTRIES; i++) {
		if (Entries[i].alarm == p_alarm) {
			p_entry = &Entries[i];
			break;
		}
	}
    return p_entry;
}
/*===========================================================================*/
static SD_INPOINT_DELAYER_ENTRY* SdipdFindBySession(const SD_SHARED_SESSION *p_session)
{
	int i = 0;
	SD_INPOINT_DELAYER_ENTRY* p_entry = NULL;
	
	for (i=0; i<SD_INPOINT_DELAYER_MAX_ENTRIES; i++) {
		if (Entries[i].p_session == p_session) {
			p_entry = &Entries[i];
			break;
		}
	}
    return p_entry;
}
/*===========================================================================*/
static SD_INPOINT_DELAYER_ENTRY* SdipdAllocateEntry(void)
{
	int i = 0;
	SD_INPOINT_DELAYER_ENTRY* p_entry = NULL;
	
	for (i=0; i<SD_INPOINT_DELAYER_MAX_ENTRIES; i++) {
		if (Entries[i].is_valid == false) {
			p_entry = &Entries[i];
			p_entry->is_valid = true;
			break;
		}
	}

    return p_entry;
}
/*===========================================================================*/
static void SdipdAlarmCb(SYSTEMALARM_ALARM_HANDLE handle,uint32_t user_data_handle)
{
	SD_REQUEST  req;

	DIAG_DECLARE_FUNCTION("SdipdAlarmCb");

	ASM_LOG_LOW_REPORT_1( "inpoint alarm:%d", handle);

	req.tag = E_SD_REQ_INPOINT_ALARM;
	req.params.inpoint_alarm.p_alarm = handle;
	
	ASM_ERR_OK_GO(SD_REACTOR_CallMeNow(ReactorCallback, NULL, &req, sizeof(req)));

	ASM_EXIT_POINT
	
	return;
}
/*===========================================================================*/
static void ReactorCallback( SD_REACTOR_NFY_DATA nfy_data)
{
    SD_REQUEST         *p_req = NULL;
	SD_INPOINT_DELAYER_ENTRY* p_entry = NULL;
	SYSTEMALARM_ALARM_HANDLE p_alarm;
	SYSTEM_STATUS stat = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("ReactorCallback");

    /* sanity checks */
    ASM_ERR_CHECK_RAISE((nfy_data.type == E_SD_REACTOR_NFY_TYPE_NFY_REQUESTED),stat,ASM_COMMON_STATUS_FAILURE);
    ASM_ERR_CHECK_RAISE((nfy_data.data.nfy_requested_data.arg_size == sizeof(SD_REQUEST)),stat,ASM_COMMON_STATUS_FAILURE);
	p_req = (SD_REQUEST*)nfy_data.data.nfy_requested_data.p_arg;
	ASM_ERR_CHECK_RAISE((p_req->tag == E_SD_REQ_INPOINT_ALARM),stat,ASM_COMMON_STATUS_FAILURE);

	/* find entry */
	p_alarm = p_req->params.inpoint_alarm.p_alarm;
	p_entry = SdipdFindByAlarm(p_alarm);
	
	if (!p_entry) {
		ASM_LOG_WARNING_1( "alarm:%d not found. skipping", p_alarm);
        ASM_JMP_GO_S(p_entry);
	}

	/* raise delayed inpoint event */
	ASM_LOG_LOW_REPORT_1( "Raising inpoint event. session:%p. Signal-->", p_entry->p_session);
	SD_COMMON_PRINT_SESSIONS(p_entry->p_session,SD_GetMaxAsmlibSessionsInSharedSession())
	ASMLIB_SD_PRINT_EXTERNAL_SIGNAL_DATA((&(p_entry->p_event->signaling_data_to_raise.signaling_data_ext)))/*lint !e946 pointer arithmetics and relations inside one buffer - is allowed */ 
	stat = SD_SHARED_SESSION_RaiseSignalingData(
		p_entry->p_session,
		p_entry->p_event,
		ASM_COMMON_STATUS_OK);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));

	/* call index module "new_splice_event" */
	/* match_id=p_splice_event->specific_id[0].id */
	stat = SD_INDEX_NewSplice(p_entry->p_session,
		p_entry->p_event->signaling_data.p_splice_event,
		p_entry->p_event->signaling_data.p_splice_event->specific_id[0].id);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(stat));

	/* clear entry */
	SdipdClearEntry(p_entry);

ASM_EXIT_POINT

	return;

}
/*===========================================================================*/
