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
*  File Name           :  svm_client.h
*  Author              :
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*
******************************************************************************/

#ifndef SVM_CLIENT_INCLUDED
#define SVM_CLIENT_INCLUDED

#define SVM_CLIENT_MAX_NUMBER_OF_CLIENTS        (MAX_CONTENT_STREAMING_CONTEXT + MAX_CONTENT_TRANSFER_CONTEXT)

#define SVM_CLIENT_CONTENT_URI_MAX_LENGTH       1024

typedef enum SVM_CLIENT_INFO_TYPE
{
    SVM_CLIENT_INFO_TYPE_UNDEF                  = 0,

    SVM_CLIENT_INFO_TYPE_VERTICAL_DEVICE_INFO   = 1,
    SVM_CLIENT_INFO_TYPE_HORIZONTAL_DEVICE_INFO = 2,

    SVM_CLIENT_INFO_TYPE_LAST                   = 255

}SVM_CLIENT_INFO_TYPE;


typedef enum SVM_CLIENT_PARAMS_TYPE
{
    SVM_CLIENT_PARAMS_TYPE_UNDEF                                    = 0,

    SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_REMOTE_DEVICE_ID  = 1,
    SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_CONTENT_URI       = 2,
    SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_DRM_SESSION_ID    = 3,
    SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_MS_COOKIE         = 4,

    SVM_CLIENT_PARAMS_TYPE_VERTICAL_DEVICE_INFO_REMOTE_DEVICE_ID    = 10,
    SVM_CLIENT_PARAMS_TYPE_VERTICAL_DEVICE_INFO_CM_ID               = 11,
    SVM_CLIENT_PARAMS_TYPE_VERTICAL_DEVICE_INFO_HTTP_REQ_IDENTIFIER = 12,
    SVM_CLIENT_PARAMS_TYPE_VERTICAL_DEVICE_INFO_DRM_SESSION_ID      = 13,

    SVM_CLIENT_PARAMS_TYPE_LAST                                     = 255

}SVM_CLIENT_PARAMS_TYPE;

typedef struct SVM_CLIENT_PARAMS
{
    SVM_CLIENT_PARAMS_TYPE client_params_type; /* client params type */

    union params
    {
        SVM_REMOTE_DEVICE_ID   remote_device_id; /* vertical and horizantal */ 
        char                   *content_uri;     /* horizantal - Input incase of SetInfo and output incase of GetInfo */
        ULONG                  drm_session_id;   /* vertical and horizantal */
        LONG                   cm_id;            /* vertical */
        ULONG                  http_request_identifier; /* vertical */
        void                   *ms_cookie;       /* horizontal */
    } params;
} SVM_CLIENT_PARAMS;

STATUS SVM_ClientInitialize(void);

STATUS SVM_ClientGetFreeSlot(SVM_CLIENT_INFO_TYPE client_info_type,
                             ULONG *client_id);

STATUS SVM_ClientFreeSlot(ULONG client_id);

STATUS SVM_ClientSetInfo(ULONG client_id,
                         SVM_CLIENT_PARAMS *client_params);

STATUS SVM_ClientGetInfo(ULONG client_id,
                         SVM_CLIENT_PARAMS *client_params);
STATUS SVM_ClientGetIdByRemoteDeviceId(SVM_REMOTE_DEVICE_ID remote_device_id, 
				ULONG *client_id);

#endif /* !SVM_CLIENT_INCLUDED */

