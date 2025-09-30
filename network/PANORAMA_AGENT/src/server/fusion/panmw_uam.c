/*
   Copyright (c) NDS Limited 2009

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
 */

#include "pan_common.h"
#include "panmw_common.h"
#include "panmw.h"
#include "pan_utils.h"
#include "uam_client_api.h"
#include "panos.h"
#include "panmw.h"
#include "pan_params.h"
#include "panorama_agent.h"
#include "panorama_mwf_debug.h"
#include "panorama_mwf_common.h"
#include "panorama_mwf.h"
#include "pan_db.h"
#include "pan_tracker.h"
#include "pan_utils.h"

#include "system_exception.h"
#include <string.h>

static unsigned char s_uam_osd_client_handle;
static unsigned char s_uam_vod_client_handle;
static unsigned char s_uam_recording_client_handle;
static unsigned char s_uam_system_client_handle;
static void PANORAMA_MWF_UAM_OSD_Listener(UAM_API_PARAM_DATA_HANDLE  payload_handle, UAM_API_EVENT_TYPE ev_type);
static void PANORAMA_MWF_UAM_Recording_Listener(UAM_API_PARAM_DATA_HANDLE  payload_handle, UAM_API_EVENT_TYPE ev_type);
static void PANORAMA_MWF_UAM_VOD_Listener(UAM_API_PARAM_DATA_HANDLE  payload_handle, UAM_API_EVENT_TYPE ev_type);
static void PANORAMA_MWF_UAM_SYSTEM_Listener(UAM_API_PARAM_DATA_HANDLE  payload_handle, UAM_API_EVENT_TYPE ev_type);
static void PANORAMA_MWF_UAM_VOD_HandleNewVOD(UAM_API_PARAM_DATA_HANDLE payload_handle);
static void PANORAMA_MWF_UAM_VOD_HandleDoneVOD(UAM_API_PARAM_DATA_HANDLE payload_handle);
static void PANORAMA_MWF_UAM_VOD_HandleVODStatus(UAM_API_PARAM_DATA_HANDLE payload_handle);
static void PANORAMA_MWF_UAM_VOD_HandleVODPlayStart(UAM_API_PARAM_DATA_HANDLE payload_handle);
static char *PAN_PARAM_TYPE2STR_Exception(SYSTEM_EXCEPTION_Type exception_type);

extern PANOS_LOG_segHandle_t seg_pan_tracker;

#define MAX_DESC_STRING_LEN (256U)
#define MAX_NUM_TUNERS (6U)

typedef struct PAN_VodEventTag {
	char session_id[MAX_DESC_STRING_LEN];
	char assetID[MAX_DESC_STRING_LEN];
	char assetTitle[MAX_DESC_STRING_LEN];
	char SRMHostAddress[MAX_DESC_STRING_LEN];
	char serviceGroupID[MAX_DESC_STRING_LEN];
	char VODPumpHostAddress[MAX_DESC_STRING_LEN];
	char VODServiceURI[MAX_DESC_STRING_LEN];
	PANMW_TRACKER_VodSessionData sessionData;
} PAN_VodEvent;

static PAN_VodEvent vodEvents[MAX_NUM_TUNERS];

static SYSTEM_STATUS PAN_UAM_ReadVODPBag(UAM_API_PARAM_DATA_HANDLE  payload_handle, PAN_VodEvent * event);
static void PAN_UAM_mergeVodEvent(PAN_VodEvent *to, const PAN_VodEvent *from);

SYSTEM_STATUS PANMW_UAM_Init(void)
{
	SYSTEM_STATUS sysStat = PANORAMA_AGENT_STATUS_OK;

	PANOS_DECLARE_FUNCTION("PANMW_UAM_Init");
	memset(&(vodEvents),0,sizeof(vodEvents));

	PANOS_LOG_FN_ENTRY();

	sysStat = UAM_API_RegisterClient(&s_uam_osd_client_handle, (void*)&PANORAMA_MWF_UAM_OSD_Listener, UAM_API_DATA_CLIENTS_MSG_OSDS);
	if ( !SYSTEM_STATUS_IS_OK(sysStat) )
	{
		PANOS_LOG_ERROR("UAM_API_RegisterClient() failed: status = 0x%x", sysStat);
		sysStat= PANORAMA_AGENT_STATUS_FAILURE;
	}
	if (SYSTEM_STATUS_IS_OK(sysStat)){
		sysStat = UAM_API_RegisterClient(&s_uam_vod_client_handle, (void*)&PANORAMA_MWF_UAM_VOD_Listener, UAM_API_DATA_CLIENTS_MSG_VOD);
		if ( !SYSTEM_STATUS_IS_OK(sysStat) )
		{
			PANOS_LOG_ERROR("UAM_API_RegisterClient() failed: status = 0x%x", sysStat);
			sysStat= PANORAMA_AGENT_STATUS_FAILURE;
		}
	}
	if (SYSTEM_STATUS_IS_OK(sysStat)){
		sysStat = UAM_API_RegisterClient(&s_uam_recording_client_handle, (void*)&PANORAMA_MWF_UAM_Recording_Listener, UAM_API_DATA_CLIENTS_MSG_RECORDING);
		if ( !SYSTEM_STATUS_IS_OK(sysStat) )
		{
			PANOS_LOG_ERROR("UAM_API_RegisterClient() failed: status = 0x%x", sysStat);
			sysStat= PANORAMA_AGENT_STATUS_FAILURE;
		}
	}
	if (SYSTEM_STATUS_IS_OK(sysStat))
	{
		sysStat = UAM_API_RegisterClient(&s_uam_system_client_handle, (void*)&PANORAMA_MWF_UAM_SYSTEM_Listener, UAM_API_DATA_CLIENTS_MSG_SYSTEM_FAILURES);
		if ( !SYSTEM_STATUS_IS_OK(sysStat) )
		{
			PANOS_LOG_ERROR("UAM_API_RegisterClient() failed: status = 0x%x", sysStat);
			sysStat= PANORAMA_AGENT_STATUS_FAILURE;
		}
	}

	if ( SYSTEM_STATUS_IS_OK(sysStat) )
	{
		sysStat = PANORAMA_AGENT_STATUS_OK;
	}
	return sysStat;
}

