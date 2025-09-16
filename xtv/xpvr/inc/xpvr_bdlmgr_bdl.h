#ifndef _XPVR_BDLMGR_BDL_H_
#define _XPVR_BDLMGR_BDL_H_

/* params sent to BDLM when notifiyng it about change in CE A/V content status */
typedef struct _XPVR_BDLMGR_CE_CONTENT_PARAMS {
	XCONNECTION xconn;
	XPROGRAM_ID programID;
	XULONG contentID;
	XPVR_BDL_CE_AV_CONTENT_STATUS type; /* new CE status */
	CHUNKSTAT_CHUNK_STATE chunk_state; /* relevant only for type=XPVR_BDL_CE_AV_CONTENT_STATUS_STOPPED/XPVR_BDLMGR_AV_CONTENT_CE_COMPLETED */
} XPVR_BDLMGR_CE_CONTENT_PARAMS;

/* parameters for management of BDLM<->XPVR sessions */
typedef struct _XPVR_BDLMGR_SESSION_PARAMS {
	XPVR_BDL_HANDLE xpvr_bdl_te_handle;
	XCONNECTION xconn;
	XPROGRAM_ID program_id;
	XPVR_BDLMGR_SESSION_ACTION session_action; /* used in XPVR_BDLMGR_SessionNfy only (sent by XPVR) */
} XPVR_BDLMGR_SESSION_PARAMS;

/* callback function for notifying BDLMan about change in A/V content aquisition status */
typedef void (*XPVR_BDLMGR_ContentStatusNfy)(_in_ XPVR_BDLMGR_CE_CONTENT_PARAMS *params);				   
/* callback function for notifications for managing sessions with BDLM */
typedef void (*XPVR_BDLMGR_SessionNfy)(_in_ XPVR_BDLMGR_SESSION_PARAMS *params);
/* callback function to request BDLM about A/V content status in catalog */
typedef void (*XPVR_BDLMGR_IsAVContentCompleted)(_in_ XPROGRAM_ID prog_id, _out_ XBOOL *is_completed);
/* callback function to request BDLM about final CE content status */
typedef void (*XPVR_BDLMGR_GetCERecordingStatus)(_in_ XPROGRAM_ID prog_id, _out_ XPVR_BDLMGR_CE_RECORDING_STATUS *ce_rec_status);

/* called by BDLM for sending notifications about BDLM<->XPVR sessions */
PUBFUNC XSTATUS XPVR_BDLMGR_ChangeSessionStatus(_in_ XPVR_BDL_HANDLE xpvr_bdl_te_handle, _in_ XPROGRAM_ID program_id, _in_ XPVR_BDLMGR_SESSION_STATUS session_status);
/* called in init time by BDLM */
/* registration for callback functions for managing notifications from XPVR to BDLM */
PUBFUNC XSTATUS XPVR_BDLMGR_RegisterNfy(_in_ XPVR_BDLMGR_ContentStatusNfy content_stat_nfy_func, 
									 _in_ XPVR_BDLMGR_SessionNfy session_nfy_func);
/* called in init time by BDLM */
/* registration for callback functions for managing requests of XPVR from BDLM */
PUBFUNC XSTATUS XPVR_BDLMGR_RegisterStatusClbk(_in_ XPVR_BDLMGR_IsAVContentCompleted is_av_content_completed_func,
									 _in_ XPVR_BDLMGR_GetCERecordingStatus get_ce_rec_func);
									 

#endif /* _XPVR_BDLMGR_BDL_H_ */
