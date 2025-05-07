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

#ifndef SVM_REMOTE_DEVICE_INCLUDED
#define SVM_REMOTE_DEVICE_INCLUDED

#ifndef SVM_REMOTE_DEVICE_NAME_MAX_LENGTH
#define SVM_REMOTE_DEVICE_NAME_MAX_LENGTH       256     /* Make it Configurable */
#endif /* !SVM_REMOTE_DEVICE_NAME_MAX_LENGTH */

#define SVM_REMOTE_DEVICE_IP_MAX_LENGTH         46

/* If not define define it as 0 */
#ifndef MAX_NUMBER_OF_VERTICAL_STREAMING_SESSIONS
#define MAX_CONTENT_STREAMING_VERTICAL_CLIENT_DEVICES   0
#else
#define MAX_CONTENT_STREAMING_VERTICAL_CLIENT_DEVICES   (2*MAX_NUMBER_OF_VERTICAL_STREAMING_SESSIONS)

#endif


#ifndef MAX_NUMBER_OF_HORIZONTAL_STREAMING_SESSIONS
/* If MAX_NUMBER_OF_TRANSCODER_SESSIONS defined then use it, tatasky is using MAX_NUMBER_OF_TRANSCODER_SESSIONS for horizontal devices */
#ifdef MAX_NUMBER_OF_TRANSCODER_SESSIONS
#define MAX_CONTENT_STREAMING_HORIZONTAL_CLIENT_DEVICES   (2*MAX_NUMBER_OF_TRANSCODER_SESSIONS)
#else
#define MAX_CONTENT_STREAMING_HORIZONTAL_CLIENT_DEVICES   0
#endif
#else
#define MAX_CONTENT_STREAMING_HORIZONTAL_CLIENT_DEVICES   (2*MAX_NUMBER_OF_HORIZONTAL_STREAMING_SESSIONS)
#endif

#define MAX_CONTENT_STREAMING_CLIENT_DEVICES    (MAX_CONTENT_STREAMING_VERTICAL_CLIENT_DEVICES + MAX_CONTENT_STREAMING_HORIZONTAL_CLIENT_DEVICES)

#ifndef MAX_CONTENT_TRANSFER_CLIENT_DEVICES
#define MAX_CONTENT_TRANSFER_CLIENT_DEVICES		0
#endif


#define SVM_MAX_REMOTE_DEVICE                   MAX_CONTENT_STREAMING_CLIENT_DEVICES + MAX_CONTENT_TRANSFER_CLIENT_DEVICES
#define SVM_REMOTE_DEVICE_ID_INVALID            0


typedef UBYTE       SVM_REMOTE_DEVICE_ID;

typedef struct _svm_client_device
{
    char dev_name[SVM_REMOTE_DEVICE_NAME_MAX_LENGTH];
    char dev_ip[SVM_REMOTE_DEVICE_IP_MAX_LENGTH];

}SVM_REMOTE_DEVICE;

/* These functions shall be called only from serivce monitor context. */
extern STATUS SVM_AddRemoteDevice(SVM_REMOTE_DEVICE *new_client, SVM_REMOTE_DEVICE_ID *client_dev_id);
extern STATUS SVM_RemoveRemoteDevice(SVM_REMOTE_DEVICE_ID client_dev_id);
extern STATUS SVM_GetRemoteDeviceInfo(SVM_REMOTE_DEVICE_ID client_dev_id, SVM_REMOTE_DEVICE **client_dev_info);
extern STATUS SVM_GetRemoteDeviceIdByDeviceName(UBYTE *device_name, SVM_REMOTE_DEVICE_ID *remote_dev_id);
#endif /* !SVM_REMOTE_DEVICE_INCLUDED */