void PANMW_UAM_Term(void)
{
	SYSTEM_STATUS sysStat = PANORAMA_AGENT_STATUS_OK;

	PANOS_DECLARE_FUNCTION("PANORAMA_MWF_Terminate");

	PANOS_LOG_FN_ENTRY();


	sysStat = UAM_API_UnRegisterClient(s_uam_recording_client_handle);
	if ( !SYSTEM_STATUS_IS_OK(sysStat) )
	{
		PANOS_LOG_ERROR("PREFS_API_TERMINAL_DeregisterHdmiStateListener() failed: status = 0x%x", sysStat);
		sysStat= PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
	}
	sysStat = UAM_API_UnRegisterClient(s_uam_system_client_handle); E_WARN_STAT(sysStat);
	if ( !SYSTEM_STATUS_IS_OK(sysStat) )
	{
		PANOS_LOG_ERROR("PREFS_API_TERMINAL_DeregisterHdmiStateListener() failed: status = 0x%x", sysStat);
		sysStat= PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
	}
	sysStat = UAM_API_UnRegisterClient(s_uam_vod_client_handle);
	if ( !SYSTEM_STATUS_IS_OK(sysStat) )
	{
		PANOS_LOG_ERROR("PREFS_API_TERMINAL_DeregisterHdmiStateListener() failed: status = 0x%x", sysStat);
		sysStat= PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
	}
	sysStat = UAM_API_UnRegisterClient(s_uam_osd_client_handle);
	if ( !SYSTEM_STATUS_IS_OK(sysStat) )
	{
		PANOS_LOG_ERROR("PREFS_API_TERMINAL_DeregisterHdmiStateListener() failed: status = 0x%x", sysStat);
		sysStat= PANORAMA_AGENT_STATUS_FAILED_TO_RETRIEVE_DATA;
	}
}

static void PANORAMA_MWF_UAM_OSD_Listener(UAM_API_PARAM_DATA_HANDLE  payload_handle, UAM_API_EVENT_TYPE ev_type)
{
	UAM_API_DESCRIPTOR_NAME des_name;
	unsigned short des_len;
	char *des_data;
	char osdId[MAX_DESC_STRING_LEN];
	SYSTEM_STATUS stat;
	PANMW_TRACKER_OSDData data;
	PANOS_DECLARE_FUNCTION("PANORAMA_MWF_UAM_OSD_Listener");
	PANOS_LOG_FN_ENTRY();
	data.OSDID = osdId;
	stat = UAM_API_ParamData_OpenPayload(payload_handle);
	E_WARN_STAT(stat);
	stat = UAM_API_ParamData_ReadDescriptor(payload_handle, &des_name, &des_len, &des_data);
	E_WARN_STAT(stat);
	PANOS_LOG_ASSERT(des_len<MAX_DESC_STRING_LEN);
	strncpy(osdId, des_data, des_len);
	osdId[des_len]=0;
	stat = UAM_API_ParamData_ReadDescriptor(payload_handle, &des_name, &des_len, &des_data);
	if (stat!=UAM_API_STATUS_END_OF_PAYLOAD)
	{
		PANOS_LOG_WARN("Unexpected descriptor %d", des_name);
	}
	PANMW_TRACKER_ReportOSD(&data);
	stat = UAM_API_ParamData_ClosePayload(payload_handle);
	E_WARN_STAT(stat);
}

static void PAN_UAM_mergeVodEvent(PAN_VodEvent *to, const PAN_VodEvent *from)
{
	to->sessionData.CAFailureCount += from->sessionData.CAFailureCount;
	to->sessionData.descramblingFailureCount += from->sessionData.descramblingFailureCount;
	to->sessionData.descramblingSuccessCount += from->sessionData.descramblingSuccessCount;
	to->sessionData.ECMFileFailureCount += from->sessionData.ECMFileFailureCount;
	to->sessionData.pumpFailureCount += from->sessionData.pumpFailureCount;
	to->sessionData.sessionSetupFailureCount += from->sessionData.sessionSetupFailureCount;
	to->sessionData.sessionSetupSuccessCount += from->sessionData.sessionSetupSuccessCount;
	to->sessionData.tuningFailureCount += from->sessionData.tuningFailureCount;
	if (0!=from->sessionData.assetID[0])
	{
		strcpy(to->assetID, from->assetID);
		to->sessionData.assetID=to->assetID;
	}
	if (0!=from->sessionData.assetTitle[0])
	{
		strcpy(to->assetTitle, from->assetTitle);
		to->sessionData.assetTitle=to->assetTitle;
	}
	if (0!=from->sessionData.security[0])
	{
		to->sessionData.security=from->sessionData.security;
	}
	if (0!=from->sessionData.SRMHostAddress[0])
	{
		strcpy(to->SRMHostAddress, from->SRMHostAddress);
		to->sessionData.SRMHostAddress=to->SRMHostAddress;
	}
	if (0!=from->sessionData.VODPumpHostAddress[0])
	{
		strcpy(to->VODPumpHostAddress, from->VODPumpHostAddress);
		to->sessionData.VODPumpHostAddress=to->VODPumpHostAddress;
	}
	if (0!=from->sessionData.VODServiceURI[0])
	{
		strcpy(to->VODServiceURI, from->VODServiceURI);
		to->sessionData.VODServiceURI=to->VODServiceURI;
	}
	if (0!=from->sessionData.serviceGroupID[0])
	{
		strcpy(to->serviceGroupID, from->serviceGroupID);
		to->sessionData.serviceGroupID=to->serviceGroupID;
	}
}

static void PANORAMA_MWF_UAM_VOD_HandleVODStatus(UAM_API_PARAM_DATA_HANDLE payload_handle)
{
	SYSTEM_STATUS stat;
	PAN_VodEvent vodEvent;

	PANOS_DECLARE_FUNCTION("PANORAMA_MWF_UAM_VOD_HandleVODStatus");
	memset(&vodEvent,0,sizeof(vodEvent));

	stat=PAN_UAM_ReadVODPBag(payload_handle, &vodEvent);
	E(stat);

	if (!strcmp(vodEvent.session_id, UAM_API_INVALID_SRM_SESSION_ID))
	{
		vodEvent.sessionData.status = PANMW_TRACKER_VodSessionStatus_Failure;
		PANOS_LOG_INFO("Failure on invalid session ID");
		PANMW_TRACKER_ReportVodSession(&(vodEvent.sessionData));
	}
	else
	{
		unsigned int i = 0U;
		for (i = 0; strcmp(vodEvents[i].session_id,vodEvent.session_id); i++)
		{
			E_CND(i<(sizeof(vodEvents)/sizeof(vodEvents[0])-1));
		}
		PAN_UAM_mergeVodEvent(&vodEvents[i], &vodEvent);
		PANOS_LOG_INFO("Status update on vod %s (%d)", vodEvents[i].session_id, i);
	}
E_EXIT:
	return;
}

static void PANORAMA_MWF_UAM_VOD_HandleVODPlayStart(UAM_API_PARAM_DATA_HANDLE payload_handle)
{
	unsigned int i;
	SYSTEM_STATUS stat;
	PAN_VodEvent vodEvent;

	PANOS_DECLARE_FUNCTION("PANORAMA_MWF_UAM_VOD_HandleVODPlayStart");
	memset(&vodEvent,0,sizeof(vodEvent));

	stat=PAN_UAM_ReadVODPBag(payload_handle, &vodEvent);
	E(stat);

	for (i = 0U; strcmp(vodEvents[i].session_id,vodEvent.session_id); i++)
	{
		E_CND(i<(sizeof(vodEvents)/sizeof(vodEvents[0])- 1));
	}
	PAN_UAM_mergeVodEvent(&vodEvents[i], &vodEvent);
	PANOS_LOG_INFO("Play started on vod %s (%d)", vodEvents[i].session_id, i);
	vodEvents[i].sessionData.playStarted=true;
E_EXIT:
	return;
}

