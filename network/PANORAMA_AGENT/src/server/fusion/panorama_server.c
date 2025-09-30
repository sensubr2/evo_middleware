/*
Copyright (c) NDS Limited 2011

P R O P R I E T A R Y  & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#include "panorama_common.h"
#include "panorama_server.h"
#include "pan_common.h"
#include "panmw.h"
#include "pan_params.h"
#include "panorama_agent.h"
#include "panorama_agent_api.h"
#include "pan_db.h"

#include <string.h>
#include <stdlib.h> /* - added for the prototype of  atoi call - MISRA warning */

#include "ssm_api_componentrecord.h"
#include "ipc_server.h"
#include "memman_api.h"
#include "diag_log.h"

#include "common.h" /* CDI */


typedef struct pan_ipc_server_tag
{
	SSM_API_ComponentRecord_Hdl ssm_record; /* handle for the record in the SSM database for the server */
	IPC_SERVER_Handle server_ipc_handle; /* handle for the server */
} pan_ipc_server;

static pan_ipc_server my_server;

#define UserInputKey(key) { USER_INPUT_KEY_##key , #key }

static num2str_t keyCode_initializer[] = {
	{ USER_INPUT_KEY_STANDBY, "Power"},
	{ USER_INPUT_KEY_SELECT, "OK"},
	UserInputKey(BACK),
	UserInputKey(VOLUME_UP),UserInputKey(VOLUME_DOWN),UserInputKey(MUTE),
	UserInputKey(CHANNEL_UP),UserInputKey(CHANNEL_DOWN),
	UserInputKey(INTERACTIVE),
	UserInputKey(HELP),
	UserInputKey(SERVICES),
	UserInputKey(GUIDE),
	UserInputKey(MOSAIC),
	UserInputKey(CANCEL),
	UserInputKey(INFO),
	UserInputKey(TEXT),
	UserInputKey(TV),
	UserInputKey(RCH_UNPROGRAMMED),
	UserInputKey(REMOTE_BATTERY_LOW),
	UserInputKey(POWER_OFF),UserInputKey(POWER_ON),
	/*UserInputKey(HOME),*/
	{ USER_INPUT_KEY_UP, "Up Arrow"},
	{ USER_INPUT_KEY_DOWN, "Down Arrow"},
	{ USER_INPUT_KEY_LEFT, "Left Arrow"},
	{ USER_INPUT_KEY_RIGHT, "Right Arrow"},
	UserInputKey(RED),UserInputKey(GREEN),UserInputKey(YELLOW),	UserInputKey(BLUE),
	/*UserInputKey(PURPLE),*/
	{ USER_INPUT_KEY_NUMERIC_ZERO, "0_Numeric"},
	{ USER_INPUT_KEY_NUMERIC_ONE, "1_Numeric"},
	{ USER_INPUT_KEY_NUMERIC_TWO, "2_Numeric"},
	{ USER_INPUT_KEY_NUMERIC_THREE, "3_Numeric"},
	{ USER_INPUT_KEY_NUMERIC_FOUR, "4_Numeric"},
	{ USER_INPUT_KEY_NUMERIC_FIVE, "5_Numeric"},
	{ USER_INPUT_KEY_NUMERIC_SIX, "6_Numeric"},
	{ USER_INPUT_KEY_NUMERIC_SEVEN, "7_Numeric"},
	{ USER_INPUT_KEY_NUMERIC_EIGHT, "8_Numeric"},
	{ USER_INPUT_KEY_NUMERIC_NINE, "9_Numeric"},
	{ USER_INPUT_KEY_PLAY, "Play/Pause"},
	UserInputKey(PAUSE),
	{ USER_INPUT_KEY_STOP, "Stop"},
	{ USER_INPUT_KEY_RECORD, "Record"},
	UserInputKey(FORWARD),
	{ USER_INPUT_KEY_FAST_FORWARD, "Fast Forward"},
	UserInputKey(REVERSE),
	{ USER_INPUT_KEY_FAST_REVERSE, "Rewind"},
	UserInputKey(STEP_FORWARD),	UserInputKey(STEP_BACKWARD),
	/*{ USER_INPUT_KEY_PLAY_PAUSE, "Play/Pause"},*/
	{ USER_INPUT_KEY_PRIVATE_000, "Menu"},
};
static lookup_t keyCode_lookup = {.table = keyCode_initializer, .len = ARRAY_SIZE(keyCode_initializer)};
#define USER_INPUT_KEY_NOT_FOUND "UNKNOWN KEY"

