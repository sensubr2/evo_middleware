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
*  File Name           		: umr_rcs_actions.h
*  Author              			: Sujit P
*  Originated          		: 16/01/2012
*
*  Description         		: Support for rendering control service.
*
*
******************************************************************************/
#ifndef _UMR_RCS_ACTIONS_H_
#define _UMR_RCS_ACTIONS_H_

/*
The following channel spatial positions are defined:
• Master (Master)
• Left Front (LF)
• Right Front (RF)
• Center Front (CF)
• Low Frequency Enhancement (LFE) [Super woofer]
• Left Surround (LS)
• Right Surround (RS)
• Left of Center (LFC) [in front]
• Right of Center (RFC) [in front]
• Surround (SD) [rear]
• Side Left (SL) [left wall]
• Side Right (SR) [right wall]
• Top (T) [overhead]
• Bottom (B) [bottom]
*/
/*
The following channel spatial positions are defined:*/
#ifdef RCS_FUTURE_SUPPORT
#define RCS_NUM_CHANNELS_SUPPORTED 	14
#define RCS_CHANNEL_MASTER 			0 			/*Master (Master)*/
#define RCS_CHANNEL_LF 					1			/*Left Front (LF)*/
#define RCS_CHANNEL_RF 					2			/*Right Front (RF)*/
#define RCS_CHANNEL_CF 					3			/*Center Front (CF)*/
#define RCS_CHANNEL_LFE 				4			/*Low Frequency Enhancement (LFE) [Super woofer]*/
#define RCS_CHANNEL_LS 					5			/*Left Surround (LS)*/
#define RCS_CHANNEL_RS 					6			/*Right Surround (RS)*/
#define RCS_CHANNEL_LFC 				7			/*Left of Center (LFC) [in front]*/
#define RCS_CHANNEL_RFC 				8			/*Right of Center (RFC) [in front]*/
#define RCS_CHANNEL_SD					9			/*Surround (SD) [rear]*/
#define RCS_CHANNEL_SL					10			/*Side Left (SL) [left wall]*/
#define RCS_CHANNEL_SR					11			/*Side Right (SR) [right wall]*/
#define RCS_CHANNEL_T					12			/*Top (T) [overhead]*/
#define RCS_CHANNEL_B					13			/*Bottom (B) [bottom]*/
#define RCS_CHANNEL_INVALID			255
#define RCS_COMMAND_DESC_MAX_SIZE 	(80)
#else  /*ELSE case for WP3*/
#define RCS_NUM_CHANNELS_SUPPORTED 	1 /* Currently we support only "Master" . If increased in future extend this*/
#define RCS_CHANNEL_MASTER 			0
#define RCS_CHANNEL_INVALID			255
#define RCS_COMMAND_DESC_MAX_SIZE 	(30)
#endif

#define RCS_SET_DESC_HEADER_SIZE 	3
#define RCS_MUTE_DESC_LEN_FIELD_SIZE 	1
#define RCS_VOL_DESC_LEN_FIELD_SIZE 	1
#define RCS_SET_RESPONSE_PRIVATE_DATA_LEN 12

void UMR_RCS_ActionGetHandler(UMR_EVENT event,void *payload);
void UMR_RCS_ActionSetHandler(UMR_EVENT event,void *payload);
void UMR_RCS_ActionListPresetHandler(UMR_EVENT event, void *payload);
void UMR_RCS_ActionSelectPresetHandler(UMR_EVENT event, void *payload);
void UMR_RCS_PendingActionHandler(UMR_EVENT event, void *payload);

int32_t UMR_RCS_GenerateGetMuteResponse(SYSTEMUTIL_XML_Node_t rcs_action_req,SYSTEMUTIL_XML_Element_t  rcs_resp_elem);
int32_t UMR_RCS_GenerateGetVolumeDBResponse(SYSTEMUTIL_XML_Node_t rcs_action_req,SYSTEMUTIL_XML_Element_t  rcs_resp_elem);
int32_t UMR_RCS_GenerateGetVolumeDBRangeResponse(SYSTEMUTIL_XML_Node_t rcs_action_req,SYSTEMUTIL_XML_Element_t  rcs_resp_elem);

SYSTEM_STATUS UMR_RCS_SendSetActionResponse(void *payload, int32_t l_action_status);
int32_t UMR_RCS_ParseGenerateDesc(UMR_EVENT event,void *payload,UBYTE ** set_desc);
int32_t UMR_RCS_ParseGenerateSetVolumeDBDesc(UMR_EVENT event,void *payload,UBYTE **set_desc);
int32_t UMR_RCS_ParseGenerateSetMuteDesc(UMR_EVENT event,void *payload,UBYTE ** set_desc);
void UMR_RCS_UpdateStatusHandler(UMR_EVENT event, void* payload);
void UMR_RCS_UpdateLastChangeVariable(UMR_EVENT event,void *payload);
void UMR_RCS_COMM_ACCP_UpdateTimerExpiryHandler(UMR_EVENT event, void * payload);


#endif

