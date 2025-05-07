/*
* Copyright (c) Synamedia Limited 2021
*
* P R O P R I E T A R Y & C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* Synamedia Limited and may not be used except in accordance with the terms
* of the licence that you have entered into with Synamedia Limited.
* Use of this material without an express license from Synamedia Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*/

/**
  * ============================
  * provision_task.h
  * ============================
  * @brief This file contains the the declarations for provision init module
  */

#ifndef PROV_MGR_TASK_H
#define PROV_MGR_TASK_H

#define VALID_PROVISION_EVENT(event)             ((event > EV_INVALID) && (event < EV_MAX))

#define MAX_NO_OF_PROVISIONING_SUPPORTED         (1)

#define PROVISON_HANDLE_INVALID                  (0xFFFFFFFFUL)
#define PROVISON_INDEX_INVALID                   (0xFFFFFFFFUL)
#define PROVISON_INVALID_TIME                    (0xFFFFFFFFUL)

#define HTTP_RESP_BUFFER_SIZE                    (8*1024)


#define MILLI_SECONDS_PER_SEC                    (1000)
#define PROVISION_MAX_APP_NAME_LENGTH            (64)

typedef enum _provision_task_event               /* Different type of events hadled by provsion task */
{
    EV_INVALID,                            /*00*/
    EV_GET_STATUS,                         /*01*/
    EV_PROV_TRIGGER_TIMER_EXPIRED,         /*02*/
    EV_XPROV_ASYNC_RESP,                   /*03*/
    EV_XPROV_ASYNC_RESP_TIMEOUT,           /*04*/
    EV_HTTP_ASYNC_RESP_CB,                 /*05*/
    EV_RETRY_PROVISIONING            ,     /*06*/
    EV_NU_NEW_IP,                          /*07*/
    EV_NU_CARRIER_LOST,                    /*08*/
    EV_NU_MANUAL_PROV_TRIGGER,             /*09*/
    EV_NU_SET_APP_STATE,                   /*10*/
    EV_MAX                                 /*11*/
}PROVISION_TASK_EVENT;

typedef enum _timer_type
{
    TIMER_TYPE_INVLAID,
    TIMER_TYPE_PROVISIONING_TRIGGER,                     /* 01 Random timer triggered to initiate the provisioning*/
    TIMER_TYPE_XPROV_ASYNC_RESP_GET_STATUS,              /* 02 To handle the callback of ASYNC call missing use case for get status */
    TIMER_TYPE_XPROV_ASYNC_RESP_GET_CHLNG,               /* 03 To handle the callback of ASYNC call missing use case for get challenge */
    TIMER_TYPE_XPROV_ASYNC_RESP_SET_BLOB,                /* 04 To handle the callback of ASYNC call missing use case for set blob */
    TIMER_TYPE_XPROV_ASYNC_RESP_SET_SRVR_PROV_STATUS,    /* 05 To handle the callback of ASYNC call missing use case for set srvr prov status */
    TIMER_TYPE_XPROV_ASYNC_RESP_GET_SRVR_PAYLOAD,        /* 06 To handle the callback of ASYNC call missing use case for Get Server payload request */
    TIMER_TYPE_PROVISION_RETRY,                          /* 07 Timer for retrying provision on error case */
    TIMER_TYPE_MAX
}TIMER_TYPE;

typedef enum _provison_state                              /* Different states the provision module undergo */
{
    STATE_STOPPED,                                       /*00*/
    STATE_START_PROVISIONING,                            /*01*/
    STATE_GET_CHALLENGE,                                 /*02*/
    STATE_GET_DRM,                                       /*03*/
    STATE_GET_DRM_RETRY,                                 /*04*/
    STATE_SET_DRM,                                       /*05*/
    STATE_REPORT_STATUS_TO_SRVR,                         /*06*/
    STATE_REPORT_STATUS_TO_SRVR_RETRY,                   /*07*/
    STATE_SET_SRVR_PROV_STATUS,                          /*08*/
    STATE_COMPLETE                                       /*09*/
}PROVISION_STATE;


typedef struct _provision_type                          /* Used to cache the supported provisioning names */
{
    uint8_t provisioning_name[XPROV_NAME_SIZE];           /* Name of the provision type */
}PROVISION_TYPE;

typedef struct _pl_timer                                 /* Common payload for different type of timers */
{
    PROVISION_HANDLE prov_handle;                         /* Handle binded with the specific provisioning name */
    TIMER_TYPE timer_type;                                /* Type of the running timer */
    int32_t time_in_ticks;
}PL_TIMER;

typedef struct _pl_app_state                              /* playload for OTT app state */
{
    PROVISION_INFO_APP_ID app_id;                         /* Provision module app IDs*/
    PROVISION_APP_STATE app_state;                        /* app state*/
    uint8_t provisioning_name[XPROV_NAME_SIZE];           /* Name of the provision type */
}PL_APP_STATE;


