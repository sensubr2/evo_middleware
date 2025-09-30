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
*  File Name         : vcpwsc_task.h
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

#ifndef _VCPWSC_TASK_H_
#define _VCPWSC_TASK_H_

#include "vcpwsc_api.h"

typedef enum _vcpwsc_task_event_
{
    VCPWSC_EV_INVALID,                    /*0*/
    VCPWSC_EV_SET_SERVER_INFO,            /*1*/
    VCPWSC_EV_SEND_REQUEST,               /*2*/
    VCPWSC_EV_CANCEL_REQUEST,             /*3*/
    VCPWSC_EV_DESTROY_REQUEST,            /*4*/
    VCPWSC_EV_HTTP_WRITE_CB,              /*5*/
    VCPWSC_EV_HTTP_ASYNC_RESP_CB,         /*6*/
    VCPWSC_EV_MAX                         /*7*/
}VCPWSC_TASK_EVENT;

typedef struct _vcpwsc_request_info_
{
    ULONG                    stb_catalog_id;                                    /* STB catlog ID */
    ULONG                    stb_region_id;                                     /* STB region ID */
    UBYTE                    language[VCPWSC_LANGUAGE_CODE_LEN];                /* ISO language code */
    VCPWSC_API_VERSION_ID    api_version_id;                                    /* API version ID */
    ULONG                    stb_id                ;                            /* STB ID */
    UBYTE                    voice_command_text[VOICE_COMMAND_TEXT_MAX_LEN+1U]; /* voice command text. +1U to hold '\0' incase VOICE_COMMAND_TEXT_MAX_LEN reached */
}VCPWSC_REQUEST_INFO;

typedef struct _pl_vcpwsc_send_request_msg_
{
    VCPWSC_REQUEST_INFO     *request_info;
    VCPWSC_API_RESPONSE_CB   response_clbk;
    VCPWSC_API_HANDLE        request_handle;
    ULONG                    param_type_mask;
}PL_VCPWSC_SEND_REQUEST_MSG;

typedef struct _pl_vcpwsc_task_msg_
{
    VCPWSC_TASK_EVENT event;
    void *payload;
}PL_VCPWSC_TASK_MSG;

typedef struct _vcpwsc_ev_handler_
{
    VCPWSC_TASK_EVENT event;
    VCPWSC_API_STATUS (*event_handler)(PL_VCPWSC_TASK_MSG *);
}VCPWSC_EV_HANDLER;

void *VCPWSC_Task(void *data);
SYSTEM_STATUS VCPWSC_PostEvent(PL_VCPWSC_TASK_MSG *msg);
SYSTEM_STATUS VCPWSC_CreateQueue(void);
void VCPWSC_DestroyQueue(void);

#endif /* !_VCPWSC_TASK_H_ */

