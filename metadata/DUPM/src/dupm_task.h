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
*  Task/Module Name  : UPM(User Profile Manager)
*  File Name         : upm_task.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       :
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
typedef enum
{
    DUPM_EV_INVALID,                            /*00*/
    DUPM_EV_NU_NEW_IP,                          /*01*/
    DUPM_EV_NU_CARRIER_LOST,                    /*02*/
    DUPM_EV_PROPERTY_INFO_REQUEST,              /*03*/
    DUPM_EV_SET_PROPERTY_LISTENER,              /*04*/
    DUPM_EV_SET_UPM_SERVER_INFO,                /*05*/
    DUPM_EV_HANDLE_CMDC_RESPONSE,               /*06*/
    DUPM_EV_POLL_PROPERTY_INFO,                 /*07*/
    DUPM_EV_HTTP_WRITE_CB,                      /*08*/
    DUPM_EV_HTTP_ASYNC_RESP_CB,                 /*09*/
    DUPM_EV_PROP_LISTENER_REG,                  /*10*/
    DUPM_EV_SET_SMART_CARD_INFO,                /*11*/
    DUPM_EV_ON_DEMAND_SYNC_PROP_REQ,            /*12*/
    DUPM_EV_SAC_UP,                             /*13*/
    DUPM_EV_SAC_DOWN,                           /*14*/
    DUPM_EV_RETRY_PROPERTY_INFO,                /*15*/
    DUPM_EV_TRIGGER_PROPERTY_INFO_CACHE_REQUEST,/*16*/
    DUPM_EV_HANDLE_UPDATE_NOTIFICATION,         /*17*/
    DUPM_EV_MAX                                 /*18*/
}DUPM_TASK_EVENT;

typedef struct
{
    DUPM_API_UPM_SERVER_INFO server_info;
}PL_DUPM_UPM_SERVER_INFO;

typedef enum
{
    DUPM_REQUEST_SERVER_TYPE_UNDEF,
    DUPM_REQUEST_SERVER_TYPE_DUPM,
    DUPM_REQUEST_SERVER_TYPE_CMDC,
    DUPM_REQUEST_SERVER_TYPE_LAST_VALUE
}DUPM_REQUEST_SERVER_TYPE;

typedef struct
{
    DUPM_TASK_EVENT event;
    void *payload;
}PL_DUPM_TASK_MSG;

typedef struct
{
    DUPM_TASK_EVENT event;
    STATUS (*event_handler)(PL_DUPM_TASK_MSG *);
}DUPM_EV_HANDLER;

typedef struct
{
    DUPM_API_PROPERTY *prop_type_list;
    uint32_t           number_of_prop;
    /* If required, more fields can be added */
} PL_DUPM_SYNC_PROPERTY_INFO;


typedef struct
{
    DUPM_API_PARAM_SMART_CARD_INFO dupm_card_info;
}PL_DUPM_SC_INFO;

void *DUPM_Task(void *p_payload);

SYSTEM_STATUS DUPM_PostEvent(PL_DUPM_TASK_MSG *msg);