static void PANORAMA_MWF_UAM_VOD_HandleDoneVOD(UAM_API_PARAM_DATA_HANDLE payload_handle)
{
	unsigned int i;
	SYSTEM_STATUS stat;
	PAN_VodEvent vodEvent;
	memset(&vodEvent,0,sizeof(vodEvent));
	PANOS_DECLARE_FUNCTION("PANORAMA_MWF_UAM_VOD_HandleDoneVOD");

	stat=PAN_UAM_ReadVODPBag(payload_handle, &vodEvent);
	E(stat);

	for (i = 0; strcmp(vodEvents[i].session_id,vodEvent.session_id); i++)
	{
		E_CND(i<(sizeof(vodEvents)/sizeof(vodEvents[0])-1));
	}
	PAN_UAM_mergeVodEvent(&vodEvents[i], &vodEvent);
	PANOS_LOG_INFO("Session done on vod %s (%d)", vodEvents[i].session_id, i);
	vodEvents[i].sessionData.endTime = PANOS_TIME_GetTime();
	if ((!vodEvents[i].sessionData.playStarted) ||
		0U!=vodEvents[i].sessionData.CAFailureCount ||
		0U!=vodEvents[i].sessionData.descramblingFailureCount ||
		0U!=vodEvents[i].sessionData.sessionSetupFailureCount ||
		0U!=vodEvents[i].sessionData.pumpFailureCount ||
		0U!=vodEvents[i].sessionData.tuningFailureCount)
	{
		vodEvents[i].sessionData.status = PANMW_TRACKER_VodSessionStatus_Failure;
	}
	else
	{
		vodEvents[i].sessionData.status = PANMW_TRACKER_VodSessionStatus_Success;
	}
	PANMW_TRACKER_ReportVodSession(&(vodEvents[i].sessionData));
	memset(&(vodEvents[i]),0,sizeof(vodEvents[i]));
E_EXIT:
	stat=UAM_API_ParamData_ClosePayload(payload_handle);
	return;
}

static SYSTEM_STATUS PAN_UAM_ReadVODPBag(UAM_API_PARAM_DATA_HANDLE  payload_handle, PAN_VodEvent * event)
{
	SYSTEM_STATUS stat;
	UAM_API_DESCRIPTOR_NAME des_name;
	unsigned short des_len;
	char* des_data;
	PANOS_DECLARE_FUNCTION("PAN_UAM_ReadVODPBag");
	PANOS_LOG_FN_ENTRY();

	memset(event,0,sizeof(PAN_VodEvent));
	event->sessionData.assetID = event->assetID;
	event->sessionData.assetTitle = event->assetTitle;
	event->sessionData.SRMHostAddress = event->SRMHostAddress;
	event->sessionData.VODPumpHostAddress = event->VODPumpHostAddress;
	event->sessionData.VODServiceURI = event->VODServiceURI;
	event->sessionData.serviceGroupID = event->serviceGroupID;
	event->sessionData.security = "";

	stat = UAM_API_ParamData_OpenPayload(payload_handle);
	E(stat);
	while (stat==UAM_API_STATUS_OK)
	{
		stat=UAM_API_ParamData_ReadDescriptor(payload_handle, &des_name, &des_len, &des_data);
		PANOS_LOG_ASSERT(des_len<MAX_DESC_STRING_LEN);
		if (stat==UAM_API_STATUS_OK)
		{
			switch(des_name)
			{
				case UAM_API_DESC_SRM_SESSION_ID: PANOS_SEG_INFO(seg_pan_tracker, "Recieved UAM_API_DESC_SRM_SESSION_ID");
					strncpy(event->session_id, des_data, des_len);
					event->session_id[des_len]=0;
					event->sessionData.SRMSessionID = event->session_id;
					break;
				case UAM_API_DESC_VOD_CONTENT_ID: PANOS_SEG_INFO(seg_pan_tracker, "Recieved UAM_API_DESC_VOD_CONTENT_ID");
					strncpy(event->assetID, des_data, des_len);
					event->assetID[des_len]=0;
					event->sessionData.assetID = event->assetID;
					break;
				case UAM_API_DESC_ASSET_TITLE: PANOS_SEG_INFO(seg_pan_tracker, "Recieved UAM_API_DESC_ASSET_TITLE");
					strncpy(event->assetTitle, des_data, des_len);
					event->assetTitle[des_len]=0;
					event->sessionData.assetTitle = event->assetTitle;
					break;
				case UAM_API_DESC_VOD_SERVICE_URI: PANOS_SEG_INFO(seg_pan_tracker, "Recieved UAM_API_DESC_VOD_SERVICE_URI");
					strncpy(event->VODServiceURI, des_data, des_len);
					event->VODServiceURI[des_len]=0;
					event->sessionData.VODServiceURI = event->VODServiceURI;
					break;
				case UAM_API_DESC_SRM_IP_ADDRESS: PANOS_SEG_INFO(seg_pan_tracker, "Recieved UAM_API_DESC_SRM_IP_ADDRESS");
					strncpy(event->SRMHostAddress, des_data, des_len);
					event->SRMHostAddress[des_len]=0;
					event->sessionData.SRMHostAddress = event->SRMHostAddress;
					break;
				case UAM_API_DESC_PUMP_IP_ADDRESS: PANOS_SEG_INFO(seg_pan_tracker, "Recieved UAM_API_DESC_PUMP_IP_ADDRESS");
					strncpy(event->VODPumpHostAddress, des_data, des_len);
					event->VODPumpHostAddress[des_len]=0;
					event->sessionData.VODPumpHostAddress = event->VODPumpHostAddress;
					break;
				case UAM_API_DESC_SECURITY_TYPE: 
					{
						PANOS_SEG_INFO(seg_pan_tracker, "Recieved UAM_API_DESC_SECURITY_TYPE");
						UAM_API_SECURITY_TYPE security_type = (UAM_API_SECURITY_TYPE)(*des_data);
						switch(security_type)
						{
							case UAM_API_SECURITY_TYPE_NONE: PANOS_SEG_INFO(seg_pan_tracker, "UAM_API_SECURITY_TYPE_NONE"); event->sessionData.security="None"; break;
							case UAM_API_SECURITY_TYPE_Macrovision: PANOS_SEG_INFO(seg_pan_tracker, "UAM_API_SECURITY_TYPE_Macrovision"); event->sessionData.security = "Macrovision"; break;
							default: PANOS_LOG_WARN("Unexpected security_type %d", security_type);break;
						}
					}
					break;
				case UAM_API_DESC_VOD_NODE_ID: PANOS_SEG_INFO(seg_pan_tracker, "Recieved UAM_API_DESC_VOD_NODE_ID");
					strncpy(event->serviceGroupID, des_data, des_len);
					event->serviceGroupID[des_len]=0;
					event->sessionData.serviceGroupID = event->serviceGroupID;
					break;



				case UAM_API_DESC_DESCRAMBLING_STATUS: 
					{
						PANOS_SEG_INFO(seg_pan_tracker, "Recieved UAM_API_DESC_DESCRAMBLING_STATUS");
						UAM_API_DESCRAMBLING_STATUS descrambling_status = (UAM_API_DESCRAMBLING_STATUS)(*des_data);
						if (descrambling_status==UAM_API_DESCRAMBLING_STATUS_SUCCEED)
						{
							event->sessionData.descramblingSuccessCount++;
						}
						else
						{
							E_CND(descrambling_status==UAM_API_DESCRAMBLING_STATUS_FAILURE);
							event->sessionData.descramblingFailureCount++;
						}
						break;
					}
				case UAM_API_DESC_SESSION_SETUP_STATUS: 
					{
						PANOS_SEG_INFO(seg_pan_tracker, "Recieved UAM_API_DESC_SESSION_SETUP_STATUS");
						UAM_API_SESSION_SETUP_STATUS session_setup_status = (UAM_API_SESSION_SETUP_STATUS)(*des_data);
						if (session_setup_status==UAM_API_SESSION_SETUP_STATUS_SUCCEED)
						{
							event->sessionData.sessionSetupSuccessCount++;
						}
						else
						{
							E_CND(session_setup_status==UAM_API_SESSION_SETUP_STATUS_FAILURE);
							event->sessionData.sessionSetupFailureCount++;
						}
						break;
					}
				case UAM_API_DESC_QAM_TUNING_STATUS: 
					{
						PANOS_SEG_INFO(seg_pan_tracker, "Recieved UAM_API_DESC_QAM_TUNING_STATUS");
						UAM_API_TUNING_STATUS qam_tuning_status = (UAM_API_TUNING_STATUS)(*des_data);
						if (qam_tuning_status==UAM_API_TUNING_STATUS_FAILED)
						{
							event->sessionData.tuningFailureCount++;
						}
						break;
					}
				case UAM_API_DESC_VOD_PUMP_STATUS: 
					{
						PANOS_SEG_INFO(seg_pan_tracker, "Recieved UAM_API_DESC_VOD_PUMP_STATUS");
						UAM_API_TUNING_STATUS pump_status = (UAM_API_TUNING_STATUS)(*des_data);
						if (pump_status==UAM_API_TUNING_STATUS_FAILED)
						{
							event->sessionData.pumpFailureCount++;
						}
						break;
					}
				case UAM_API_DESC_CA_STATUS: 
					{
						PANOS_SEG_INFO(seg_pan_tracker, "Recieved UAM_API_DESC_CA_STATUS");
						UAM_API_CA_STATUS ca_status = (UAM_API_CA_STATUS)(*des_data);
						if (ca_status == UAM_API_CA_STATUS_BLOCKED)
						{
							event->sessionData.CAFailureCount++;
						}
						break;
					}



				default: PANOS_LOG_WARN("Unexpected descriptor %d", des_name);break;
			}
		}
	}
	stat = UAM_API_ParamData_ClosePayload(payload_handle);
E_EXIT:
	PANOS_LOG_FN_EXIT(stat);
	return stat;
}

