/*****************************************************************************
*  Copyright (c) 2008  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.0
*  Task/Module Name    : OOB Client(OIGC)
*  File Name           : oob.h
*  Author              : Sharda B.
*  Originated          :
*
*  Description         : This header defines the interfaces that can be used
*                        by other modules within CORE to acquire Out Of Band
*                        information eg. OOB SI etc. The server currently
*                        supported is OIG.
*
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _OOB_INCLUDE_H
#define _OOB_INCLUDE_H


/* General OOB defines */
#define OOB_MAX_LOCALE_ID_LEN                       (32)
#define OOB_MAX_CONFIG_DOC_LEN                      (1000)

#define OOB_MAX_PRIVATE_DATA_LENGTH                 (255)
#define OOB_MAX_TITLE_LEN                           (35)
#define OOB_MAX_SERIES_NAME_LEN                     (35)
#define OOB_MAX_SYNOPSIS_LEN                        (255)
#define OOB_MAX_ADD_INFO_LEN                        (35)

#define OOB_MAX_FECM_DATA_LEN                       (1024)


#define OOB_MAX_SERV_STR_LEN                        (128) /* Length of the server name str */
#define OOB_MAX_PORT_STR_LEN                        (6)

#define OOB_SI_PRESENT_EVENT (0)

/* If CORE_IP_OOB_MAX_GRID_SERVICES value is not defined in defines.mk
   use the default value */
#ifndef CORE_IP_OOB_MAX_GRID_SERVICES
#define OOB_MAX_GRID_SERVICES                        (10)
#else
#define OOB_MAX_GRID_SERVICES                        (CORE_IP_OOB_MAX_GRID_SERVICES)
#endif

/* If CORE_IP_OOB_MAX_GRID_EVENTS value is not defined in defines.mk
   use the default value */
#ifndef CORE_IP_OOB_MAX_GRID_EVENTS
#define OOB_MAX_GRID_EVENTS                         (24)
#else
#define OOB_MAX_GRID_EVENTS                         (CORE_IP_OOB_MAX_GRID_EVENTS)
#endif

#define OOB_MAX_NUM_REQUESTS                        (30)
#define OOB_ILLEGAL_REQUEST_ID                      (0xFFFF)

#ifndef OOB_DEFAULT_SERVER_TIMEOUT
#define OOB_DEFAULT_SERVER_TIMEOUT                  (5)
#endif

#ifndef OOB_DEFAULT_SERVER_RETRIES
#define OOB_DEFAULT_SERVER_RETRIES                  (1)
#endif

/* Request ID for OOB requests */
typedef USHORT OOB_REQ_ID;

typedef enum oob_server_type
{
    OOB_SERVER_TYPE_OIG
}OOB_SERVER_TYPE;

typedef enum oob_server_state
{
    OOB_SERVER_OK = 0,
    OOB_SERVER_DOWN,
    OOB_SERVER_NOT_CONFIGURED
}OOB_SERVER_STATE;

/* OIG server version */
typedef enum oig_version
{
    OIG1, /* Considered obsolete */
    OIG2
}OIG_VERSION;

/* Transport protocol to OIG */
typedef enum protocol_type
{
    OOB_SERVER_TFTP_PROTOCOL = 1, /* OIG1 uses TFTP */
    OOB_SERVER_OQTP_PROTOCOL
}OOB_SERVER_PROTOCOL;

/* APIs supported by OIG server */
typedef enum oig_api
{
    OIG_API_IS_ALIVE = 0,
    OIG_API_GET_CONFIG_DOC,
    OIG_SI_API_GET_GRID_INFO,
    OIG_SI_API_GET_GRID_INFO_EX,
    OIG_SI_API_GET_EXT_EV_INFO,
    OIG_SI_API_GET_EXT_EV_INFO_EX,
    OIG_SI_API_GET_FECM,
    OIG_SI_API_GET_FECM_EX,
    OIG_SI_API_GET_EVENT_LIST,
    OIG_SI_API_GET_GROUP_MEMBERS
}OIG_API;