static int init_counter = 0;

/*===========================================================================*/
/*					   Callback functions								  */
/*===========================================================================*/
static SYSTEM_STATUS PANORAMA_SERVER_ControlListener(IPC_SERVER_ControlEvent event,
													uint8_t *interfaceName,
													IPC_ClientVersion clientVersion,
													IPC_ConnectionHandle connectionHandle);

static SYSTEM_STATUS PANORAMA_SERVER_InterfaceListener(IPC_ConnectionHandle connectionHandle,
													  IPC_MessageId msgId,
													  uint8_t *message,
													  uint16_t messageLen);


/*===========================================================================*/
/*					   Implementation									  */
/*===========================================================================*/
SYSTEM_STATUS PANORAMA_SERVER_Init(void)
{
	SYSTEM_STATUS status = PANORAMA_AGENT_STATUS_OK;
	IPC_SERVER_Address server_ipc_address;
	memset(&server_ipc_address, 0, sizeof(server_ipc_address));
	PANOS_DECLARE_FUNCTION("PANORAMA_SERVER_Init");
	PANOS_LOG_FN_ENTRY();
	if (init_counter++==0)
	{
		status = SSM_API_Init();
		E(status);
		status = IPC_SERVER_Init();
		E(status);
		status = IPC_SERVER_Create((uint8_t *)PAN_COMPONENT_NAME, PANORAMA_SERVER_VERSION,
								   PANORAMA_SERVER_ControlListener, &server_ipc_address, &my_server.server_ipc_handle);
		E(status);
		status = IPC_SERVER_AddInterface(my_server.server_ipc_handle, (uint8_t *)PANORAMA_INTERFACE_NAME,
								   PANORAMA_SERVER_InterfaceListener);
		E(status);
		status = SSM_API_ComponentRecord_Create(&my_server.ssm_record,(const uint8_t*)PAN_COMPONENT_NAME,
								   &server_ipc_address);
		E(status);
		status = SSM_API_ComponentRecord_Update(my_server.ssm_record);
		E(status);
	}
E_EXIT:
	PANOS_LOG_FN_EXIT(status);
	return status;
}

SYSTEM_STATUS PANORAMA_SERVER_Term(void)
{
	SYSTEM_STATUS status = PANORAMA_AGENT_STATUS_OK;
	PANOS_DECLARE_FUNCTION("PANORAMA_SERVER_Term");
	if (--init_counter==0)
	{
		status = SSM_API_ComponentRecord_Delete(my_server.ssm_record);
		E(status);
		status = IPC_SERVER_Terminate(my_server.server_ipc_handle);
		E(status);
		status = IPC_SERVER_Term();
		E(status);
		status = SSM_API_Term();
		E(status);
		memset(&my_server, 0, sizeof(my_server));
	}
E_EXIT:
	return status;
}

static SYSTEM_STATUS PANORAMA_SERVER_ControlListener(IPC_SERVER_ControlEvent event,
													uint8_t *interfaceName,
													IPC_ClientVersion clientVersion,
													IPC_ConnectionHandle connectionHandle)
{
	return PANORAMA_AGENT_STATUS_OK;
}