static void PANORAMA_MWF_UAM_VOD_HandleNewVOD(UAM_API_PARAM_DATA_HANDLE payload_handle)
{
	unsigned int i;
	SYSTEM_STATUS stat;
	PANOS_DECLARE_FUNCTION("PANORAMA_MWF_UAM_VOD_HandleNewVOD");
	for (i = 0U; i<sizeof(vodEvents)/sizeof(vodEvents[0]); i++)
	{
		if (vodEvents[i].session_id[0]==0)
		{
			break;
		}
	}
	E_CND(i<sizeof(vodEvents)/sizeof(vodEvents[0]));
	stat=PAN_UAM_ReadVODPBag(payload_handle, &(vodEvents[i]));
	E(stat);
	vodEvents[i].sessionData.startTime=PANOS_TIME_GetTime();
	PANOS_LOG_INFO("Session started on vod %s (%d)", vodEvents[i].session_id, i);
E_EXIT:
	return;
}

static void PANORAMA_MWF_UAM_VOD_Listener(UAM_API_PARAM_DATA_HANDLE  payload_handle, UAM_API_EVENT_TYPE ev_type)
{
	PANOS_DECLARE_FUNCTION("PANORAMA_MWF_UAM_VOD_Listener");

	switch(ev_type)
	{
		case UAM_API_EVENT_TYPE_SESSION_CREATE:
			PANORAMA_MWF_UAM_VOD_HandleNewVOD(payload_handle);
			break;
		case UAM_API_EVENT_TYPE_SESSION_DESTROY:
			PANORAMA_MWF_UAM_VOD_HandleDoneVOD(payload_handle);
			break;
		case UAM_API_EVENT_TYPE_DESCRAMBLING_STATUS:
		case UAM_API_EVENT_TYPE_VOD_SESSION_SETUP_STATUS:
		case UAM_API_EVENT_TYPE_VOD_QAM_TUNING_STATUS:
		case UAM_API_EVENT_TYPE_VOD_PUMP_STATUS:
		case UAM_API_EVENT_TYPE_CA_STATUS_CHANGED:
			PANORAMA_MWF_UAM_VOD_HandleVODStatus(payload_handle);
			break;
		case UAM_API_EVENT_TYPE_VOD_PLAY_START:
			PANORAMA_MWF_UAM_VOD_HandleVODPlayStart(payload_handle);
			break;
		default:
			PANOS_LOG_INFO("Unxpected uam event for a vod %d", ev_type);
			break;
	}
}

#define MAX_SIZE (des_len<sizeof(tmpString[0]) ? des_len : sizeof(tmpString[0]))

