/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Core4
*  Task/Module Name    :  XTV. Playback
*  File Name           :  plbsvm.h
*  Author              :  Anxo Cerqueiro
*  Originated          :  07/10/03 13:35:55
*
*  Description         :  Playback interface for Service Monitor
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   CERQUEIA  $$Date:   Oct 13 2003 12:37:30  $
*
******************************************************************************/

#ifndef PLBSVM_HEADER
#define PLBSVM_HEADER


#define PLB_REAL_TIME_SPEED     (1000)
#define PLB_PAUSED_SPEED        (0)

typedef enum
{
	PLAYBACK_ES_STOPPED,
	PLAYBACK_ES_RUNNING
} PLAYBACK_ES_STATUS;

typedef enum
{
	SERVICE_AUTHORISED,
	SERVICE_NOT_AUTHORISED
} PLAYBACK_CA_SERVICE_STATUS;

typedef struct
{
	char *ip_addr;
	char *content_uri;

}PLAYBACK_STREAMING_INFO;

typedef struct
{
    ULONG    connection_manager_id;     /* Connection manager Identifier */
    ULONG    http_request_id;           /* HTTP request Identifier */
    UBYTE*   unique_device_name;        /* unique device name */
}VERTICAL_PLAYBACK_STREAMING_INFO;

typedef struct
{
    char *ip_addr;
    char *content_uri;
}PLAYBACK_TRANSFER_INFO;

STATUS PlbOpenPlayback(XCONNECTION xconnection, UBYTE *file_name, BOOLEAN drm_protected);

STATUS PlbStartPlayback(XCONNECTION xconnection);
STATUS PlbStopPlayback(XCONNECTION xconnection);
STATUS PlbEndPlayback(XCONNECTION xconnection);
STATUS PlbSetPlayPosition(void *payload);
STATUS PlbSetPlaySpeed(void *payload);
STATUS PlbReachedBOF(XCONNECTION xconnection);
STATUS PlbReachedEOF(XCONNECTION xconnection);
STATUS PlbNewCAServiceStatus(XCONNECTION xconnection, PLAYBACK_CA_SERVICE_STATUS service_ca_status);
STATUS PlbNewAudioStatus(XCONNECTION xconnection, PLAYBACK_ES_STATUS audio_status);
STATUS PlbNewVideoStatus(XCONNECTION xconnection, PLAYBACK_ES_STATUS video_status);
STATUS PlbGetFileTag(XCONNECTION xconnection, TAG *file_tag);
STATUS PlbNwReadTimeOut(XCONNECTION xconnection);
STATUS SVM_GetContentStreamingInfo(XCONNECTION xconnection, PLAYBACK_STREAMING_INFO *streaming_info);
STATUS SVM_GetContentStreamingErrorCode(XCONNECTION xconnection, ULONG *error_code);
STATUS SVM_GetContentTransferInfo(XCONNECTION xconnection, PLAYBACK_TRANSFER_INFO *streaming_info);

#endif /* PLBSVM_HEADER */