/***********  Declarations for the  data provided by XPROV helper spec **********/

typedef struct _pl_prov_status_cb
{
    uint8_t provisioning_name[XPROV_NAME_SIZE];           /* Name of the provisioning */
    uint32_t provision_status;                            /* Refer XPROV_PROVISIONING_STATUS_ in XPROV_HELPER.H */
}PL_PROV_STATUS_CB;

typedef struct _pl_challenge_cb
{
    uint8_t provisioning_name[XPROV_NAME_SIZE];                     /* Name of the provisioning for which challenge is notified */
    uint8_t challenge_string[XPROV_CHALLENGE_STRING_LENGTH_MAX];    /* Challenge string to be sent with prov req to server
                                                                       To Do : Currently defined as static, May need to change later*/
    uint32_t size;                                                  /* Size of the challenge string */
}PL_CHALLENGE_CB;

typedef struct _pl_set_blob_status_cb
{
    uint32_t set_blob_status;                                       /* Refer XPROV_PROVISIONING_STATUS_ in XPROV_HELPER.H */
    uint32_t initiate_callback;                                     /* 0 indicates callback to server not required, 1 - callback required*/
    uint32_t callbackPayloadSize;                                   /* Size of the payload to be sent to server */
    uint8_t callback_payload[XPROV_BLOB_STATUS_STRING_LENGTH_MAX];  /* Payload to be sent to server,
                                                                       Currently defined as static, May need to change later*/
    uint8_t provisioning_name[XPROV_NAME_SIZE];

}PL_SET_BLOB_STATUS_CB;


typedef struct _pl_prov_reset_cb
{
    uint8_t provisioning_name[XPROV_NAME_SIZE];                     /* Name of the provisioning to be reset */
}PL_PROV_RESET_CB;

typedef struct _pl_set_srvr_prov_status_cb
{
    uint32_t status;                                                /* Status of setting the server prov status to platform */
    uint8_t  provisioning_name[XPROV_NAME_SIZE];                    /* Name of the provisioning for which the status is notified*/
}PL_SET_SRVR_PROV_STATUS_CB;

typedef struct _pl_get_srvr_payload_cb
{
    uint8_t  provisioning_name[XPROV_NAME_SIZE];                    /* Name of the provisioning for which the status is notified*/
    uint8_t  server_payload[XPROV_SERVER_PAYLOAD_LENGTH_MAX];       /* Payload to be sent to the server if the prov status is - ?? */
    uint32_t server_payload_length;                                 /* Size of the payload */
}PL_GET_SRVR_PAYLOAD_CB;

typedef struct _pl_xprov_notifcaiton
{
    XPROV_NOTIFICATION_TYPE notification_type;                      /* Defines the notification types from platform */
    union
    {
        PL_CHALLENGE_CB challenge_pld;                              /* Challenge payload from platform*/
        PL_SET_BLOB_STATUS_CB set_blob_status_pld;                  /* Set blob payload from platform*/
        PL_PROV_STATUS_CB provision_status_pld;                     /* Prov status payload from platform*/
        PL_SET_SRVR_PROV_STATUS_CB set_srvr_prov_status_pld;        /* Set srvr status payload from platform */
        PL_GET_SRVR_PAYLOAD_CB get_srvr_pld;                        /* Server payload */
        PL_PROV_RESET_CB reset_pld;                                 /* reset status payload */
        PL_PROV_STATUS_CB provision_update_pld;                     /* Prov update payload from platform*/
    }notification_pld;
}PLD_XPROV_NOTIFICATION;

typedef struct _pl_http_session_info_
{
    PROVISION_HANDLE prov_handle;                                   /* Handle associated with the specific type of provisioning */
    HTTP_PROV_REQ_TYPE req_type;
    uint8_t* resp_buffer;                                           /* Resp buffer from HTTP , To do : currently defined as dynamic, mey need to change if required */
    uint32_t buffer_size;                                           /* Size of the resp buffer, To do : currently defined as dynamic, mey need to change if required*/
    uint32_t resp_total_content_len;                                /* Total length of the content passed in response */
    uint32_t http_resp_code;                                        /* Response code from http */
}PL_HTTP_SESSION_INFO;

