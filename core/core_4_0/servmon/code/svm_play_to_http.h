/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE 1.5
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  svm_content_streaming.h
*  Author              :
*  Originated          :
*
*  Description         :  Header file for Content Streaming.h
*                      :
*
******************************************************************************
*
*
******************************************************************************/

#ifndef SVM_PLAY_TO_HTTP_INCLUDED
#define SVM_PLAY_TO_HTTP_INCLUDED

#define SVM_PLAY_TO_HTTP_URL_MAX_LENGTH               1024

#define SVM_PLAY_TO_HTTP_MAX_NUMBER_OF_SESSIONS        (MAX_NUMBER_OF_TRANSCODER_SESSIONS * 2)


/* These functions shall be called only from serivce monitor context. */
extern void SVM_PlayToHttpInit(void);
extern STATUS SVM_AddPlayToHttpClient(SVM_REMOTE_DEVICE *new_client, ULONG *client_id);
extern STATUS SVM_RemovePlayToHttpClient(ULONG client_id);
extern STATUS SVM_GetDRMSessionIDByXconnection(XCONNECTION xconnection, ULONG *drm_session_id);
extern void SVM_NotifyPlayToHttpStartError(ULONG client_dev_id, ULONG error_code);
extern void SVM_NotifyPlayToHttpError(XCONNECTION xcon, ULONG error_code);
void SVM_SetPlayToHttpContextParams(ULONG client_id, ULONG profile_id, UBYTE* content_identifier, CONTEXT *play_to_http_context);

#endif /* !SVM_PLAY_TO_HTTP_INCLUDED */

