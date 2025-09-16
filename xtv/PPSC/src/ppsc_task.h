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
*  Task/Module Name  : PPSC
*  File Name         : ppsc_task.h
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : Contains the declaration of functions and data structures
*                      for PPSC task.
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

/* Event types handled by PPSC task */
typedef enum _ppsc_task_event
{
    PPSC_EV_INVALID,                        /*00*/ /* Invalid PPSC event type. */
    PPSC_EV_DESTROY_REQUEST,                /*01*/ /* PPSC event type for destroy request. */
    PPSC_EV_PERFORM_REQUEST,                /*02*/ /* PPSC event type for perform request. */
    PPSC_EV_HTTP_WRITE_CB,                  /*03*/ /* PPSC event type for HTTP write callback. */
    PPSC_EV_HTTP_ASYNC_RESP_CB,             /*04*/ /* PPSC event type for HTTP async response callback. */
    PPSC_EV_SET_CONFIG_PARAMS,              /*05*/ /* PPSC event type for setting config params. */
    PPSC_EV_DESTROY_RESPONSE,               /*06*/ /* PPSC event type for destroy response. */
    PPSC_EV_CANCEL_REQUEST,                 /*07*/ /* PPSC event type for cancel request. */
    PPSC_EV_MAX                             /*08*/ /* maximum value for PPSC event types. */
}PPSC_TASK_EVENT;

/* payload of PPSC task message */
typedef struct _pl_ppsc_task_msg
{
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t            event;          /* PPSC task event type */
    void                *payload;       /* Payload of PPSC event */
    size_t            payload_size;   /* Payload size of PPSC event */
#else
    PPSC_TASK_EVENT     event;          /* PPSC task event type */
    void                *payload;       /* Payload of PPSC event */
    uint32_t            payload_size;   /* Payload size of PPSC event */
#endif
}PL_PPSC_TASK_MSG;

/* payload for PPSC perform request event */
typedef struct _ppsc_perform_req_payload
{
    PPSC_API_REQUEST_HANDLE     request_handle;  /* Request handle of PPSC */
    PPSC_TAG                    user_tag;        /* User tag for specific PPSC request */
    PPSC_API_RESPONSE_LISTENER  listener;        /* Client listener for PPSC response */
}PPSC_PERFORM_REQ_PAYLOAD;

/* Handler payload for PPSC task event */
typedef struct _ppsc_ev_handler
{
    PPSC_TASK_EVENT event;                       /* PPSC task event type */
    SYSTEM_STATUS (*event_handler)(void *);      /* Handler for PPSC event */
}PPSC_EV_HANDLER;

void *PPSC_Task(void *p_payload);

SYSTEM_STATUS PPSC_PostEvent(PL_PPSC_TASK_MSG *msg);