/* Filter type for getting Groups from OIG */
typedef enum content_delivery_filter
{
    BROADCAST_AND_ONDEMAND,
    BROADCAST_ONLY,
    ONDEMAND_ONLY
}CONTENT_DELIVERY_FILTER;

/********* OIG Request Structures **********/

/* OIG Request structure for Ping */
typedef struct oig_si_is_alive_req
{
    ULONG  timeout;
    ULONG  retries;
    USHORT port;
    UBYTE  server[OOB_MAX_SERV_STR_LEN];
    UBYTE data[3];
}OIG_IS_ALIVE_REQ;

/* OIG Request structure for Config Doc acquisition */
typedef struct oig_si_get_config_doc_req
{
    ULONG   timeout;
    ULONG   retries;
    USHORT port;
    UBYTE   server[OOB_MAX_SERV_STR_LEN];
    UBYTE identifier_byte[OOB_MAX_LOCALE_ID_LEN];
    UBYTE identifier_len;
}OIG_GET_CONFIG_DOC_REQ;

/* OIG Request structure for Grid Info request */
typedef struct oig_si_get_grid_info_req
{
    SERVICE_REF service_ref;
    NDS_TIME  start_date_time;
    ISO639 language;
    BOOLEAN include_current_event;
    UBYTE max_events;
}OIG_SI_GET_GRID_INFO_REQ;

/* OIG Request structure for Series request */
typedef struct oig_si_get_group_members_req
{
    SERVICE_REF service_ref;
    NDS_TIME start_date_time;
    ISO639 language;
    ULONG loc_program_id; /*used when no_locator_flag is not set (=0)*/
    ULONG group_id;
    USHORT filter_bouquet_id;
    USHORT currency_id;
    UBYTE group_type;
    UBYTE flags;/*no_locator_flag, sort order, include current*/
    UBYTE count;
    UBYTE skip_count;
    UBYTE private_data_length;
    UBYTE *private_data_byte;
} OIG_SI_GET_GROUP_MEMBERS_REQ;

/* OIG Request structure for extended Grid Info request - Grid Window */
typedef struct oig_si_get_grid_info_ex_req
{
    SERVICE_REF service_ref[OOB_MAX_GRID_SERVICES];
    NDS_TIME  start_date_time;
    ISO639 language;
    USHORT currency_id;
    USHORT private_data_length;
    UBYTE *private_data_byte;
    UBYTE include_current_event;
    UBYTE include_synopsis;
    UBYTE window_size;
    UBYTE num_services;
    UBYTE max_events;
    USHORT info_req_flag;
}OIG_SI_GET_GRID_INFO_EX_REQ;

/* OIG Request structure for extended Event Info request */
typedef struct oig_si_get_ext_event_info_req
{
    SERVICE_REF service_ref;
    ISO639 language;
    USHORT event_id;
    USHORT currency_id;
} OIG_SI_GET_EXT_EVENT_INFO_REQ;

/* OIG Request structure for extended extended
   Event Info request */
typedef struct oig_si_get_ext_ev_info_ex_req
{
    SERVICE_REF service_ref;
    ISO639 language;
    USHORT event_id;
    USHORT currency_id;
    USHORT private_data_length;
    UBYTE private_data_byte[OOB_MAX_PRIVATE_DATA_LENGTH];
}OIG_SI_GET_EXT_EV_INFO_EX_REQ;

/* OIG Request structure for FECM request */
typedef struct oig_si_get_fecm_req
{
    SERVICE_REF service_ref;
    USHORT event_id;
    USHORT  cas_id;
    UBYTE  fecm_enum;
} OIG_SI_GET_FECM_REQ;

/* OIG Request structure for extended FECM request */
typedef struct oig_si_get_fecm_ex_req
{
    DVB_EVENT_REF event_ref;
    USHORT  cas_id;
    UBYTE FECM_enum;
} OIG_SI_GET_FECM_EX_REQ;

/* OIG Request structure for Event List request */
typedef struct oig_si_get_event_list_req
{
    SERVICE_REF loc_service_ref;
    NDS_TIME loc_start_date_time;
    ISO639 language;
    USHORT flags;
    USHORT filter_bouquet_id;
    UBYTE filter_content;
    UBYTE max_events;
    UBYTE p_loc_title[OOB_MAX_TITLE_LEN];
    UBYTE loc_title_length;
} OIG_SI_GET_EVENT_LIST_REQ;

