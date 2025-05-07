#include <string.h>
#include "amsDebug.h"
#include <framework/inc/amsEvents.h>
#include <framework/inc/utils.h>

extern "C"{
#include "ucos.h"
#include "ams.h"
}

#ifdef AMS_DEBUG
/************************************************
 *
 ************************************************/
void get_xconn_type_str(char *target, int value)
{
	switch (value)
	{
	case AMS_XCONNTYPE_LIVE_VIEWING:
		strcpy(target, "live");
		break;
	case AMS_XCONNTYPE_RECORD:
		strcpy(target, "record");
		break;
	case AMS_XCONNTYPE_PLAYBACK:
		strcpy(target, "playback");
		break;
	case AMS_XCONNTYPE_NULL_CONSUMER:
		strcpy(target, "null_consumer");
		break;
	case AMS_XCONNTYPE_TUNING_MONITORING:
		strcpy(target, "tune_monitor");
		break;
	default:
		strcpy(target, "error");
		break;
	}
}

/************************************************
 *
 ************************************************/
void get_xconn_status_str(char *target, int value)
{
	switch (value)
	{
	case AMS_XCONNSTATUS_CREATED:
		strcpy(target, "created");
		break;
	case AMS_XCONNSTATUS_STOPPED:
		strcpy(target, "stopped");
		break;
	case AMS_XCONNSTATUS_RUNNING:
		strcpy(target, "running");
		break;
	case AMS_XCONNSTATUS_DESTROYED:
		strcpy(target, "destroyed");
		break;
	default:
		strcpy(target, "error");
		break;
	}
}
 
/************************************************
 *
 ************************************************/
void get_serv_status_str(char *target, int value)
{
	switch (value)
	{
	case AMS_SS_STARTUP:
		strcpy(target, "startup");
		break;
	case AMS_SS_AWAITING_SIGNAL_LOCK:
		strcpy(target, "signal_lock");
		break;
	case AMS_SS_NO_SIGNAL_LOCK:
		strcpy(target, "no_signal_lock");
		break;
	case AMS_SS_NO_SERVICE_SELECTED:
		strcpy(target, "selected");
		break;
	case AMS_SS_AWAITING_SERVICE_INFORMATION:
		strcpy(target, "wait_serv_info");
		break;
	case AMS_SS_SERVICE_UNAVAILABLE:
		strcpy(target, "unavailable");
		break;
	case AMS_SS_SERVICE_RUNNING:
		strcpy(target, "running");
		break;
	default:
		strcpy(target, "error");
		break;
	}
}

/************************************************
 *
 ************************************************/
void get_opmode_str(char *target, int value)
{
	switch (value)
	{
	case AMS_NORMAL_MODE:
		strcpy(target, "normal");
		break;
	case AMS_STANDBY_MODE:
		strcpy(target, "standby");
		break;
	case AMS_SHUTDOWN_MODE:
		strcpy(target, "shutdown");
		break;
	default:
		strcpy(target, "error");
		break;
	}
}

/************************************************
 *
 ************************************************/
void get_component_status_str(char *target, int value)
{
	switch (value)
	{
	case AMS_CS_NOT_RUNNING:
		strcpy(target, "not_running");
		break;
	case AMS_CS_AWAITING_CW_VALID:
		strcpy(target, "cw_valid");
		break;
	case AMS_CS_WAITING_RUNNING:
		strcpy(target, "wait_running");
		break;
	case AMS_CS_RUNNING_TIMEOUT:
		strcpy(target, "timeout");
		break;
	case AMS_CS_RUNNING:
		strcpy(target, "running");
		break;
	default:
		strcpy(target, "error");
		break;
	}
}

/************************************************
 *
 ************************************************/
void get_component_type_str(char *target, int value)
{
	switch (value)
	{
	case AMS_CT_VIDEO:
		strcpy(target, "video");
		break;
	case AMS_CT_AUDIO:
		strcpy(target, "audio");
		break;
	case AMS_CT_DSMCC:
		strcpy(target, "dsmcc");
		break;
	case AMS_CT_DATA:
		strcpy(target, "data");
		break;
	case AMS_CT_TELETEXT:
		strcpy(target, "teletext");
		break;
	case AMS_CT_PRIVATE_TRIGGER:
		strcpy(target, "private_trigger");
		break;
	case AMS_CT_CLOSED_CAPTION:
		strcpy(target, "closed_caption");
		break;
	case AMS_CT_DUMMY:
		strcpy(target, "dummy");
		break;
	default:
		strcpy(target, "error");
		break;
	}
}

