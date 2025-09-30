/*****************************************************************************
*  Copyright (c) 2011       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        		: Evolution
*  Task/Module Name    	: Rendering Control Service
*  File Name           		: umr_rcs_priv.h
*  Author              			: Sujit P
*  Originated          		: 16/01/2012
*
*  Description         		: Support for rendering control service.
*
*
******************************************************************************/
#ifndef _UMS_RCS_PRIV_H_
#define _UMS_RCS_PRIV_H_

#define UMR_RCS_COMM_ACCP_DELAY (10000)
#define UMR_RCS_LAST_CHANGE_DELAY (200)


#define RCS_NO_ERROR 0
#define RCS_ERROR_INVALID_ARGS 402
#define RCS_ERROR_ACTION_FAILED 501
#define RCS_ERROR_INVALID_PRESET_NAME 701
#define RCS_ERROR_INVALID_INSTANCE_ID 702
#define RCS_ERROR_INVALID_CHANNEL 703


/*As per API document*/
#define RCS_CMD_LEN 1
#define RCS_CMD_DESC_LEN 2
#define RCS_PRIV_DATA_LEN 4
#define RCS_STATUS_DATA_LEN 4

#define RCS_MUTE_VALUE_LEN 1
#define RCS_CHAN_VALUE_LEN 1
#define RCS_VOLUMEDB_VALUE_LEN 2
#define RCS_INDEX_SET_RESPONSE_DESC  (0)
#define RCS_INDEX_STATUS_UPDATE_RESPONSE (0)
#define RCS_INDEX_SET_RESPONSE_STATUS  (1)   /* 1 set resp + 4byte status + 12 reserved + 1 command */
#define RCS_INDEX_STATUS_UPDATE_DESC_LENGTH (1)
#define RCS_INDEX_STATUS_UPDATE_COMMAND_DESC_LENGTH (3) /*Ex in update status mute_desc_length is 4th byte*/

typedef struct _UMR_RCS_PL_ACTION_REQUEST_
{
    SSM_UPNP_ServiceHdl service_handle;
    SYSTEMUTIL_XML_Node_t action_request;
    SYSTEMUTIL_XML_Node_t action_result;
    UBYTE action_name[64];
    void *cookie;
} UMR_RCS_PL_ACTION_REQUEST;

#define GET_UBYTE(p_byte)   	((UBYTE)*(p_byte))
#define GET_USHORT(p_byte)  (USHORT)((USHORT)*(p_byte) << 8 | *(p_byte+1))
#define GET_SHORT(p_byte)  	(SHORT)((SHORT)*(p_byte) << 8 | *(p_byte+1))
#define GET_12BIT(p_byte)  	(USHORT)((USHORT)(*(p_byte) & 0x0F) << 8 | *(p_byte+1))
#define GET_24BIT(p_byte)   	(int)((int)*p_byte<<16 | (int)*(p_byte+1)<<8 | *(p_byte+2))
#define GET_ULONG(p_byte)   	(ULONG)((ULONG)*(p_byte) << 24 | (ULONG)*(p_byte+1) << 16 |\
                                    		(ULONG)*(p_byte+2) << 8 | *(p_byte+3))

extern SYSTEMALARM_ALARM_HANDLE g_rcs_comm_accp_alarm_handle;
extern SYSTEMALARM_ALARM_HANDLE g_rcs_lastchange_alarm_handle;

char* UMR_RCS_GetErrorStringFromErrorCode(const int32_t error_code);


#endif