typedef enum oob_server_request_status
{
    OOB_OK,  /* request served by the server */
    OOB_NOT_OK,
    OOB_SERVER_NOT_AVAILABLE,  /* server down*/
    OOB_BAD_REQUEST,  /* bad request */
    OOB_RECV_TIMEDOUT,         /* timeout in receiving response*/
    OOB_SOCKET_ERROR,             /* socket creation failure*/
    OOB_MEMORY_ERROR,       /* insufficient memory*/
    OOB_OS_ERROR,
    OOB_MAX_SYNC_REQS_EXCEEDED,
    OOB_NETWORK_CONNECTIVITY_LOST,
    OOB_REQUEST_IN_PROGRESS
}OOB_STATUS;

typedef STATUS (*OOB_CALLBACK)(OOB_STATUS oob_status,
                               MEMORY_TAG resp_tag,
                               OOB_REQ_ID req_id);

/* Generic Information Request data type for OIG */
typedef struct oig_info_req
{
    OIG_VERSION  oig_version;
    OIG_API  oig_api;           /* This identifies the OIG request type */

    union
    {
        OIG_IS_ALIVE_REQ              is_alive_req;
        OIG_GET_CONFIG_DOC_REQ        get_config_doc_req;
        OIG_SI_GET_GRID_INFO_REQ      get_grid_info_req;
        OIG_SI_GET_GRID_INFO_EX_REQ   get_grid_info_ex_req;
        OIG_SI_GET_EXT_EVENT_INFO_REQ get_ext_event_info_req;
        OIG_SI_GET_EXT_EV_INFO_EX_REQ get_ext_event_info_ex_req;
        OIG_SI_GET_FECM_REQ           get_fecm_req;
        OIG_SI_GET_FECM_EX_REQ        get_fecm_ext_req;
        OIG_SI_GET_EVENT_LIST_REQ     get_event_list_req;
        OIG_SI_GET_GROUP_MEMBERS_REQ  get_group_members_req;
    }oig_req;
} OIG_INFO_REQ;

/* Generic Information Request for all
   OOB requests */
typedef struct oob_info_req
{
    OOB_CALLBACK oob_callback;  /* Callback function for asynchronous requests */
    OOB_SERVER_PROTOCOL oob_server_protocol;  /* Presently OIG1 -> TFTP & OIG2 -> OQTP */
    OOB_SERVER_TYPE oob_server_type;
    OOB_REQ_ID oob_req_id;      /* Request ID - Out parameter */
    BOOLEAN synch;              /* Synchronous or Asynchronous request */
    union
    {
        OIG_INFO_REQ oig_info_req;
    }info_req;

} OOB_INFO_REQ;

typedef enum oob_server_status
{
    SERVER_STATUS_NOT_RUNNING,
    SERVER_STATUS_BOOTING,
    SERVER_STATUS_READY,
    SERVER_STATUS_SHUTTING_DOWN
}OOB_SERVER_STATUS;


/* OIG Response Structures */

/* Response corresponding to OIG_IS_ALIVE_REQ */
typedef struct oig_is_alive_res
{
    OOB_SERVER_STATUS server_status;
    USHORT port;
    UBYTE server_addr[OOB_MAX_SERV_STR_LEN];
    BYTE data[3];
}OIG_IS_ALIVE_RES;

/* Response corresponding to OIG_GET_CONFIG_DOC_REQ */
typedef struct oig_get_config_doc_res
{
    USHORT config_doc_len;
    UBYTE config_doc_byte[OOB_MAX_CONFIG_DOC_LEN];
    UBYTE request_satisfied;
}OIG_GET_CONFIG_DOC_RES;

/* Response corresponding to OIG_SI_GET_GRID_INFO_REQ */

