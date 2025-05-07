/*****************************************************************************
 * File Name : mhc_mock_internal.h
 * Purpose   : Contains internal function decleration for MHC MOCK
 *
 *****************************************************************************/
#ifndef __INC_MHC_MOCK_INT__
#define __INC_MHC_MOCK_INT__

#include "apimhc.h"
#include "memman_api.h"
#include "systemalarm.h"

/* DIAG LOG for MHC MOCK */
#ifdef MOCK_MHC_LOG
#define MOCK_MHC_LOG_DECLARE_FN(function)		DIAG_DECLARE_FUNCTION(function)
#define MOCK_MHC_LOG_FN_ENTRY()					DIAG_LOG_FN_ENTRY(MOCK_MHC_LOG_ID)
#define MOCK_MHC_LOG_FN_EXIT(status)			DIAG_LOG_FN_EXIT(MOCK_MHC_LOG_ID, status)
#define MOCK_MHC_LOG_INFO(message)				DIAG_LOG_INFO(MOCK_MHC_LOG_ID, message)
#define MOCK_MHC_LOG_ERR(message)				DIAG_LOG_ERROR(MOCK_MHC_LOG_ID, message)
#else
#define MOCK_MHC_LOG_DECLARE_FN(function)
#define MOCK_MHC_LOG_FN_ENTRY()
#define MOCK_MHC_LOG_FN_EXIT(status)
#define MOCK_MHC_LOG_INFO(message)
#define MOCK_MHC_LOG_ERR(message)
#endif

#define MOCK_MHC_LOG_ID    						g_mock_mhc_logging_id /* log id for DIAG LOG */
extern uint32_t g_mock_mhc_logging_id;

#define MOCK_MHC_STATUS_OK						(0x00) /* MHC MOCK ok status */
#define MOCK_MHC_STATUS_NOT_OK					(0x01) /* MHC MOCK not ok status */
#define MOCK_MHC_STATUS_ALREADY_INITIALIZED		(0x02) /* MHC MOCK already initalized */
#define MOCK_MHC_STATUS_UNINITILIZED			(0x03) /* MHC MOCK uninitialized */




typedef uint32_t MOCK_MHC_STATUS;


/* common list for payload to be posted to MHSI */
typedef struct MOCK_MHC_PAYLOAD_CFG
{
	uint32_t			event_id;		/* event id */
	uint32_t			version_no;		/* module version no */
	MHC_API_HANDLE		module_handle;	/* module handle */
	MHC_API_STATUS		status;			/* api status as a payload */
	SYSTEMALARM_ALARM_HANDLE  alarm_handle;
	MHC_API_MEDIA_CONNECTION mediaconn_handle;
}MOCK_MHC_PAYLOAD_CFG;


/* common list of events and payload to be posted to MHSI */
typedef struct MOCK_MHC_EVENT_LIST_TO_POST
{
	uint16_t					cfg_type;		/* cfg item for all MHC api's */
	SYSTEMALARM_ALARM_HANDLE	a_handle;		/* alarm handle */
	uint32_t					indx;			/* currently not used */
	bool						used;			/* flag for event read in global array of MOCK_MHC_EVENT_LIST_TO_POST */
	MOCK_MHC_PAYLOAD_CFG		payload_cfg;	/* payload struct to be posted to MHSI */
}MOCK_MHC_EVENT_LIST_TO_POST;


/* malloc callback for MOCK_MHC_Task_Create() in SYSTEMUTIL_CTX_ContextCreate() */
void *MOCK_MHC_MallocCallback(uint32_t size);

/* free callback for MOCK_MHC_Task_Create() in SYSTEMUTIL_CTX_ContextCreate() */
MOCK_MHC_STATUS MOCK_MHC_FreeCallback(void *ptr);

/* Handling of Event posting to MOCK_MHC_Task */
MOCK_MHC_STATUS MOCK_MHC_PostEventToMockMhcTask(uint32_t event,
												const void* payload,
												uint32_t payload_length);

/* Updates the listener from MHC_API_CLIENT_CreateClient() */
void MOCK_MHC_UpdateClientListener(MHC_API_CLIENT_LISTENER listener);

/* Get the listener updated from MOCK_MHC_UpdateClientListener() */
MHC_API_CLIENT_LISTENER MOCK_MHC_GetClientListener(void);

/* Get the handle recieved from after creating the client */
MHC_API_HANDLE MOCK_MHC_GetUniqueClientHandle(void);

/* Get the handle recieved from after creating the session */
MHC_API_HANDLE MOCK_MHC_GetUniqueSessionHandle(void);

/* Get the module information based on module name */
MOCK_MHC_STATUS MOCK_MHC_GetModInfoByName(
											uint8_t *		mod_name,
											MHC_API_HANDLE *mod_handle,
											uint32_t *		mod_ver,
											uint16_t *		mod_index,
											uint32_t *		event_id,
											uint32_t *		delay_in_ms);

/* Get the module information based on index from global list */
void MOCK_MHC_GetModInfoByIndex(uint16_t		mod_index,
								uint8_t *		mod_name,
								MHC_API_HANDLE *mod_handle,
								uint32_t *		mod_ver);

/* set the alarm */
SYSTEM_STATUS MOCK_MHC_SetAlarmAndPayload(
								uint16_t				cfg_type,
								uint32_t				ev_ct,
								SYSTEMALARM_Callback	alarm_callback_func_ptr,
								uint32_t				time_out_in_msecs,
								MOCK_MHC_PAYLOAD_CFG	payload_cfg,
								uint32_t				user_data);

/* alarm callback function */
void MOCK_MHC_AlarmCallbackFunc(
						SYSTEMALARM_ALARM_HANDLE	alarm_handle,
						uint32_t					user_data_handle);

/* Get event payload info based on Alarm handle */
MOCK_MHC_STATUS MOCK_MHC_GetEvPLInfoByAlarmHandle(
									SYSTEMALARM_ALARM_HANDLE	alarm_handle,
									uint32_t					user_data,
									uint16_t *					cfg_type,
									MOCK_MHC_PAYLOAD_CFG *		payload_cfg,
									bool                        remove_handle);

#endif /* __INC_MHC_MOCK_INT__ */