static SYSTEM_STATUS PANORAMA_SERVER_InterfaceListener(IPC_ConnectionHandle connectionHandle,
													  IPC_MessageId msgId,
													  uint8_t *message,
													  uint16_t messageLen)
{
	SYSTEM_STATUS status=PANORAMA_AGENT_STATUS_OK;
	PANOS_DECLARE_FUNCTION("PANORAMA_SERVER_InterfaceListener");
	if (Epg_Version == msgId)
	{
		PANDB_SampledParam val = { PAN_PARAM_S_STB_EPG_VERSION, {0,0,0,0}, {.dt = PAN_DATATYPE_string, .ds.string.buf = (char*) message }};
		E_SET((messageLen>1U) && (message[messageLen-1]==0U), status, PANORAMA_AGENT_STATUS_FAILURE); /* note: len includes '\0' at the end */
		PANMW_M2P_CacheParam(&val, false);
	}
	else if (HE_Failure == msgId)
	{
		PAN_API_FailureType type;
		E_SET((messageLen>1U) && (message[messageLen-1]==0U), status, PANORAMA_AGENT_STATUS_FAILURE); /* note: len includes '\0' at the end */
		type = (PAN_API_FailureType)atoi((char*)message);
		if (type==PAN_API_FailureType_ImageServer)
		{
			PANDB_SampledParam val = { PAN_PARAM_D_LAST_IMAGE_SERVER_FAILURE, {0,0,0,0}, {.dt = PAN_DATATYPE_dateTime, .ds.dateTime = PANOS_TIME_GetTime()}};
			PANMW_M2P_CacheParam(&val, true);
		}
		if (type==PAN_API_FailureType_CMDC)
		{
			PANDB_SampledParam val = { PAN_PARAM_D_LAST_CMDC_FAILURE, {0,0,0,0}, {.dt = PAN_DATATYPE_dateTime, .ds.dateTime = PANOS_TIME_GetTime()}};
			PANMW_M2P_CacheParam(&val, true);
		}
		if (type==PAN_API_FailureType_HEP)
		{
			PANDB_SampledParam val = { PAN_PARAM_D_LAST_HEP_FAILURE, {0,0,0,0}, {.dt = PAN_DATATYPE_dateTime, .ds.dateTime = PANOS_TIME_GetTime()}};
			PANMW_M2P_CacheParam(&val, true);
		}
		else /*(type==PAN_API_FailureType_AppStore)*/
		{
			PANDB_SampledParam val = { PAN_PARAM_D_LAST_APP_STORE_FAILURE, {0,0,0,0}, {.dt = PAN_DATATYPE_dateTime, .ds.dateTime = PANOS_TIME_GetTime()}};
			PANMW_M2P_CacheParam(&val, true);
		}
	}
	else if (RFRCU_LastKey == msgId)
	{
		uint32_t lastKeyCode;
		const char* lastKey;
		E_SET((messageLen>1U) && (message[messageLen-1]==0U), status, PANORAMA_AGENT_STATUS_FAILURE); /* note: len includes '\0' at the end */
		lastKeyCode = (PAN_API_FailureType)atoi((char*)message);		
		lastKey = PAN_LOOKUP_Get(keyCode_lookup, lastKeyCode);
		lastKey = (lastKey[0]=='\0') ? USER_INPUT_KEY_NOT_FOUND: lastKey;
		PANDB_SampledParam val1 = { PAN_PARAM_D_RFRCU_LAST_KEY_TIMESTAMP, {0,0,0,0}, {.dt = PAN_DATATYPE_dateTime, .ds.dateTime = PANOS_TIME_GetTime()}};
		PANDB_SampledParam val2 = { PAN_PARAM_S_RFRCU_LAST_KEY_CODE, {0,0,0,0}, {.dt = PAN_DATATYPE_string, .ds.string.buf = (char*) lastKey}};
		PANMW_M2P_CacheParam(&val1, false);
		PANMW_M2P_CacheParam(&val2, false);
	}
	else
	{
		E_GO_ERR("invalid IPC_MessageId");
	}
E_EXIT:
	return status;
}