typedef struct oig_si_grid_one_ev_info
{
    NDS_TIME start_date_time;
    ULONG event_duration;
    USHORT event_id;
    UBYTE event_title[OOB_MAX_TITLE_LEN];
    UBYTE event_title_length;
    UBYTE event_rating;
    UBYTE event_content;
    UBYTE user_nibble;
}OIG_SI_GRID_ONE_EV_INFO;

typedef struct oig_si_get_grid_info_res
{
    MEMORY_TAG grid_event_info_tag;/* Pointer to an array of OIG_SI_GRID_ONE_EV_INFO,
                                      whose length is no_of_events */
    UBYTE no_of_events;
}OIG_SI_GET_GRID_INFO_RES;

/* Response corresponding to OIG_SI_GET_GRID_INFO_EX_REQ*/

typedef struct grid_ev
{
    NDS_TIME  start_date_time;
    CRID_INFO crid_info;
    ULONG event_duration;
    USHORT event_id;
    USHORT price;
    BOOLEAN is_ippv;
    BOOLEAN is_oppv;
    BOOLEAN synopsis_included;
    USHORT event_title_length;
    UBYTE event_title[OOB_MAX_TITLE_LEN];
    UBYTE event_rating;
    UBYTE event_content;
    UBYTE user_nibble;
    USHORT synopsis_len;
    UBYTE synopsis[OOB_MAX_SYNOPSIS_LEN];
    USHORT private_data_len;
    UBYTE private_data_byte[OOB_MAX_PRIVATE_DATA_LENGTH];
    UBYTE additional_info_len;
    UBYTE additional_info[OOB_MAX_ADD_INFO_LEN];
}GRID_EV;

typedef struct group_event
{
    SERVICE_REF service_ref;
    CRID_INFO crid_info;/*added newly*/
    NDS_TIME  start_date_time;
    USHORT expiration_date;
    ULONG event_duration;
    ULONG program_id;
    USHORT event_id;
    USHORT price;
    USHORT order_num;
    BOOLEAN is_ippv;
    BOOLEAN is_oppv;
    USHORT event_title_len;
    UBYTE event_title[OOB_MAX_TITLE_LEN];
    USHORT episode_title_len;
    UBYTE episode_title[OOB_MAX_TITLE_LEN];
    UBYTE event_rating;
    UBYTE event_content;
    UBYTE user_nibble;
    UBYTE series_info_len;
    UBYTE series_info[100];
    UBYTE private_data_len;
    UBYTE private_data_byte[OOB_MAX_PRIVATE_DATA_LENGTH];
    UBYTE additional_info_len;
    UBYTE additional_info[OOB_MAX_ADD_INFO_LEN];
}GROUP_EVENT;

typedef struct grid_serv
{
    SERVICE_REF serv_ref;
    MEMORY_TAG grid_ev_mem_tag;
    USHORT private_data_len;
    UBYTE private_data_byte[OOB_MAX_PRIVATE_DATA_LENGTH];
    UBYTE no_of_events;
}GRID_SERV;

/* Response corresponding to OIG_SI_GET_GRID_INFO_EX_REQ */
typedef struct oig_si_get_grid_info_ex_res
{
    MEMORY_TAG grid_serv_mem_tag;
    USHORT private_data_len;
    UBYTE private_data_byte[OOB_MAX_PRIVATE_DATA_LENGTH];
    UBYTE num_services;
    UBYTE req_satisfied;
} OIG_SI_GET_GRID_INFO_EX_RES;

/* Response corresponding to OIG_SI_GET_EXT_EVENT_INFO_REQ */
typedef struct oig_si_get_ext_event_info_res
{
    ULONG event_duration;
    USHORT price;
    UBYTE event_title[OOB_MAX_TITLE_LEN];
    UBYTE event_title_length;
    UBYTE synopsis[OOB_MAX_SYNOPSIS_LEN];
    UBYTE synopsis_len;
    UBYTE additional_info[OOB_MAX_ADD_INFO_LEN];
    UBYTE additional_info_len;
    UBYTE event_rating;
    UBYTE event_content;
    UBYTE user_nibble;
    UBYTE is_ippv;
    UBYTE is_oppv;
}OIG_SI_GET_EXT_EVENT_INFO_RES;