extern char *date_itoa_fmt(time_t cur_time, char *format, int local);
static void PANORAMA_MWF_UAM_Recording_Listener(UAM_API_PARAM_DATA_HANDLE  payload_handle, UAM_API_EVENT_TYPE ev_type)
{
	UAM_API_DESCRIPTOR_NAME des_name;
	unsigned short des_len;
	char* des_data;
	char tmpString[10][64];
	size_t numStrings = 0U;
	SYSTEM_STATUS stat;
	PANMW_TRACKER_RecordData recData;

	PANOS_DECLARE_FUNCTION("PANORAMA_MWF_UAM_Recording_Listener");
	memset(&recData, 0, sizeof(recData));
	memset(tmpString, 0, sizeof(tmpString));
	if (UAM_API_EVENT_TYPE_RECORDING==ev_type)
	{
		recData.status=PANMW_TRACKER_RecordStatus_Success;
	}
	else if (UAM_API_EVENT_TYPE_PARTIAL_RECORDING==ev_type)
	{
		recData.status=PANMW_TRACKER_RecordStatus_Partial;
	}
	else if( UAM_API_EVENT_TYPE_RECORDING_FAILED == ev_type)
	{
		recData.status=PANMW_TRACKER_RecordStatus_Failure;
	}
        else
        {
            PANOS_LOG_INFO("Reported event is irrelevant for PANORAMA DVR activity: %d", ev_type);
            E_GO;
        }
	stat = UAM_API_ParamData_OpenPayload(payload_handle);
	E_WARN_STAT(stat);
	while (stat==UAM_API_STATUS_OK)
	{
		stat=UAM_API_ParamData_ReadDescriptor(payload_handle, &des_name, &des_len, &des_data);
		if (stat==UAM_API_STATUS_OK)
		{
			switch(des_name)
			{
				case UAM_API_DESC_CHANNEL_NAME:
						recData.channelName = tmpString[numStrings];
						strncpy(tmpString[numStrings], des_data, MAX_SIZE);
						numStrings++;
						break;
				case UAM_API_DESC_EVENT_NAME:
						recData.eventName = tmpString[numStrings];
						strncpy(tmpString[numStrings], des_data, MAX_SIZE);
						numStrings++;
						break;
				case UAM_API_DESC_LOGICAL_CHANNEL_NUM:
						recData.logicalChannelNum = PAN_UTIL_GetSignedLongFromString(des_data);
						break;
				case UAM_API_DESC_EVENT_DURATION:
						recData.durationSec = PAN_UTIL_GetSignedLongFromString(des_data) / 1000;
						recData.durationSec = recData.durationSec > 0 ? recData.durationSec : 1;
						break;
				case UAM_API_DESC_EVENT_FILE_SIZE:
						recData.fileSizeMB = PAN_UTIL_GetSignedLongFromString(des_data)/1000U/1000U;
						break;
				case UAM_API_DESC_BOOKING_TYPE:
					{
						UAM_API_BOOKING_TYPE type = PAN_UTIL_GetSignedLongFromString(des_data);
						recData.bookingType = PANMW_TRACKER_RecordBookingType_Undef;
						if (type & UAM_API_BOOKING_TYPE_MANUAL) 
						{ 
							recData.bookingType |= PANMW_TRACKER_RecordBookingType_Manual; 
						} 
						if (type & UAM_API_BOOKING_TYPE_PUSH) 
						{ 
							recData.bookingType |= PANMW_TRACKER_RecordBookingType_Push; 
						} 
						if (type & UAM_API_BOOKING_TYPE_SERIES_LINK) 
						{ 
							recData.bookingType |= PANMW_TRACKER_RecordBookingType_Series; 
						} 
						if (type & UAM_API_BOOKING_TYPE_REMOTE_BOOKING) 
						{ 
							recData.bookingType |= PANMW_TRACKER_RecordBookingType_Remotebooking; 
						} 
						if (type & UAM_API_BOOKING_TYPE_BOOKABLE_PROMOS) 
						{ 
							recData.bookingType |= PANMW_TRACKER_RecordBookingType_Promo; 
						} 
						if (type & UAM_API_BOOKING_TYPE_ARR) 
						{ 
							recData.bookingType |= PANMW_TRACKER_RecordBookingType_ARR; 
						} 
						break;
					}
				case UAM_API_DESC_EVENT_REASON:
					{
						if (UAM_API_EVENT_TYPE_RECORDING!=ev_type)
						{
							SYSTEM_EXCEPTION_Type exception = PAN_UTIL_GetSignedLongFromString(des_data);
							recData.exceptionStr = tmpString[numStrings];
							strncpy(tmpString[numStrings], PAN_PARAM_TYPE2STR_Exception(exception), sizeof(tmpString[numStrings]));
							numStrings++;
						}
						break;
					}
				case UAM_API_DESC_RECORDING_START:
						recData.actualStartTime = PAN_UTIL_GetSignedLongFromString(des_data);
						break;
				case UAM_API_DESC_TRANSMISSION_TIME:
						recData.scheduledStartTime = PAN_UTIL_GetSignedLongFromString(des_data);
						break;
				default: PANOS_LOG_WARN("Unexpected descriptor %d", des_name);break;
			}
		}
	}
	PANMW_TRACKER_ReportRecord(&recData);
	stat = UAM_API_ParamData_ClosePayload(payload_handle);
	E_WARN_STAT(stat);
E_EXIT:
        return;
}

static void PANORAMA_MWF_UAM_SYSTEM_Listener(UAM_API_PARAM_DATA_HANDLE  payload_handle, UAM_API_EVENT_TYPE ev_type)
{
	if (UAM_API_EVENT_TYPE_AMS_CALLBACK_FAILURE==ev_type)
	{
		PANDB_SampledParam val = { PAN_PARAM_D_LAST_AMS_PROXY_FAILURE, {0,0,0,0}, {.dt = PAN_DATATYPE_dateTime, .ds={.dateTime = PANOS_TIME_GetTime()}}};
		PANOS_DECLARE_FUNCTION("PANORAMA_MWF_UAM_SYSTEM_Listener");
		SYSTEM_STATUS stat;
		stat = UAM_API_ParamData_OpenPayload(payload_handle);
		E_WARN_STAT(stat);
		stat = UAM_API_ParamData_ClosePayload(payload_handle);
		E_WARN_STAT(stat);
		PANMW_M2P_CacheParam(&val, true);
	}
}

