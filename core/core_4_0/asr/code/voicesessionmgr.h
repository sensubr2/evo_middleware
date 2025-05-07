/*****************************************************************************
*  Copyright (c) 1996-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  ASR
*  File Name           :  voicesessionmgr.h
*  Author              :  Vasundhara Kamat
*  Originated          :  Mar 17, 2017
*
*  Description         :  Header file for all Events and interfaces
*                           that enter the voice recognition task
*
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*  $Revision:   1.0  $$Author:   vasundhara  $$Date:   Mar 17 2017 11:41:34  $
*
******************************************************************************/

#ifndef VOICESESSIONMGR_HEADER
#define VOICESESSIONMGR_HEADER

STATUS HandleVrAppEvents(ULONG event, void *payload);
STATUS HandleAudioSourceEvents(ULONG event, void *payload);
STATUS HandleVrPluginEvents(ULONG event, void *payload);
VOICE_RESPONSE_STATUS GetVoiceResponseStatus(VR_API_STATUS vr_status);
void VoiceStreamDataCb(VR_API_STREAMING_INFO *stream_info);
void VoiceResponseCb(VR_API_RESPONSE_CB_INFO *response);
void VoiceFinalResponseStatusCB(VR_API_FINAL_RESPONSE *final_response);
void VoiceConnectionStatusCB(VR_API_CONN_STATUS_INFO *connStatus);
STATUS AudioDataSourceNotifyCB(USHORT event, ULONG client_id, void *payload);
VOICE_ERROR_RESP_ID ConvertSourceErrToVoiceResponseErr(AUDIO_DATA_SRC_ERROR_ID error_id);
VOICE_ERROR_RESP_ID ConvertVRErrToVoiceResponseErr(VR_API_ERROR_ID error_id);
#endif /* #ifndef VOICESESSIONMGR_HEADER */