typedef struct _pl_manual_prov_req{
    uint8_t provisioning_name[XPROV_NAME_SIZE];                     /* Name of the provisioning to be started manually */
}PL_MANUAL_PROV_REQ;
typedef struct _provisioning_info                      /*Used to define the provision info cache */
{
    PL_HTTP_SESSION_INFO* http_resp_pld;
    PROVISION_HANDLE prov_handle;                                   /* Handle to the provisioning */
    PROVISION_STATE state;                                          /* Current State of the provisioning */
    uint32_t interim_prov_status;                                   /* Intermediate provision status */
    uint32_t status;                                                /* Current Status of the provisioning */
    uint32_t error_code;
    uint32_t get_drm_retry_count;
    uint32_t prov_stat_to_srvr_retry_count;
    uint32_t challenge_size;
    uint32_t blob_pld_size;
    uint8_t  challenge[XPROV_CHALLENGE_STRING_LENGTH_MAX];          /* Challenge string -cached here */
    uint8_t  set_blob_status_pld[XPROV_BLOB_STATUS_STRING_LENGTH_MAX];/* Challenge string -cached here */
    uint8_t  provisioning_name[XPROV_NAME_SIZE];                    /* Provisioning names - refer prov types in xprov_helper.h */
    uint32_t cache_status;                                          /* cached Status of the old provisioning */
    uint32_t cache_error_code;                                      /* cached error for the old provisioning */
}PROVISIONING_INFO;


typedef struct
{
    PROVISION_TASK_EVENT event;                                     /* Task Event */
    union
    {
        PLD_XPROV_NOTIFICATION xprov_notify_pld;                    /* Structure for platform Notification payload*/
        PL_TIMER *timer_pld;                                        /* Common payload of different type of timer */
        PL_HTTP_SESSION_INFO* session_info_ptr;                     /* Payload structure of HTTP response */
        void* generic_payload;
        PL_MANUAL_PROV_REQ manual_prov_req_pld;                     /* Payload struct for manual trigger */
        PL_APP_STATE app_state_pld;                                 /* App details and state payload*/
    }event_pld;

}PL_PROVISION_TASK_MSG;

typedef struct
{
    PROVISION_TASK_EVENT event;                                      /* Events those will be handled in prov task*/
    STATUS (*event_handler)(PL_PROVISION_TASK_MSG *);                /* Handler for the given events */
}PROVISION_EV_HANDLER;

typedef struct _provision_alarm_info                              /* Used to define Timer info */
{
    PL_TIMER  timer_pld;                                             /* Common payload for different type of timers */
    SYSTEMALARM_ALARM_HANDLE alarm_handle;                           /* System Alarm Handle */
}PROVISION_ALARM_INFO;


/******************************************************************************
 * @brief   Provision_Task pends for provision
 *          events and handle the same when occurs
 *
 * @param   payload for the task (not applicable as of now)
 *
 * @return  None
 ******************************************************************************/
void Provision_Task(void *p_payload);

/******************************************************************************
 * @brief   Provision_PostEvent posts the event to Provison_Task
 *
 * @param   payload for the task - refer PL_PROVISION_TASK_MSG
 *
 * @return  SYSTEM_STATUS_NOT_OK on failure
 *          SYSTEM_STATUS_OK on success
 *****************************************************************************/
SYSTEM_STATUS Provision_PostEvent(PL_PROVISION_TASK_MSG *msg);

/******************************************************************************
 * @brief   Retrieves the provisioning status for the given provisiioning types
 *
 * @param   provisoning_name(in) - Provisioning type for which the status to be fetched
 *          prov_status - status of the provisioning - refer PROVISIONING_STATUS
 *          prov_errcode - specific errorcode for failure case
 *
 * @return  OK on success, NOT_OK on failure
 ******************************************************************************/
STATUS Provision_GetStatus(const uint8_t* provisoning_name, uint32_t* prov_status, uint32_t* prov_errcode);

/******************************************************************************
 * @brief   Provision_InvalidateCache Invalidates the caches status and error code
 *
 * @param   provisioning_name -input provision name
 *
 * @return  void
 *****************************************************************************/
void Provision_InvalidateCache(uint8_t* provisioning_name);

/******************************************************************************
 * @brief   Provision_CheckUpdateCompletion checks if update is completed
 *
 * @param   None
 *
 * @return  void
 *****************************************************************************/
BOOLEAN Provision_CheckUpdateCompletion(void);

/******************************************************************************
 * @brief   Gets the time left for provisioning to get started
 *
 * @param   provisoning_name(in) - Provisioning type for which the status to be fetched
 *          time_to_prov (out)- time (in milliseconds) to start provisioning.
 *          prov_errcode - specific errorcode for failure case
 *
 * @return  None
 ******************************************************************************/
STATUS Provision_GetTimeToProvisionStart(const uint8_t* provisoning_name, uint32_t* time_to_prov);

/******************************************************************************
 * @brief   This api sets the OTT app state to the provisioning module
 *
 * @param   app_id(in) - OTT app id
 *          app_state (in)- state of OTT app
 *
 * @return  None
 ******************************************************************************/
void Provision_SetAppState(PROVISION_INFO_APP_ID app_id,PROVISION_APP_STATE app_state,uint8_t* provisioning_name);

#ifdef _DEBUG
/******************************************************************************
 * @brief   Prints the provisioning related information
 *
 * @param   None
 *
 * @return  None
 *****************************************************************************/
void Provision_PrintProvInfo();
#endif

#endif /*PROV_MGR_TASK_H*/