/***********************************************************
*
***********************************************************/
void print_event_payload(ULONG event, char *payload)
{

	switch(event) {
	case AMS_EV_XCONNECTION_NEW_STATUS:
		{
			AMS_PL_XCONNECTION_NEW_STATUS *ams_payload = (AMS_PL_XCONNECTION_NEW_STATUS *) payload;
			char xconn_str[20];
			char xconn_stat_str[20];
			get_xconn_type_str(xconn_str, ams_payload->xconn_type); 
			get_xconn_status_str(xconn_stat_str, ams_payload->xconn_status);
			AMS_Debug(("AMS XCONNECTION STATUS: xconn: (%d), type: (%s), status: (%s)\n", ams_payload->xconnection, xconn_str, xconn_stat_str));
		}
		break;
	case AMS_EV_SERVICE_STATUS:
		{
			char serv_status_str[20];
			AMS_PL_SERVICE_STATUS *ams_payload = (AMS_PL_SERVICE_STATUS *) payload;
			get_serv_status_str(serv_status_str, ams_payload->status);
			AMS_Debug(("AMS SERVICE STATUS xconn: (%d) service_ref: (%d) status: (%s)\n", ams_payload->xconnection, ams_payload->service_ref.service_id, serv_status_str));
		}
		break;
	case AMS_SVM_EV_SELECT_AUDIO_STREAM:
		{
			//AMS_SVM_PL_SELECT_AUDIO_STREAM *ams_payload = (AMS_SVM_PL_SELECT_AUDIO_STREAM *) payload;
			AMS_Debug(("AMS SELECT AUDIO STREAM\n")); 
		}
		break;
	case AMS_EV_STANDBY_STATUS:
		{
			char opmode_str[20];
			AMS_PL_OPERATING_MODE *ams_payload = (AMS_PL_OPERATING_MODE *) payload;
			get_opmode_str(opmode_str, ams_payload->standby_mode);
			AMS_Debug(("AMS OPERATING MODE (STANDBY) mode (%s)\n", opmode_str));
		}
		break;
	case AMS_EV_STREAM_STATUS:
		{
			char comp_type_str[20];
			char comp_stat_str[20];
			AMS_PL_STREAM_STATUS *ams_payload = (AMS_PL_STREAM_STATUS *) payload;
			get_component_type_str(comp_type_str, ams_payload->component_type);
			get_component_status_str(comp_stat_str, ams_payload->component_status);
			AMS_Debug(("AMS STREAM STATUS xconn: (%d) service_ref: (%d), component: (%s) SCID: (%d) status: (%s)\n", ams_payload->xconnection , ams_payload->service_ref.service_id , comp_type_str , ams_payload->es_pid , comp_stat_str));
		}
		break;
	case AMS_EV_APP_LOADED:
		{
			AMS_Debug(("AMS APP LOADED EVENT\n"));
		}
		break;
	case AMS_EV_APP_UNLOADED:
		{
			AMS_Debug(("AMS APP UNLOADED EVENT\n"));
		}
		break;
	case AMS_EV_APP_PRIVATE_DATA:
		{
			AMS_Debug(("AMS APP PRIVATE DATA EVENT\n"));
		}
		break;
	case AMS_EV_OFFSET:
		{
			switch (payload[0] & 0xFF)
			{
			case LIVE_TIMERTICK:
				AMS_Debug(("AMS get event LIVE_TIMERTICK params = %d\n", SetLong(payload + 1)));
				break;
			case PLAY_TIMERTICK:
				AMS_Debug(("AMS get event PLAY_TIMERTICK params = %d\n", SetLong(payload + 1)));
				break;
			case PLAY_SUSPECTED_TIMERTICK:
				AMS_Debug(("AMS get event PLAY_SUSPECTED_TIMERTICK params = %d\n", SetLong(payload + 1)));
				break;
			case SIGNAL_TIMERTICK:
				AMS_Debug(("AMS get event SIGNAL_TIMERTICK params = %d\n", SetLong(payload + 1)));
				break;
			case CALLBACK_TIMER:
				AMS_Debug(("AMS get event CALLBACK_TIMER \n"));
				break;
			case RESTART_TIMER:
				AMS_Debug(("AMS get event RESTART_TIMER \n"));
				break;
			case INIT_SYSTEM:
				AMS_Debug(("AMS get event INIT_SYSTEM \n"));
				break;
			case NP_PARAM:
				AMS_Debug(("AMS get event NP_PARAM \n"));
				break;
			case FS_UPDATE:
				AMS_Debug(("AMS get event FS_UPDATE \n"));
				break;
			default:
				break;
			}
		}
		break;
	default:
		AMS_Debug(("Unknown message type: 0x%08X\n", event));
	}
}

#endif