/* Response corresponding to OIG_SI_GET_EXT_EVENT_INFO_EX_REQ */
typedef struct oig_si_get_ext_ev_info_ex_res
{
    NDS_TIME  start_date_time;
    CRID_INFO crid_info;                /*added newly for CALORIS HE, CRID Info*/
    UBYTE req_satisfied;
    UBYTE event_rating;
    UBYTE event_content;
    UBYTE user_nibble;
    UBYTE event_title[OOB_MAX_TITLE_LEN];
    UBYTE event_title_length;
    UBYTE synopsis[OOB_MAX_SYNOPSIS_LEN];
    UBYTE additional_info_len;
    USHORT synopsis_len;
    UBYTE additional_info[OOB_MAX_ADD_INFO_LEN];
    ULONG event_duration;
    USHORT price;
    UBYTE is_ippv;
    UBYTE is_oppv;
    USHORT  private_data_length;
    UBYTE private_data_byte[OOB_MAX_PRIVATE_DATA_LENGTH];
}OIG_SI_GET_EXT_EV_INFO_EX_RES;

/* Response corresponding to OIG_SI_GET_FECM_REQ */
typedef struct oig_si_get_fecm_res
{
    UBYTE fecm_data[OOB_MAX_FECM_DATA_LEN];
}OIG_SI_GET_FECM_RES;

/* Response corresponding to OIG_SI_GET_FECM_EX_REQ */
typedef struct oig_si_get_fecm_ex_res
{
    USHORT fecm_len;
    UBYTE fecm_data[OOB_MAX_FECM_DATA_LEN];
    UBYTE flags;
}OIG_SI_GET_FECM_EX_RES;

/* Response corresponding to OIG_SI_GET_EVENT_LIST_REQ */

typedef struct oig_si_one_event
{
    SERVICE_REF service_ref;
    NDS_TIME  start_date_time;
    ULONG event_duration;
    USHORT event_id;
    UBYTE event_title[OOB_MAX_TITLE_LEN];
    UBYTE event_title_len;
    UBYTE event_rating;
    UBYTE event_content;
    UBYTE user_nibble;
} OIG_SI_ONE_EVENT;

typedef struct oig_si_get_event_list_res
{
    MEMORY_TAG event_list; /* Pointer to an array of OIG_SI_ONE_EVENT,
                              whose length is num_events */
    UBYTE num_events;
} OIG_SI_GET_EVENT_LIST_RES;


/* Response corresponding to OIG_SI_GET_GROUP_MEMBERS_REQ */

typedef struct oig_si_get_group_members_res
{
    MEMORY_TAG group_list_tag; /* Pointer to an array of GRID_EV,
                              whose length is num_members */
    UBYTE req_satisfied;
    USHORT expiration_date;
    UBYTE num_members;
} OIG_SI_GET_GROUP_MEMBERS_RES;

typedef struct
{
    USHORT req_id;
    MEMORY_TAG fecm_data_tag;
}CA_FECM_RESULT_OOB;

OOB_STATUS OOB_InfoRequest(OOB_INFO_REQ *oob_info_req, MEMORY_TAG oob_grid_resp_tag);
OOB_STATUS OOB_CancelRequest(USHORT request_id);
void OOB_UpdateServerList(void);
void GetSIRequestIdentifier(USHORT *request_id);


/******************************************************************************
 *
 *  Function Name : CaFecmAcquiredOob
 *  Description   : Called upon arrival of FECM OOB
 *
 *  Parameters    : CA_FECM_RESULT_OOB *payload
 *
 *****************************************************************************/
void CaFecmAcquiredOob(CA_FECM_RESULT_OOB *payload);


/*******************************************************************************
 *  Function Name : OobFecmCallback
 *  Description   : Callback function, called by oob module once it gets OIG responce
 *
 *  Parameters    : [In] DVB_EVENT_REF *event_ref
 *                  [In] USHORT *cas_id
 *					[Out] ULONG *req_id
 *
 *  Returns       : Status
 ******************************************************************************/
STATUS OobFecmCallback(OOB_STATUS status, MEMORY_TAG resp_tag, OOB_REQ_ID req_id);

#endif