static char *PAN_PARAM_TYPE2STR_Exception(SYSTEM_EXCEPTION_Type exception_type)
{
	static const struct {
		SYSTEM_EXCEPTION_Type exc;
		char * str;
	} exceptions[] = {
		{SYSTEM_EXCEPTION_TYPE_UNDEF, "UNDEF"},
		{SYSTEM_EXCEPTION_TYPE_VIEWER_STOPPED, "VIEWER_STOPPED"},
		{SYSTEM_EXCEPTION_TYPE_VIEWER_RESTARTED_AFTER_RECORDING_STOPPED, "VIEWER_RESTARTED_AFTER_RECORDING_STOPPED"},
		{SYSTEM_EXCEPTION_TYPE_VIEWER_BOOKED_TOO_LATE, "VIEWER_BOOKED_TOO_LATE"},
		{SYSTEM_EXCEPTION_TYPE_VIEWER_STOPPED_TUNER_IMMEDIATE_CONFLICT, "VIEWER_STOPPED_TUNER_IMMEDIATE_CONFLICT"},
		{SYSTEM_EXCEPTION_TYPE_VIEWER_STOPPED_TUNER_BOOKING_CONFLICT, "VIEWER_STOPPED_TUNER_BOOKING_CONFLICT"},
		{SYSTEM_EXCEPTION_TYPE_VIEWER_STOPPED_DISK_CONFLICT, "VIEWER_STOPPED_DISK_CONFLICT"},
		{SYSTEM_EXCEPTION_TYPE_VIEWER_STOPPED_SYSTEM_HEALTH_CHECK, "VIEWER_STOPPED_SYSTEM_HEALTH_CHECK"},
		{SYSTEM_EXCEPTION_TYPE_VIEWER_BOOKING_DELETED, "VIEWER_BOOKING_DELETED"},
		{SYSTEM_EXCEPTION_TYPE_VIEWER_APP_UNKNOWN_STOP, "VIEWER_APP_UNKNOWN_STOP"},
		{SYSTEM_EXCEPTION_TYPE_POWER_FAILURE, "POWER_FAILURE"},
		{SYSTEM_EXCEPTION_TYPE_INSUFFICIENT_DISK_SPACE, "INSUFFICIENT_DISK_SPACE"},
		{SYSTEM_EXCEPTION_TYPE_NO_EVENT_IN_SCHEDULE, "NO_EVENT_IN_SCHEDULE"},
		{SYSTEM_EXCEPTION_TYPE_NO_CARD_DETECTED, "NO_CARD_DETECTED"},
		{SYSTEM_EXCEPTION_TYPE_NO_XTV_SUBSCRIPTION, "NO_XTV_SUBSCRIPTION"},
		{SYSTEM_EXCEPTION_TYPE_NO_TUNER_AVAILABLE, "NO_TUNER_AVAILABLE"},
		{SYSTEM_EXCEPTION_TYPE_NO_TUNER_AVAILABLE_BOOKING_MOVED, "NO_TUNER_AVAILABLE_BOOKING_MOVED"},
		{SYSTEM_EXCEPTION_TYPE_NO_CA_AUTHORISATION, "NO_CA_AUTHORISATION"},
		{SYSTEM_EXCEPTION_TYPE_POWER_DOWN_SOFTWARE_DOWNLOAD, "POWER_DOWN_SOFTWARE_DOWNLOAD"},
		{SYSTEM_EXCEPTION_TYPE_RECORDED_CONTENT_MISSING, "RECORDED_CONTENT_MISSING"},
		{SYSTEM_EXCEPTION_TYPE_UNSUPPORTED_CONTENT, "UNSUPPORTED_CONTENT"},
		{SYSTEM_EXCEPTION_TYPE_SIGNAL_LOSS, "SIGNAL_LOSS"},
		{SYSTEM_EXCEPTION_TYPE_FAILED_TO_READ_FROM_FILE, "FAILED_TO_READ_FROM_FILE"},
		{SYSTEM_EXCEPTION_TYPE_HARDWARE_FAILURE, "HARDWARE_FAILURE"},
		{SYSTEM_EXCEPTION_TYPE_PMT_NOT_AVAILABLE, "PMT_NOT_AVAILABLE"},
		{SYSTEM_EXCEPTION_TYPE_ES_NOT_AVAILABLE, "ES_NOT_AVAILABLE"},
		{SYSTEM_EXCEPTION_TYPE_RASP_OVERFLOW, "RASP_OVERFLOW"},
		{SYSTEM_EXCEPTION_TYPE_FS_LOW_DISK_SPACE, "FS_LOW_DISK_SPACE"},
		{SYSTEM_EXCEPTION_TYPE_UNKNOWN_ERROR, "UNKNOWN_ERROR"},
		{SYSTEM_EXCEPTION_TYPE_DISK_WRITE_FAILURE, "DISK_WRITE_FAILURE"},
		{SYSTEM_EXCEPTION_TYPE_PAT_TIMEOUT, "PAT_TIMEOUT"},
		{SYSTEM_EXCEPTION_TYPE_PMT_TIMEOUT, "PMT_TIMEOUT"},
		{SYSTEM_EXCEPTION_TYPE_TS_REMOVED, "TS_REMOVED"},
		{SYSTEM_EXCEPTION_TYPE_DEMUX_OUTPUT_BUFFER_OVERFLOW, "DEMUX_OUTPUT_BUFFER_OVERFLOW"},
		{SYSTEM_EXCEPTION_TYPE_MAX_FILE_SIZE_EXCEEDED, "MAX_FILE_SIZE_EXCEEDED"},
		{SYSTEM_EXCEPTION_TYPE_RECORDING_SUCCEEDED, "RECORDING_SUCCEEDED"},
		{SYSTEM_EXCEPTION_TYPE_BOOKING_STOPPED_GARBAGE_COLLECTED, "BOOKING_STOPPED_GARBAGE_COLLECTED"},
		{SYSTEM_EXCEPTION_TYPE_BOOKING_EXPIRED, "BOOKING_EXPIRED"},
		{SYSTEM_EXCEPTION_TYPE_BOOKING_MOVED, "BOOKING_MOVED"},
		{SYSTEM_EXCEPTION_TYPE_IMPORT_SUCCEEDED, "IMPORT_SUCCEEDED"},
		{SYSTEM_EXCEPTION_TYPE_IMPORT_FAILED, "IMPORT_FAILED"},
		{SYSTEM_EXCEPTION_TYPE_RESTARTED_LOCALLY, "RESTARTED_LOCALLY"},
		{SYSTEM_EXCEPTION_TYPE_RESTARTED_REMOTELY, "RESTARTED_REMOTELY"},
		{SYSTEM_EXCEPTION_TYPE_HEALTH_CHECK, "HEALTH_CHECK"},
		{SYSTEM_EXCEPTION_TYPE_SWDOWNLOAD, "SWDOWNLOAD"},
		{SYSTEM_EXCEPTION_TYPE_CONNECTION_LOST, "CONNECTION_LOST"},
		{SYSTEM_EXCEPTION_TYPE_CONTENT_DELETED, "CONTENT_DELETED"},
		{SYSTEM_EXCEPTION_TYPE_TIME_ELAPSED, "TIME_ELAPSED"},
		{SYSTEM_EXCEPTION_TYPE_USER_PAUSED_QUEUE, "USER_PAUSED_QUEUE"},
		{SYSTEM_EXCEPTION_TYPE_PLANNER_REBUILD_LOCALLY, "PLANNER_REBUILD_LOCALLY"},
		{SYSTEM_EXCEPTION_TYPE_PLANNER_REBUILD_REMOTELY, "PLANNER_REBUILD_REMOTELY"},
		{SYSTEM_EXCEPTION_TYPE_DATABASE_UPGRADE_FAILED, "DATABASE_UPGRADE_FAILED"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_400_BAD_REQUEST, "HTTP_400_BAD_REQUEST"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_401_UNAUTHORIZED, "HTTP_401_UNAUTHORIZED"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_403_FORBIDDEN, "HTTP_403_FORBIDDEN"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_404_NOT_FOUND, "HTTP_404_NOT_FOUND"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_405_METHOD_NOT_ALLOWED, "HTTP_405_METHOD_NOT_ALLOWED"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_406_NOT_ACCEPTABLE, "HTTP_406_NOT_ACCEPTABLE"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_407_PROXY_AUTHENTICATION_REQUIRED, "HTTP_407_PROXY_AUTHENTICATION_REQUIRED"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_408_REQUEST_TIMEOUT, "HTTP_408_REQUEST_TIMEOUT"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_409_CONFLICT, "HTTP_409_CONFLICT"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_410_GONE, "HTTP_410_GONE"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_411_LENGTH_REQUIRED, "HTTP_411_LENGTH_REQUIRED"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_412_PRECONDITION_FAILED, "HTTP_412_PRECONDITION_FAILED"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_413_REQUEST_ENTITY_TOO_LARGE, "HTTP_413_REQUEST_ENTITY_TOO_LARGE"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_414_REQUEST_URI_TOO_LONG, "HTTP_414_REQUEST_URI_TOO_LONG"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_415_UNSUPPORTED_MEDIA_TYPE, "HTTP_415_UNSUPPORTED_MEDIA_TYPE"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_416_REQUESTED_RANGE_NOT_SATISFIABLE, "HTTP_416_REQUESTED_RANGE_NOT_SATISFIABLE"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_417_EXPECTATION_FAILED, "HTTP_417_EXPECTATION_FAILED"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_500_INTERNAL_SERVER_ERROR, "HTTP_500_INTERNAL_SERVER_ERROR"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_501_NOT_IMPLEMENTED, "HTTP_501_NOT_IMPLEMENTED"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_502_BAD_GATEWAY, "HTTP_502_BAD_GATEWAY"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_503_SERVICE_UNAVAILABLE, "HTTP_503_SERVICE_UNAVAILABLE"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_504_GATEWAY_TIMEOUT, "HTTP_504_GATEWAY_TIMEOUT"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_505_HTTP_VERSION_NOT_SUPPORTED, "HTTP_505_HTTP_VERSION_NOT_SUPPORTED"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_CONNECTION_ERROR, "HTTP_CONNECTION_ERROR"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_GOT_NOTHING, "HTTP_GOT_NOTHING"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_COULDNT_RESOLVE_HOST, "HTTP_COULDNT_RESOLVE_HOST"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_PARTIAL_FILE, "HTTP_PARTIAL_FILE"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_SEND_ERROR, "HTTP_SEND_ERROR"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_RECV_ERROR, "HTTP_RECV_ERROR"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_NETWORK_LINE_DISCONNECTED, "HTTP_NETWORK_LINE_DISCONNECTED"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_WRONG_NFF_TOC_FORMAT, "HTTP_WRONG_NFF_TOC_FORMAT"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_DISK_READ_ERROR, "HTTP_DISK_READ_ERROR"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_API_E_UNSUPPORTED_PROTOCOL, "HTTP_API_E_UNSUPPORTED_PROTOCOL"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_API_E_URL_MALFORMAT, "HTTP_API_E_URL_MALFORMAT"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_API_E_HTTP_RANGE_ERROR, "HTTP_API_E_HTTP_RANGE_ERROR"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_API_E_TOO_MANY_REDIRECTS, "HTTP_API_E_TOO_MANY_REDIRECTS"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_CA_IMPORT_FAILURE, "HTTP_CA_IMPORT_FAILURE"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_WRONG_NFF_INDEX_FORMAT, "HTTP_WRONG_NFF_INDEX_FORMAT"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_FAILURE_TO_RETRIEVE_URIS, "HTTP_FAILURE_TO_RETRIEVE_URIS"},
		{SYSTEM_EXCEPTION_TYPE_HTTP_COULDNT_CONNECT, "HTTP_COULDNT_CONNECT"},
		{SYSTEM_EXCEPTION_TYPE_RESTARTED_AFTER_RECORDING_STOPPED, "RESTARTED_AFTER_RECORDING_STOPPED"},
		{SYSTEM_EXCEPTION_TYPE_ACTIVITY_TIMEOUT, "ACTIVITY_TIMEOUT"},
		{SYSTEM_EXCEPTION_TYPE_MIGRATION, "MIGRATION"},
		{SYSTEM_EXCEPTION_TYPE_QUEUE_PRIORITIZATION, "QUEUE_PRIORITIZATION"},
		{SYSTEM_EXCEPTION_TYPE_VIEWER_AUDIO_STREAM_CHANGE, "VIEWER_AUDIO_STREAM_CHANGE"},
		{SYSTEM_EXCEPTION_TYPE_PASSIVE_STANDBY, "PASSIVE_STANDBY"},
		{SYSTEM_EXCEPTION_TYPE_SERIES_LINK_UNSUBSCRIBE, "SERIES_LINK_UNSUBSCRIBE"},
		{SYSTEM_EXCEPTION_TYPE_PMT_VIDEO_STREAM_CHANGE, "PMT_VIDEO_STREAM_CHANGE"},
		{SYSTEM_EXCEPTION_TYPE_NO_EXCEPTION, "NO_EXCEPTION"},
		{SYSTEM_EXCEPTION_TYPE_DISK_DEACTIVATED, "DISK_DEACTIVATED"},
		{SYSTEM_EXCEPTION_TYPE_PLANNER_MAX_EVENTS_EXCEEDED, "PLANNER_MAX_EVENTS_EXCEEDED"},
		{SYSTEM_EXCEPTION_TYPE_REMUX_RESET_NEEDED, "REMUX_RESET_NEEDED"},
		{SYSTEM_EXCEPTION_TYPE_DTT_DEVICE_FAILED, "DTT_DEVICE_FAILED"},
		{SYSTEM_EXCEPTION_TYPE_BOOKING_INVALIDATED, "BOOKING_INVALIDATED"},
		{SYSTEM_EXCEPTION_TYPE_RECORDING_ACCESS_DENIED, "RECORDING_ACCESS_DENIED"},
		{SYSTEM_EXCEPTION_TYPE_ALL_COPY_ACCESS_DENIED, "ALL_COPY_ACCESS_DENIED"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_CONNECTION_CLOSED, "RTSP_CONNECTION_CLOSED"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_PLAYOUT_STALLED, "RTSP_PLAYOUT_STALLED"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_CONTINOUS_FEED_TERMINATED, "RTSP_CONTINOUS_FEED_TERMINATED"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_TICKET_EXPIRED, "RTSP_TICKET_EXPIRED"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_HEART_BEAT_MISSED, "RTSP_HEART_BEAT_MISSED"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_ASSET_DELETED_ON_SERVER, "RTSP_ASSET_DELETED_ON_SERVER"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_SESSION_TORN_DOWN, "RTSP_SESSION_TORN_DOWN"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_ERROR_READ_CONTENT_DATA, "RTSP_ERROR_READ_CONTENT_DATA"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_OUT_OF_DISK_BANDWIDTH, "RTSP_OUT_OF_DISK_BANDWIDTH"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_SERVER_RESOURCE_UNAVAILABLE, "RTSP_SERVER_RESOURCE_UNAVAILABLE"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_DOWNSTREAM_FAILURE, "RTSP_DOWNSTREAM_FAILURE"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_CLIENT_SESSION_TERMINATED, "RTSP_CLIENT_SESSION_TERMINATED"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_SERVER_SHUTTING_DOWN, "RTSP_SERVER_SHUTTING_DOWN"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_INTERNAL_SERVER_ERROR, "RTSP_INTERNAL_SERVER_ERROR"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_END_OF_WINDOW_TERM, "RTSP_END_OF_WINDOW_TERM"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_END_OF_CONTRACT_TERM, "RTSP_END_OF_CONTRACT_TERM"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_FATAL_INTERNAL_ERROR, "RTSP_FATAL_INTERNAL_ERROR"},
		{SYSTEM_EXCEPTION_TYPE_RECORDING_NOT_ALLOWED_BY_DRM, "RECORDING_NOT_ALLOWED_BY_DRM"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_MULTIPLE_CHOICES, "RTSP_MULTIPLE_CHOICES"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_MOVED_PERMANENTLY, "RTSP_MOVED_PERMANENTLY"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_FOUND, "RTSP_FOUND"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_SEE_OTHER, "RTSP_SEE_OTHER"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_NOT_MODIFIED, "RTSP_NOT_MODIFIED"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_USE_PROXY, "RTSP_USE_PROXY"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_BAD_REQUEST, "RTSP_BAD_REQUEST"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_UNAUTHORIZED, "RTSP_UNAUTHORIZED"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_PAYMENT_REQUIRED, "RTSP_PAYMENT_REQUIRED"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_FORBIDDEN, "RTSP_FORBIDDEN"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_NOT_FOUND, "RTSP_NOT_FOUND"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_METHOD_NOT_ALLOWED, "RTSP_METHOD_NOT_ALLOWED"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_NOT_ACCEPTABLE, "RTSP_NOT_ACCEPTABLE"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_PROXY_AUTHENTIFICATION_REQUIRED, "RTSP_PROXY_AUTHENTIFICATION_REQUIRED"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_REQUEST_TIMEOUT, "RTSP_REQUEST_TIMEOUT"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_GONE, "RTSP_GONE"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_LENGTH_REQUIRED, "RTSP_LENGTH_REQUIRED"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_PRECONDITION_FAILED, "RTSP_PRECONDITION_FAILED"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_REQUEST_ENTITY_TOO_LARGE, "RTSP_REQUEST_ENTITY_TOO_LARGE"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_REQUEST_URI_TOO_LONG, "RTSP_REQUEST_URI_TOO_LONG"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_UNSUPPORTED_MEDIA_TYPE, "RTSP_UNSUPPORTED_MEDIA_TYPE"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_INVALID_PARAMETER, "RTSP_INVALID_PARAMETER"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_ILLEGAL_CONFERENCE_IDENTIFIER, "RTSP_ILLEGAL_CONFERENCE_IDENTIFIER"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_NOT_ENOUGH_BANDWIDTH, "RTSP_NOT_ENOUGH_BANDWIDTH"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_SESSION_NOT_FOUND, "RTSP_SESSION_NOT_FOUND"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_METHOD_NOT_VALID_IN_THIS_STATE, "RTSP_METHOD_NOT_VALID_IN_THIS_STATE"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_HEADER_FILED_NOT_VALID, "RTSP_HEADER_FILED_NOT_VALID"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_INVALID_RANGE, "RTSP_INVALID_RANGE"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_PARAMETER_IS_READ_ONLY, "RTSP_PARAMETER_IS_READ_ONLY"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_AGGREGATE_OPERATION_NOT_ALLOWED, "RTSP_AGGREGATE_OPERATION_NOT_ALLOWED"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_ONLY_AGGREGATE_OPERATION_ALLOWED, "RTSP_ONLY_AGGREGATE_OPERATION_ALLOWED"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_UNSUPPORTED_TRANSPORT, "RTSP_UNSUPPORTED_TRANSPORT"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_DESTINATION_UNREACHABLE, "RTSP_DESTINATION_UNREACHABLE"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_NOT_IMPLEMENTED, "RTSP_NOT_IMPLEMENTED"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_BAD_GATEWAY, "RTSP_BAD_GATEWAY"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_SERVICE_UNAVAILABLE, "RTSP_SERVICE_UNAVAILABLE"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_GATEWAY_TIMEOUT, "RTSP_GATEWAY_TIMEOUT"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_VERSION_NOT_SUPPORTED, "RTSP_VERSION_NOT_SUPPORTED"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_OPTION_NOT_SUPPORTED, "RTSP_OPTION_NOT_SUPPORTED"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_ASSET_DELETED, "RTSP_ASSET_DELETED"},
		{SYSTEM_EXCEPTION_TYPE_RTSP_NEW_SCALE, "RTSP_NEW_SCALE"},
		{SYSTEM_EXCEPTION_TYPE_INVALID_NODE_ID, "INVALID_NODE_ID"},
		{SYSTEM_EXCEPTION_TYPE_SERVER_TIMEOUT, "SERVER_TIMEOUT"},
		{SYSTEM_EXCEPTION_TYPE_NOT_AUTHENTICATED, "NOT_AUTHENTICATED"},
		{SYSTEM_EXCEPTION_TYPE_TUNING_FAILURE, "TUNING_FAILURE"},
		{SYSTEM_EXCEPTION_TYPE_DESCRAMBLING_PROBLEM, "DESCRAMBLING_PROBLEM"},
		{SYSTEM_EXCEPTION_TYPE_ASSET_ENTITLEMENT_EXPIRED, "ASSET_ENTITLEMENT_EXPIRED"},
		{SYSTEM_EXCEPTION_TYPE_ASSET_DELETED_FROM_CATALOG, "ASSET_DELETED_FROM_CATALOG"},
		{SYSTEM_EXCEPTION_TYPE_TRICKMODE_INHIBITED, "TRICKMODE_INHIBITED"},
		{SYSTEM_EXCEPTION_TYPE_MAX_PLAY_TO_HTTP_EXCEEDED, "MAX_PLAY_TO_HTTP_EXCEEDED"},
		{SYSTEM_EXCEPTION_TYPE_SERVICE_NOT_AVAILABLE, "SERVICE_NOT_AVAILABLE"},
		{SYSTEM_EXCEPTION_TYPE_UPNP_SERVER_UNAVAILABLE, "UPNP_SERVER_UNAVAILABLE"},
		{SYSTEM_EXCEPTION_TYPE_UPNP_ACCESS_DENIED, "UPNP_ACCESS_DENIED"},
		{SYSTEM_EXCEPTION_TYPE_UPNP_CONNECTION_TABLE_OVERFLOW, "UPNP_CONNECTION_TABLE_OVERFLOW"},
		{SYSTEM_EXCEPTION_TYPE_UPNP_RESOURCE_NOT_FOUND, "UPNP_RESOURCE_NOT_FOUND"},
		{SYSTEM_EXCEPTION_TYPE_UPNP_INVALID_INSTANCE_ID, "UPNP_INVALID_INSTANCE_ID"},
		{SYSTEM_EXCEPTION_TYPE_UPNP_NON_ALLOWED_USE, "UPNP_NON_ALLOWED_USE"},
		{SYSTEM_EXCEPTION_TYPE_UPNP_CONTENT_BUSY, "UPNP_CONTENT_BUSY"},
		{SYSTEM_EXCEPTION_TYPE_UPNP_PLAY_SPEED_NOT_SUPPORTED, "UPNP_PLAY_SPEED_NOT_SUPPORTED"},
		{SYSTEM_EXCEPTION_TYPE_RESOURCE_CONFLICT, "RESOURCE_CONFLICT"},
		{SYSTEM_EXCEPTION_TYPE_LAST, "LAST"},
	};
	unsigned int i;
	for (i = 0; i< sizeof(exceptions)/sizeof(exceptions[0]); i++)
	{
		if (exceptions[i].exc == exception_type)
		{
			return exceptions[i].str;
		}
	}
	return "ERR";
}

