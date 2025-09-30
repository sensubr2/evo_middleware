/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : VCPWSC(voice command parsing web server client)
*  File Name         : vcpwsc_mgr.h
*  Author            : Vasundhara Kamat
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _VCPWSC_MGR_H_
#define _VCPWSC_MGR_H_

#define VCPWSC_MAX_NUM_REQUESTS           (1)

#define VCPWSC_SESSION_INVALID_HANDLE     (0)

#define CHECK_SYSTEM_STATUS_AND_UPDATE_LEVEL(status,init_level,level_value) \
    VCPWSC_DBG(("status[0x%X] init_level[%d] level_value[%d]",   \
        status,init_level,level_value));                         \
    if(SYSTEM_STATUS_IS_OK(status))                              \
        (init_level = level_value);                              \
    else                                                         \
        break;


typedef struct _vcpwsc_server_info_
{
    UBYTE *server_address;
    UBYTE timeout;
}VCPWSC_SERVER_INFO;

typedef struct _vcpwsc_session_
{
    VCPWSC_API_HANDLE         request_handle;    /* Unique identifier to track the request */
    BOOLEAN                   in_use;            /* Session used/unused */
    VCPWSC_REQUEST_INFO       request_info;      /* request params */
    HTTP_API_Handle_t        *http_handle;       /* HTTP session handle*/
    HTTP_API_Slist_t         *http_header_list;  /* HTTP headers list */
    VCPWSC_API_RESPONSE_CB    response_cb;       /* Response callback*/
    BOOLEAN                   cancel_requested;  /* Maintained to handle cleanup */
} VCPWSC_SESSION;

BOOLEAN VCPWSC_IsVcpwsServerAddressSet(void);
UBYTE* VCPWSC_GetServerUrl(void);
UBYTE* VCPWSC_GetApiVersionString(_in_ VCPWSC_API_VERSION_ID api_version_id);
void VCPWSC_SessionInit(void);
VCPWSC_API_STATUS VCPWSC_SessionGetObjByReqHandle(_in_ VCPWSC_API_HANDLE request_handle, _out_ VCPWSC_SESSION **session_obj);
VCPWSC_API_STATUS VCPWSC_SessionGetObjByHttpHandle(_in_ HTTP_API_Handle_t *http_handle, _out_ VCPWSC_SESSION **session_obj);
void VCPWSC_SessionReleaseObj(_in_ VCPWSC_SESSION *session_obj);
VCPWSC_API_STATUS VCPWSC_SetServerInfo(_in_ PL_VCPWSC_TASK_MSG *msg);
VCPWSC_API_STATUS VCPWSC_SendRequest(_in_ PL_VCPWSC_TASK_MSG *msg);
VCPWSC_API_STATUS VCPWSC_CancelRequest(_in_ PL_VCPWSC_TASK_MSG *msg);
VCPWSC_API_STATUS VCPWSC_DestroyRequest(_in_ PL_VCPWSC_TASK_MSG *msg);
#ifdef GCC_X86_BUILD
void VCPWSC_SetSessionStatusByReqReqHandle(_in_ VCPWSC_API_HANDLE request_handle , _in_ BOOLEAN session_status);
#endif

#endif /* !_VCPWSC_MGR_H_ */

