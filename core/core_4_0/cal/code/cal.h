/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : CAL
*  File Name        :
*  Author           : Rohit Ballurgi
*  Originated       : 28/6/2011
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/
#ifndef __CAL__
#define __CAL__

#include "mem_obj.h"
#include "cal_content_list.h"
#include "cal_event_property.h"
#ifdef FEATURE_DEBUG_DIAGNOSTICS
#include "systemtime.h"
#endif /* FEATURE_DEBUG_DIAGNOSTICS */

/* Default values of project configuration params */
#ifdef CORE_CONFIG_IP_CMDC_SERVICELIST_UPDATE_ON_FAILURE_TIME
#define CAL_SERVICELIST_UPDATE_ON_FAILURE (CORE_CONFIG_IP_CMDC_SERVICELIST_UPDATE_ON_FAILURE_TIME)
#else
#define CAL_SERVICELIST_UPDATE_ON_FAILURE (300*50)
#endif

#ifdef CORE_CONFIG_MAX_NW_SERVICES
#define CAL_MAX_NUMBER_OF_SERVICES (CORE_CONFIG_MAX_NW_SERVICES)
#else /* CORE_CONFIG_MAX_NW_SERVICES*/
#ifdef MAX_NUM_ABR_SERVICES
#define CAL_MAX_NUMBER_OF_SERVICES (MAX_NUM_ABR_SERVICES)
#else /* !MAX_NUM_ABR_SERVICES */
#define CAL_MAX_NUMBER_OF_SERVICES         (100)
#endif /* MAX_NUM_ABR_SERVICES */
#endif

#ifdef CORE_CONFIG_IP_CMDC_NUMBER_OF_RETRIES
#define CAL_NUMBER_OF_RETRIES     (CORE_CONFIG_IP_CMDC_NUMBER_OF_RETRIES)
#else /* !CORE_CONFIG_IP_CMDC_NUMBER_OF_RETRIES */
#define CAL_NUMBER_OF_RETRIES    (1)
#endif /* CORE_CONFIG_IP_CMDC_NUMBER_OF_RETRIES */

#ifdef CORE_CONFIG_IP_CMDC_EIT_CACHE_LIMIT
#define CAL_EIT_CACHE_LIMIT     (CORE_CONFIG_IP_CMDC_EIT_CACHE_LIMIT)
#else /* !CORE_CONFIG_IP_CMDC_EIT_CACHE_LIMIT */
#define CAL_EIT_CACHE_LIMIT        (6 * 60 * 60)
#endif /* CORE_CONFIG_IP_CMDC_EIT_CACHE_LIMIT */

#define CAL_MAX_NUM_REQUESTS    (10)

#ifdef CORE_CONFIG_CAL_GRID_WINDOW_REQUEST_TIMEOUT
#define CAL_GRID_WINDOW_REQUEST_TIMEOUT (CORE_CONFIG_CAL_GRID_WINDOW_REQUEST_TIMEOUT)
#else
#define CAL_GRID_WINDOW_REQUEST_TIMEOUT (10 * 50)
#endif /* CORE_CONFIG_CAL_GRID_WINDOW_REQUEST_TIMEOUT */

#define CAL_GRID_WINDOW_REQUEST_TIMEOUT_IN_ERROR_CASE (25)

#ifdef CORE_CONFIG_IP_CMDC_OOB_SYNC_TIMEOUT
#define CAL_CRID_INFO_TIMEOUT  (CORE_CONFIG_IP_CMDC_OOB_SYNC_TIMEOUT)
#define CAL_IMMEDIATE_SEARCH_TIMEOUT   (CORE_CONFIG_IP_CMDC_OOB_SYNC_TIMEOUT)
#define CAL_OOB_EXTENDED_INFO_TIMEOUT  (CORE_CONFIG_IP_CMDC_OOB_SYNC_TIMEOUT)
#else
#define CAL_CRID_INFO_TIMEOUT  (10 * 50)
#define CAL_IMMEDIATE_SEARCH_TIMEOUT (10 * 50)
#define CAL_OOB_EXTENDED_INFO_TIMEOUT (10 * 50)
#endif

#define CAL_EVENT_LIST_REQUEST_TIMEOUT (5 * 50)
#define CAL_EVENT_LIST_SKIP_REQUEST_TIMEOUT (25)
#define CAL_SERVICE_LIST_DEFAULT_TIMEOUT_INCREMENT (500)

#define UNICODE_PREFIX 0x11
#define UTF8_PREFIX    0x15

/*Ulive1745121*/
#define CAL_PSET_GROUP_4  "Group4"

/* CAL events */
/* Time offset table request, response */
#define CAL_EV_TOT_REQUEST                     0x00000001UL
#define CAL_EV_TOT_RESPONSE                    0x00000002UL
/* Country region */
#define CAL_EV_INFO_COUNTRY_REGION             0x00000003UL
/* Service list request, response */
#define CAL_EV_SERVICE_LIST_REQUEST            0x00000004UL
#define CAL_EV_SERVICE_LIST_RESPONSE           0x00000005UL
#define CAL_EV_SET_SERVICE_LIST_TIMER          0X00000006UL
#define CAL_EV_SERVICE_LIST_TIMED_OUT          0X00000007UL
#define CAL_EV_SERVICE_LIST_UPDATE_TIMER_EXPIRED 0x00000008UL
/* Inband request, response */
#define CAL_EV_SCH_INBAND_REQUEST              0x00000009UL
#define CAL_EV_SCH_INBAND_RESPONSE             0x0000000AUL
#define CAL_EV_SCH_INBAND_UPDATE_TIMER_EXPIRED 0x0000000BUL
#define CAL_EV_SCH_INBAND_CLEAR_TIMER          0x0000000CUL
/* Config doc request, response */
#define CAL_EV_CONFIG_DOC_REQUEST              0x0000000DUL
#define CAL_EV_CONFIG_DOC_RESPONSE             0x0000000EUL
/* Grid window request, response, timeout handling */
#define CAL_EV_GRID_WINDOW_REQUEST             0x0000000FUL
#define CAL_EV_GRID_WINDOW_RESPONSE            0x00000010UL
#define CAL_EV_GRID_WINDOW_REQUEST_TIMEOUT     0x00000011UL
/* Content list request, response, request timeout */
#define CAL_EV_CONTENT_LIST_REQUEST            0x00000012UL
#define CAL_EV_CONTENT_LIST_RESPONSE           0x00000013UL
#define CAL_EV_CONTENT_LIST_REQ_TIMEOUT        0x00000014UL
/* Prefferred language */
#define CAL_EV_INFO_PREFERRED_LANGUAGE         0x00000015UL
#define CAL_EV_INFO_REQ_RESPONSE               0x00000016UL
/* Event property request, response, timeout */
#define CAL_EV_EVENT_PROP_REQUEST              0x00000017UL
#define CAL_EV_EVENT_PROP_RESPONSE             0x00000018UL
#define CAL_EV_EVENT_PROP_TIMEOUT              0x00000019UL
/* Clear SI data */
#define CAL_EV_CLEAR_SI_DATA                   0x0000001AUL
/* Region info request, response */
#define CAL_EV_REGION_INFO_REQUEST             0x0000001BUL
#define CAL_EV_REGION_INFO_RESPONSE            0x0000001CUL
/* Crid request, response, timeout */
#define CAL_EV_CRID_INFO_REQUEST               0x0000001DUL
#define CAL_EV_CRID_INFO_RESPONSE              0x0000001EUL
#define CAL_EV_CRID_INFO_REQ_TIMEOUT           0x0000001FUL
/* Immediate search request, response, timeout */
#define CAL_EV_IMMEDIATE_SEARCH_REQUEST        0x00000020UL
#define CAL_EV_IMMEDIATE_SEARCH_RESPONSE       0x00000021UL
#define CAL_EV_IMMEDIATE_SEARCH_REQ_TIMEOUT    0x00000022UL
/* Extended info request, response, timeout */
#define CAL_EV_EXTENDED_INFO_REQUEST           0x00000023UL
#define CAL_EV_EXTENDED_INFO_RESPONSE          0x00000024UL
#define CAL_EV_EXTENDED_INFO_REQ_TIMEOUT       0x00000025UL
/* Tot init request, request timeout */
#define CAL_EV_INIT_TOT_INIT_REQUEST           0x00000026UL
#define CAL_EV_TOT_REQ_TIMEOUT                 0x00000027UL
/* Event occurrence notification */
#define CAL_EV_NEW_EVENT_NOTIFICATION          0x00000028UL
/*ULive01745543*/
#define CAL_EV_DEFAULT_INTERFACE_SET           0x00000029UL
/* Event for INBAND cache retry mechanism */
#define CAL_EV_INBAND_CACHE_RETRY              0x0000002AUL
/* Event for IP status notification for non IP frontends */
#define CAL_EV_HANDLE_IP_STATUS_NOTIF          0X0000002BUL
/* Event none */
#define CAL_EV_NONE                            0x0000002CUL

/* CAL request types */
typedef enum cal_request_type
{
    TIME_OFFSET_REQ = 0,
    COUNTRY_REGION_REQ,
    IP_SERVICE_LIST_REQ,
    SAT_SERVICE_LIST_REQ,
    INBAND_REQ,
    CONFIG_DOC_REQ,
    GRID_REQ,
    CONTENT_LIST_REQ,
    PREF_LANG_REQ,
    EV_PROP_REQ,
    CLEAR_SI_REQ,
    REGION_INFO_REQ,
    EXTENDED_EVENT_INFO_REQ,
    IMMEDIATE_SEARCH_REQ,
    CRID_INFO_REQ,
    INVALID_REQ_TYPE = 0xFFFFFFFF
}CAL_REQ_TYPE;

#ifdef FEATURE_DEBUG_DIAGNOSTICS
typedef enum cal_update_type
{
    EVENT_LIST_UPDATE = 0,
    SERVICE_LIST_UPDATE
}CAL_UPDATE_TYPE;
#endif /* FEATURE_DEBUG_DIAGNOSTICS */

#ifdef CORE_CONFIG_MAX_CMDC_NUM_SERVICES_SUPPORTED
#define MAX_CMDC_NUM_SERVICES_SUPPORTED    (CORE_CONFIG_MAX_CMDC_NUM_SERVICES_SUPPORTED)
#else
#define MAX_CMDC_NUM_SERVICES_SUPPORTED    (255)
#endif

#define MAX_SERVICE_NAME (64)
#define MAX_SERVICE_PROVIDER_NAME_LEN 40
#define MAX_SERVICE_DESC_LEN 255

#define THREE_HOURS_IN_TICKS (3 * 60 * 60 * 100)
#define TREE_HOURS_IN_SECONDS (3* 60 * 60)

#define MAX_ADD_INFO_LEN 35

#define MAX_ON_DEMAND_EIT_SERVICES /* discuss */

#define CAL_MAX_ON_DEMAND_SERVICES (10)
#define CAL_MAX_EITSC_SERVICE_REQUESTS (1)
#define CAL_MAX_GRID_SERVICES (CAL_MAX_ON_DEMAND_SERVICES)

#define CAL_SI_REQ_MAX_IDENTIFIER_VALUE                 (32767)

/*ULive01738906*/
#define MAX_NUM_OF_SERVICE_GENRES_SUPPORTED (15)

#define GROUP_ADDR_LENGTH (256)

#define CAL_INVALID_INDEX (0XFFFFFFFF)

#define MAX_SERVICE_LIST_RETRY 2

#define MAX_RELATED_SERVICES (2)

#define MAX_PARENTAL_RATING_VALUE 15
/*ULive01720135*/

#define CAL_API_WAIT_TICKS      (5)
#define CAL_API_TRY_TIMES       (3)


extern OS_EVENT* CAL_EV_QUEUE;

/* Present if restart supported w.r.t ABR NDS Delivery */
typedef enum _cal_restart_tv_type_
{
    CAL_RESTART_TYPE_EVENT,
    CAL_RESTART_TYPE_WINDOW,
    CAL_RESTART_TYPE_UNDEF
}CAL_RESTART_TV_TYPE;


typedef USHORT CAL_REQ_ID;

typedef struct pl_cal_req_sync_return
{
    STATUS status;
}PL_CAL_REQ_SYNC_RETURN;

typedef struct pl_cmdc_resp_tag
{
    CMDC_API_Request_Handle request_handle;
    CMDC_API_UserTag user_tag;
    SYSTEM_STATUS status;
    void *response;
}PL_CMDC_RESP;


typedef STATUS (*CMDC_CALLBACK)(STATUS cal_status,
                                MEMORY_TAG resp_tag,
                                CAL_REQ_ID req_id);

typedef struct push_info
{
    ULONG push_id;
    ULONG push_exp_date;
}PUSH_INFO;

typedef struct cal_event_info
{
    USHORT event_start_day;
    ULONG event_start_time;
    ULONG event_duration;
    USHORT event_id;
    UBYTE event_genre;
    UBYTE event_content;
    UBYTE event_rating;
    UBYTE event_name[MAX_TITLE_LEN]; /*Max 30 but should add one for null terminator */
    MEMORY_OBJECT synopsis_mem_block;
    MEMORY_OBJECT long_synopsis_mem_block;
    ULONG event_title_length;
    ULONG synopsis_length;
    ULONG long_synopsis_length;
    UBYTE user_nibble;
    CRID_INFO crid_info;
    PUSH_INFO push_info;
	UBYTE record_replay_access_info;
}CAL_EVENT_INFO;

typedef enum cal_eit_status
{
    CAL_SCHEDULE_EITSC,
    CAL_SCHEDULE_EITSC_IN_PROGRESS,
    CAL_EITSC_AQUIRED,
    CAL_SCHEDULE_EITSC_REQUEST_FAILED,
    CAL_SCHEDULE_EITSC_REQUEST_FAILED_ALL_RETRY,
    CAL_SCHEDULE_EITSC_RESPONSE_FAILED,
    CAL_SCHEDULE_EITSC_RESPONSE_FAILED_ALL_RETRY
}CAL_EIT_STATUS;

typedef struct cal_eitsc_service
{
    SERVICE_REF service_ref;
    ULONG num_of_events;
    MEMORY_OBJECT mem_block_log;
    CAL_EIT_STATUS schedule_status;
}CAL_EITSC_SERVICE;

typedef struct cal_sch_handle
{
    UBYTE cache_retry_count;
    /* cache_retry_count holds the count for the number of times the service list is 
            traversed to retry acquiring schedule for any service for which schedule acquisition 
            had failed in the first try. */
    UBYTE service_etisc_cache_retry_count;
    /* service_etisc_cache_retry_count holds the count for the number of times schedule
            acquistion is retried for a service in case of acquisition failure due to server or
            communication error. In this kind of errors we do not proceed with the next service but,
            retry acquiring schedule for the same servce MAX_INBAND_RETRY_COUNT times. */
    ULONG no_of_service;
    CAL_EITSC_SERVICE eit_service_list[CAL_MAX_NUMBER_OF_SERVICES];
#ifdef FEATURE_DEBUG_DIAGNOSTICS
    SYSTEMTIME_CLOCK_CALENDAR clock_calendar;
#endif /* FEATURE_DEBUG_DIAGNOSTICS */
}CAL_SCH_HANDLE;

/* CAL Request structure for extended Event Info request */
typedef struct on_demand_sch_get_ext_ev_info_req
{
    DVB_EVENT_REF event_ref;
    ISO639 language;
    USHORT currency_id;
    USHORT bouquet_id;
    BOOLEAN oob;
} GET_SCH_EXT_EV_INFO_REQ;

typedef struct cal_grid_serv
{
    SERVICE_REF service_ref;
    MEMORY_TAG grid_ev_mem_tag;
    USHORT private_data_len;
    UBYTE private_data_byte[CAL_MAX_PRIVATE_DATA_LENGTH];
    UBYTE num_of_events;
}CAL_GRID_SERV;

/* Response corresponding to OIG_SI_GET_GRID_INFO_EX_REQ */
typedef struct cal_si_get_grid_info_ex_resp
{
    MEMORY_TAG grid_serv_mem_tag;
    USHORT private_data_len;
    UBYTE private_data_byte[CAL_MAX_PRIVATE_DATA_LENGTH];
    UBYTE num_services;
    UBYTE max_events;
    UBYTE req_satisfied;
}CAL_SI_GET_GRID_INFO_EX_RESP;


typedef struct get_service_list_req
{
    ISO639 language;
    CMDC_API_ResponseListenerCb callback;
    USHORT last_acq_serv_index ;
    SYSTEMSTRING_Handle str_locator;
    USHORT num_services_request ; /* number of services for which service list is to be acquired */
}GET_SERVICE_LIST_REQ;

typedef struct get_inband_sch_req
{
    ISO639 language;
    USHORT bouquet_id;
    ULONG window_start;
    ULONG window_end;
    SERVICE_REF service_ref[CAL_MAX_EITSC_SERVICE_REQUESTS];
    /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
    USHORT num_of_service;
}GET_INBAND_SCH_REQ;


typedef struct cal_si_get_grid_info_resp
{
    MEMORY_TAG grid_event_info_tag;
    UBYTE no_of_events;
}CAL_SI_GET_GRID_INFO_RESP;

typedef struct get_sch_grid_info_req
{
    SERVICE_REF service_ref;
    NDS_TIME  start_date_time;
    ISO639 language;
    BOOLEAN include_current_event;
    UBYTE max_events;
    TIME_STAMP start_window;
    TIME_STAMP end_window;
}GET_SCH_GRID_INFO_REQ;


/* OIG Request structure for extended Grid Info request - Grid Window */
typedef struct get_sch_grid_info_ex_req
{
    SERVICE_REF service_ref[CAL_MAX_GRID_SERVICES];
    NDS_TIME  start_date_time;
    ISO639 language;
    USHORT currency_id;
    USHORT private_data_length;
    UBYTE *private_data_byte;
    UBYTE include_current_event;
    UBYTE include_synopsis;
    ULONG window_size;
    UBYTE num_services;
    UBYTE max_events;
    USHORT info_req_flag;
    ULONG window_start;
    ULONG window_end;
}GET_SCH_GRID_INFO_EX_REQ;

typedef struct get_config_doc_req
{
    CMDC_API_ResponseListenerCb callback;
}GET_CONFIG_DOC_REQ;

typedef struct cal_country_region_codes
{
     COUNTRY_CODE country_code;
     UBYTE   region;
}CAL_COUNTRY_REGION_CODES ;

typedef struct time_offset
{
    COUNTRY_CODE countrycode;
    UBYTE   region;
    LONG localTimeOffset;
    ULONG timofchange;
}CAL_TIME_OFFSET;

typedef struct grid_window_serv_list
{
    /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
    SERVICE_REF service_ref[CAL_MAX_GRID_WINDOW_SERVICES];
    ULONG num_of_services;
}GRID_WINDOW_SERV_LIST;


typedef struct ev_start_and_end_time_stamp
{
    TIME_STAMP start_time;
    TIME_STAMP end_time;
}EV_START_AND_END_TIME_STAMP;

typedef struct no_events_in_req_and_resp
{
    ULONG no_req_events;
    ULONG no_resp_events;
}NO_EVENTS_IN_REQ_AND_RESP;

struct cal_session_tag;

typedef void (*CMDC_API_ResponseCallback)(struct cal_session_tag *cal_session,
                                        CAL_CMDC_RESPONSE_PL *cmdc_response_payload);

/*  CMDC request structure for Grid Window request */
typedef struct cal_grid_window_req
{
    USHORT si_session_id; /* Grid window Async session id */
    EV_START_AND_END_TIME_STAMP req_time;
    /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
    GRID_WINDOW_SERV_LIST serv_list;
    CMDC_API_ResponseListenerCb callback;
    CMDC_API_ResponseCallback   response_callback;
}CAL_GRID_WINDOW_REQ_PARAMS;

typedef struct get_crid_info_req
{
	DVB_EVENT_REF event_ref;
	CRID_INFO crid_info;
}GET_CRID_INFO_REQ;

typedef struct get_immediate_search_info
{
	ULONG series_id;
	MEMORY_OBJECT *memory_object;
	ULONG count;
}GET_IMMEDIATE_SEARCH_INFO;

typedef struct get_oob_extended_event_info
{
	USHORT event_id;
	SERVICE_REF service_reference;
	MEMORY_OBJECT *memory_obj;
}GET_OOB_EXTENDED_EVENT_INFO;
/*ULive01475365 [Astro 5C]Series Link and PVOD support for SI from CMDC*/

typedef struct cmdc_on_demand_info_req
{
    union
    {
        GET_SCH_GRID_INFO_REQ      get_grid_info_req;
        CAL_GRID_WINDOW_REQ_PARAMS grid_window_req;
        GET_SCH_EXT_EV_INFO_REQ    get_ext_ev_info_req;
        GET_SERVICE_LIST_REQ       get_service_list_req;
        GET_INBAND_SCH_REQ         get_inband_sch_req;
        GET_CONFIG_DOC_REQ         get_config_doc_req;
        CAL_CONTENT_LIST_REQ_PARAMS cl_req_params;
        CAL_EVENT_PROPERTY_REQ     event_property_req;
        GET_CRID_INFO_REQ            get_crid_info_req;
        GET_IMMEDIATE_SEARCH_INFO get_immd_search_info;
        GET_OOB_EXTENDED_EVENT_INFO get_extended_event_info;
    }cmdc_req;
}CMDC_ON_DEMAND_INFO_REQ;


typedef struct cal_info_req
{
    CMDC_API_ResponseListenerCb    callback;  /* Callback function for asynchronous requests */
    CAL_REQ_ID  cal_req_id;      /* Request ID - Out parameter */
    CAL_REQ_TYPE req_type;
    BOOLEAN synch;              /* Synchronous or Asynchronous request */
    CMDC_ON_DEMAND_INFO_REQ info_req;
    ULONG time_out;
} CAL_INFO_REQ;


typedef struct pl_cal_info_req
{
    CAL_REQ_ID cal_req_id;
}PL_CAL_INFO_REQ;

typedef void (*RTC_CAL_TOT_CALL_BACK)(LONG applicable_offset, ULONG current_time);

typedef struct _cal_tot_req_
{
    ULONG pollTime;                         /* Poll time for TOT request, set by RTC */
    RTC_CAL_TOT_CALL_BACK rtcCalTotCBFn;    /* Call back function in RTC to be called after TOT acquistion */
}CAL_TOT_REQ;


typedef struct cal_session_tag
{
    OS_EVENT *cal_session_sem;
    CAL_INFO_REQ cal_info_request;
    BOOLEAN in_use;
    CAL_REQ_ID  req_id;
    USHORT bouquet_id;
    ULONG cmdc_req_handle;
    STATUS cal_status;
    ULONG cal_timer_id;
    CMDC_API_PropertyCollection_Handle prop_coll_handle ;
}CAL_SESSION;


typedef struct
{
    UBYTE num_of_genres;
    UBYTE service_genre_bytes[BYTES_SERVICE_GENRE_LEN];
}GENRE_INFO;

typedef enum abr_mode_
{
    HLSABR,
    NDSABR,
    SMOOTHABR,
    MPEGDAHABR
}ABR_MODE;

typedef struct abr_delivery
{
    UBYTE uri[NW_PB_MAX_URL_LENGTH];
    ULONG uri_length;
    ABR_MODE abr_mode;
    CAL_RESTART_TV_TYPE restart_type;
    ULONG restart_window;
}ABR_DELIVERY;

typedef enum multicast_addr_type
{
    IPV4ASM,
    IPV4SSM,
    IPV6ASM,
    IPV6SSM
}MULTICAST_ADDR_TYPE;

typedef struct multicast_delivery
{
    MULTICAST_ADDR_TYPE    multicast_addr_type;
    UBYTE group_addr[GROUP_ADDR_LENGTH];
    ULONG addr_length;
    USHORT port;
}MULTICAST_DELIVERY;

typedef struct
{
     CAL_SERVICE_DELIVERY_TYPE del_type;
     union
     {
        ABR_DELIVERY abr_delivery;
        MULTICAST_DELIVERY multicast_delivery;
     }delivery_info;
}SERVICE_DELIVERY;

typedef struct service_list
{
    MEMORY_OBJECT cmdc_service_id; /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
    SERVICE_REF service_ref;
    UBYTE service_name[MAX_SERVICE_NAME];
    ULONG service_name_len;
    UBYTE service_provider[MAX_SERVICE_PROVIDER_NAME_LEN];
    UBYTE service_description[MAX_SERVICE_DESC_LEN];
    ULONG desc_length;
    ULONG service_provider_name_length;
    SERV_INFO service_info;
    ULONG pseudo_chan_no;
    ULONG service_type;
    GENRE_INFO service_genre;
    SERVICE_DELIVERY service_delivery;
}SERVICE_LIST;

typedef struct services
{
    USHORT num_of_services;
    USHORT num_of_invalid_services; /*ULive01745534*/
    SERVICE_LIST service_list[CAL_MAX_NUMBER_OF_SERVICES];
#ifdef FEATURE_DEBUG_DIAGNOSTICS
    SYSTEMTIME_CLOCK_CALENDAR clock_calendar;
#endif /* FEATURE_DEBUG_DIAGNOSTICS */
}SERVICES;


#define CAL_MAX_SIMUL_SYNC_REQS    5

typedef struct cal_session_sem
{
    OS_EVENT* cal_session_sem;
    BOOLEAN in_use;
}CAL_SESSION_SEM;

typedef struct cal_cmdc_request
{
    CMDC_API_Client_Handle                   client_handle;
    CMDC_API_Request_Handle                  request_handle;
    CMDC_API_PropertyCollection_Handle       prop_coll_req_handle;
/*this needs to be generated by the caller*/
    CMDC_API_UserTag                         user_tag;
    CMDC_API_ResponseListenerCb              callback;
}CAL_CMDC_REQUEST_CLASS;

typedef struct cal_event_info_req
{
    USHORT num_of_services ;
    ULONG window_start_time ;
    ULONG window_end_time ;
    /* CQ 1490697 - Change interpretation of CMDC service id from Int to string */
    SERVICE_REF service_ref[CAL_MAX_EITSC_SERVICE_REQUESTS] ;
}CAL_EVENT_INFO_REQ;

typedef STATUS (*CMDC_REQUESTOR_CHAIN)(CAL_CMDC_REQUEST_CLASS *this_request);

typedef void (*CMDC_DESTRUCTOR_CHAIN)(CAL_CMDC_REQUEST_CLASS *request);

typedef struct cal_grid_window_ev
{
    UBYTE event_rating;
    BOOLEAN synopsis_included;
    NDS_TIME start_date_time;
    ULONG synopsis_len;
    ULONG long_synopsis_len;
    USHORT event_id;
    ULONG event_title_length;
    ULONG event_duration;
    UBYTE event_title[MAX_TITLE_LEN];
    UBYTE synopsis[MAX_SYNOPSIS_LEN];
    UBYTE *long_synopsis;
    UBYTE event_genre;
    UBYTE event_content;
    CRID_INFO crid_info;
}CAL_GRID_WINDOW_EV;


typedef struct cal_grid_window_serv
{
    ULONG num_of_events;
    SERVICE_REF service_ref;
    CAL_GRID_WINDOW_EV *ev_list;
}CAL_GRID_WINDOW_SERV;


typedef struct cal_grid_window_resp
{
    ULONG num_services;
    ULONG max_events;
    CAL_GRID_WINDOW_SERV *serv_list;
}CAL_GRID_WINDOW_RESP;

typedef struct related_service_info
{
    MEMORY_OBJECT cmdc_service_id;
    MEMORY_OBJECT classification_key;
}RELATED_SERVICE_INFO;

typedef struct related_service_list
{
    RELATED_SERVICE_INFO service_list[MAX_RELATED_SERVICES];
    ULONG num_related_services;
}RELATED_SERVICE_LIST;

typedef struct pl_ip_status_notif
{
    UBYTE ip_status;
    UBYTE interface_type;
}PL_IP_STATUS_NOTIF;

typedef struct cal_extended_event_info
{
    UBYTE *event_synopsis;
    UBYTE *event_title;
    ULONG event_synopsis_length;
    ULONG event_title_length;
    UBYTE event_genre;
    UBYTE event_content;
    UBYTE event_rating;
    ULONG event_duration;
    USHORT  event_start_day;
    ULONG   event_start_time;
    USHORT  event_id;
    CRID_INFO crid_info;
}CAL_EXTENDED_EVENT_INFO;
extern OS_EVENT *f_cal_sync_sem;

/******************************************************************************
 *
 *  Function Name : RequestCalSessionObj
 *  Description   : Gets cal session object
 *
 *  Params        : [IN] const CAL_INFO_REQ *cal_info_req,
 *                  [IN] MEMORY_TAG cal_info_resp_tag,
 *                  [IN] CAL_SESSION **cal_session_obj,
 *                  [IN] BOOLEAN oob
 *  Changes       : none
 *  Returns       : STATUS OK     success
 *                         NOT_OK failure
 *
 ******************************************************************************/
STATUS RequestCalSessionObj(const CAL_INFO_REQ *cal_info_req,
                                CAL_SESSION **cal_session_obj);

/******************************************************************************
 *
 *  Function Name : GetCalSessionObjByReqId
 *  Description   : Gets cal session object by session id
 *
 *  Params        : [IN]  USHORT si_req_id   session id
 *                  [OUT] CAL_SESSION **cal_session   session object
 *  Changes       :    none
 *  Returns       : STATUS
 *
 ******************************************************************************/

STATUS GetCalSessionObjBySIReqId(USHORT si_req_id, CAL_SESSION * * cal_session);

/******************************************************************************
 *
 *  Function Name : GetCalSessionObjByReqId
 *  Description   : Gets cal session object by session id
 *
 *  Params        : [IN]  CAL_REQ_ID cal_req_id   session id
 *                  [OUT] CAL_SESSION **cal_session   session object
 *  Changes       :    none
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS GetCalSessionObjByReqId(CAL_REQ_ID cal_req_id, CAL_SESSION **cal_session);


/******************************************************************************
 *
 *  Function Name : ReleaseCalSessionObj
 *  Description   : Releases cal session object
 *
 *  Params        :[IN] CAL_SESSION *cal_session_object
 *  Changes       : none
 *  Returns       : STATUS OK
 *
 ******************************************************************************/
STATUS ReleaseCalSessionObj(CAL_SESSION *cal_session_object);

/******************************************************************************
 *
 *  Function Name : Cal_ReleaseCalSessionObjById
 *  Description   : Releases cal session object by session id
 *
 *  Params        : [IN] CAL_REQ_ID cal_req_id
 *  Changes       : none
 *  Returns       : STATUS OK     success
 *                         NOT_OK failure
 *
 ******************************************************************************/
STATUS Cal_ReleaseCalSessionObjById(CAL_REQ_ID cal_req_id);

/******************************************************************************
 *
 *  Function Name : GetInbandSch
 *
 *  Description   : Passes inband schedule request to cmdc client
 *
 *  Params        : [IN] CAL_SESSION *cal_session
 *  Changes       : none
 *  Returns       : STATUS OK     success
 *                         NOT_OK failure
 *
 ******************************************************************************/
STATUS GetInbandSch(CAL_SESSION *cal_session);

/******************************************************************************
 *
 *  Function Name : GetGridInfo
 *
 *  Description   :
 *
 *  Input Params  :
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS GetGridInfo(CAL_SESSION *cal_session);


/******************************************************************************
 *
 *  Function Name : GetGridWindowEvents
 *
 *  Description   :
 *
 *  Input Params  :
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS GetGridWindowEvents(CAL_SESSION *cal_session);


/******************************************************************************
 *
 *  Function Name : ExtracGridInfo
 *  Description   :
 *
 *  Input Params  :
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ExtracGridInfo(const CAL_SESSION *cal_session, MEMORY_TAG service_mem_tag, UBYTE num_of_events);

/*******************************************************************************
 *
 *  Function Name : GetCalRequestId
 *  Description   : This function gets a request id to identify the SI request
 *
 *  Parameters    : Input-  None
 *                  Output- request_id
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
void GetCalRequestId(USHORT *request_id);


/******************************************************************************
 *
 *  Function Name : CmdcInfoRequest
 *  Description   : Dispatches cmdc info requests
 *
 *  Params        : [IN] CAL_INFO_REQ *cal_info_req     request structure
 *                : [IN] MEMORY_TAG cal_info_resp_tag    response tag
 *                : [IN] BOOLEAN oob    TRUE- on demand query
 *                                      FALSE- inband query
 *  Changes       : none
 *  Returns       : status
 *
 ******************************************************************************/
STATUS CmdcInfoRequest(const CAL_INFO_REQ *cal_info_req,
                       MEMORY_TAG cal_info_resp_tag,
                       BOOLEAN oob);

/******************************************************************************
 *
 *  Function Name : ConvertCmdcStatusToCoreStatus
 *  Description   : Converts cmdc client status to core status
 *
 *  Params        : [IN] SYSTEM_STATUS cmdc_status
 *  Changes       : none
 *  Returns       : STATUS    core status
 *
 ******************************************************************************/
STATUS ConvertCmdcStatusToCoreStatus(SYSTEM_STATUS cmdc_status);

/******************************************************************************
 *
 *  Function Name : CopyStringFromSourceToDestBuffer
 *  Description   : Copy string from source buffer to destination buffer
 *
 *  Params        : [IN]  const UBYTE *source_string
 *                  : [IN]  USHORT source_len
 *                  : [OUT] UBYTE *destination_buffer
 *                : [OUT] USHORT *dest_len
 *
 *  Returns       : none
 *
 ******************************************************************************/
void CopyStringFromSourceToDestBuffer(const UBYTE *source_string,
                                      UBYTE *destination_buffer,
                                      USHORT source_len,
                                      USHORT *dest_len);

/******************************************************************************
 *
 *  Function Name : InitCalSessionObj
 *  Description   : Initialise cal session object
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void InitCalSessionObj(void);

/******************************************************************************
 *
 *  Function Name : MapCmdcServiceIdToServiceRef
 *  Description   : Returns cmdc service reference for the requested service
 *
 *  Params        : [OUT]  ULONG *cmdc_service_id
 *                  [IN] const SERVICE_REF *service_ref
 *  Changes       : none
 *  Returns       : STATUS OK     success
 *                         NOT_OK failure
 *
 ******************************************************************************/
STATUS MapCmdcServiceIdToServiceRef(MEMORY_OBJECT *cmdc_service_id, SERVICE_REF *service_ref);

/******************************************************************************
 *
 *  Function Name : MapServiceRefToCmdcServiceId
 *  Description   : Returns cmdc service id for the requested service
 *
 *  Params        : [IN]  ULONG *cmdc_service_id
 *                  [OUT] const SERVICE_REF *service_ref
 *  Changes       : none
 *  Returns       : STATUS OK     success
 *                         NOT_OK failure
 *
 ******************************************************************************/
STATUS MapServiceRefToCmdcServiceId(MEMORY_OBJECT *cmdc_service_id, const SERVICE_REF *service_ref);

/******************************************************************************
 *
 *  Function Name : Cal_SystemStringGetInteger
 *  Description   : Gets an integer from system string
 *
 *  Params        : [IN] SYSTEMSTRING_Handle handle
 *  Changes       : none
 *  Returns       : ULONG ret_integer
 *
 ******************************************************************************/
ULONG Cal_SystemStringGetInteger(SYSTEMSTRING_Handle handle);

/******************************************************************************
 *
 *  Function Name : Cal_SystemStringGetBytes
 *  Description   : Gets string from system string handle
 *
 *  Params        : [IN]  SYSTEMSTRING_Handle handle
 *                : [IN]  USHORT buffer_len
 *                : [OUT] UBYTE *buffer
 *                : [OUT] USHORT *actual_len
 *  Changes       : none
 *  Returns       : STATUS OK       success
 *                         NOT_OK   failure
 *
 ******************************************************************************/
STATUS Cal_SystemStringGetBytes(SYSTEMSTRING_Handle handle,
                                UBYTE *buffer,
                                 ULONG buffer_len,
                                 ULONG *actual_len);

/******************************************************************************
 *
 *  Function Name : Cal_SystemLocatorGetDvbTriplet
 *  Description   : Gets dvb triplet from system locator
 *
 *  Params        : [IN]  SYSTEMLOCATOR_Handle dvbTriplet
 *                : [OUT] SERVICE_REF *service_ref
 *  Changes       : none
 *  Returns       : SYSTEM_STATUS
 *
 ******************************************************************************/
SYSTEM_STATUS Cal_SystemLocatorGetDvbTriplet(SYSTEMLOCATOR_Handle dvbTriplet,
                                             SERVICE_REF *service_ref);

/******************************************************************************
 *
 *  Function Name : Cal_CreateSystemLocatorDvbEventRef
 *  Description   :
 *
 *  Input Params  :
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
SYSTEM_STATUS Cal_CreateSystemLocatorDvbEventRef(SYSTEMLOCATOR_Handle *handle,
                                                 const DVB_EVENT_REF *event_ref);

/****************************************************************************
*
*  Function Name : Cal_SystemLocatorDelete
*  Description   : Deletes system locator
*  Parameters    : SYSTEMLOCATOR_Handle handle
*  Returns       : none
*
*****************************************************************************/
void Cal_SystemLocatorDelete(SYSTEMLOCATOR_Handle handle);

/******************************************************************************
 *
 *  Function Name : Cal_CreateSystemStringInteger
 *  Description   : Gets system string handle from an integer
 *
 *  Params        : [IN]  ULONG value
 *                : [IN]  ISO639 *lang
 *                : [OUT] SYSTEMSTRING_Handle *handle
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_CreateSystemStringInteger(ULONG value,
                                   const ISO639 *lang,
                                   SYSTEMSTRING_Handle *handle);

/******************************************************************************
 *
 *  Function Name : Cal_CreateSystemString
 *  Description   : Creates system string handle from string
 *
 *  Params        : [IN] UBYTE *string
 *                : [IN] UBYTE string_len
 *                : [IN] ISO639 *language
 *                : [OUT] SYSTEMSTRING_Handle *handle
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_CreateSystemString(const UBYTE *string,
                            UBYTE string_len,
                            const ISO639 *language,
                            SYSTEMSTRING_Handle *handle);

/******************************************************************************
 *
 *  Function Name : Cal_CreateSystemStringLong
 *  Description   : Cretes system string handle for long strings
 *
 *  Params        : [IN] UBYTE *string
 *                : [IN] UBYTE string_len
 *                : [IN] ISO639 *language
 *                : [OUT] SYSTEMSTRING_Handle *handle
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_CreateSystemStringLong(const UBYTE *string,
                                ULONG string_len,
                                const ISO639 *language,
                                SYSTEMSTRING_Handle *handle);

/******************************************************************************
 *
 *  Function Name : Cal_SystemStringDestroy
 *  Description   : Destroys system string
 *
 *  Params        : [IN] SYSTEMSTRING_Handle handle
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_SystemStringDestroy(SYSTEMSTRING_Handle handle);

/******************************************************************************
 *
 *  Function Name : Cal_SystemLocatorGetEventId
 *  Description   : Gets event id from system locator handle
 *
 *  Params        : [IN] SYSTEMLOCATOR_Handle handle
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
USHORT Cal_SystemLocatorGetEventId(SYSTEMLOCATOR_Handle handle);

/*******************************************************************************
 *
 *  Function Name : Cal_SystemStringGetEventGenre
 *  Description   : Gets event genre from system string handle
 *                  String encoded in systemstring is of the format 'a~b'
 *                  where a is genre encoded in hexadecimal
 *                  b is sub-genre encoded in hexadecimal
 *
 *  Params        : [IN] SYSTEMSTRING_Handle handle
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
UBYTE Cal_SystemStringGetEventGenre(SYSTEMSTRING_Handle handle) ;


/******************************************************************************
 *
 *  Function Name : CAL_ServiceListRequest
 *  Description   : Passes service list request to cmdc client
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : STATUS OK     success
 *                         NOT_OK failure
 *
 ******************************************************************************/
void CAL_ServiceListRequest(CAL_REQ_TYPE cal_request_type);

/******************************************************************************
 *
 *  Function Name : GetCmdcClientRegisteredHandle
 *  Description   :
 *
 *  Input Params  :
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
ULONG GetCmdcClientRegisteredHandle(void);

/******************************************************************************
 *
 *  Function Name : CopyDataToBuffer
 *  Description   : Copy data to memory
 *
 *  Input         : [IN] const UBYTE *data_ptr    pointer to data
 *                  [IN] ULONG data_length
 *
 *  Returns       : Memory tag
 *
 ******************************************************************************/
void CopyDataToBuffer(MEMORY_OBJECT *memBlockLog, const UBYTE *data_ptr, ULONG data_length);
/******************************************************************************
 *
 *  Function Name : InbandScheduleRequest
 *
 *  Description   : Requests eit from cmdc server which will be cached
 *
 *  Params        : [IN] USHORT bouquet_id,
 *                  [IN] ULONG window_start_time,
 *                  [IN] ULONG window_end_time,
 *                  [IN] const ULONG *cmdc_service_id,
 *                  [IN] USHORT num_of_Service
 *  Changes       : none
 *  Returns       : STATUS OK      success
 *                         NOT_OK  failure
 *
 ******************************************************************************/
STATUS InbandScheduleRequest(CAL_EVENT_INFO_REQ *cal_ev_info_req);

/******************************************************************************
 *
 *  Function Name : CAL_FreeEitService
 *  Description   : Frees eit service(service event list) memory tag
 *
 *  Params        : [IN] MEMORY_TAG eit_service_tag
 *                  [IN] ULONG num_of_events
 *  Changes       : none
 *  Returns       : CAL_STATU
 *
 ******************************************************************************/

STATUS CAL_FreeEitService(MEMORY_OBJECT *eit_service_mem_block, ULONG num_of_events);

/******************************************************************************
 *
 *  Function Name : ExtractGridWindowEvents
 *  Description   : Extract grid window information from cmdc response
 *
 *  Params        : [IN] const CAL_SESSION *cal_session
 *                  [IN] UBYTE num_of_service
 *                  [IN] const CAL_EITSC_SERVICE *service_list     list of services
 *                                                                  with cmdc response
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
STATUS ExtractGridWindowEvents(const CAL_SESSION *cal_session,
                               UBYTE num_of_service,
                               const CAL_EITSC_SERVICE *service_list);

/******************************************************************************
 *
 *  Function Name : ProcessInbandSchResp
 *  Description   : Processing inband shedule response, updates service status,
 *                  schedules eitsc for other services
 *
 *  Params        : CAL_SESSION *cal_session    cal session pointer
 *                : const CAL_EITSC_SERVICE *eit_service  pointer to event list
 *                : ULONG num_of_service    number of services
 *
 *  Returns       : none
 *
 ******************************************************************************/
void ProcessInbandSchResp(const CAL_EITSC_SERVICE *eit_service,
                          ULONG num_of_service);

/******************************************************************************
 *
 *  Function Name : InbandSchComplete
 *  Description   : Called when the eit for specified duration is acquired and cached
 *                  for all the eit services
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void InbandSchAcquisitionComplete(void);

/******************************************************************************
 *
 *  Function Name : Cal_TdtArrived
 *  Description   : This is a callback function, called once TDT is arrived,
 *                  if service list is acquired and application has registered
 *                  eit services, then start scheduling eitsc for ip services
 *                  with cmdc
 *
 *  Params        : const NDS_TIME *nds_time    gmt time
 *
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_TdtCb(const NDS_TIME *nds_time);

/******************************************************************************
 *
 *  Function Name : ProcessEventlistForUpdate
 *  Description   : Change the eit service status to CAL_SCHEDULE_EITSC for al
 *                  the services
 *
 *  Params        : none
 *
 *  Returns       : none
 *
 ******************************************************************************/
void ProcessEventlistForUpdate(void);

/******************************************************************************
 *
 *  Function Name : Cal_SetSessionTimerId
 *  Description   : Sets timer id to cal session object
 *
 *  Params        : [IN] CAL_SESSION *cal_session
 *                  [IN] ULONG cal_timer_id
 *  Changes       : none
 *  Returns       : STATUS OK
 *
 ******************************************************************************/
STATUS Cal_SetSessionTimerId(CAL_SESSION *cal_session, ULONG timer_id);

/******************************************************************************
 *
 *  Function Name : GetCalSessionObjByTimerId
 *  Description   : Gets cal session object by timer id
 *
 *  Params        : [IN]  ULONG cal_timer_id          timer id
 *                  [OUT] CAL_SESSION **cal_session   session object
 *  Changes       : none
 *  Returns       : STATUS OK     on success
 *                         NOT_OK failure
 *
 ******************************************************************************/
STATUS GetCalSessionObjByTimerId(ULONG cal_timer_id, CAL_SESSION **cal_session);

/******************************************************************************
 *
 *  Function Name : Cal_GridWindowRequestTimeout
 *  Description   : In case of sync grid window request, timer will be set for
 *                  each request, on timeout the request will be abandoned
 *
 *  Params        : [IN] CAL_SESSION *cal_session          cal session
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
STATUS Cal_GridWindowRequestTimeout(CAL_SESSION *cal_session);

/***********************************************************************************
 *
 *  Function Name : Cal_GridWindowCallback
 *
 *  Description   : This function is called as a CallBack when CAL response comes
 *                  for Grid Window request and posts an event to app task informing
 *                  about it.
 *  Parameters    : Input-   oob_status       : oob response status
 *                  Input-   resp_tag         : memory tag pointing to the
 *                                              response buffer
 *                  Input-   req_id           : request id to identify the oob
 *                                              asynch request
 *  Changes       : None
 *  Returns       :
 *                  OK                                 Succes
 *                  NOT_OK                             Failure
 **********************************************************************************/
STATUS Cal_GridWindowCallback(STATUS cal_status,
                                  USHORT cal_req_id);

/******************************************************************************
 *
 *  Function Name : ServicelistTimedout
 *  Description   : Called on service list timeout, passes timeout event to app
 *
 *  Params        : [IN] USHORT bouquet_id
 *  Changes       : none
 *  Returns       : STATUS OK
 *
 ******************************************************************************/
STATUS ServicelistTimedout(USHORT bouquet_id);

/******************************************************************************
 *
 *  Function Name : Cal_ServiceListAcquired
 *  Description   : The function is called once service list is
 *                  aqcuired, if tdt is arrived and application has registered
 *                  eit services, then start scheduling eitsc for ip services
 *                  with cmdc.
 *  Input Params  :
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void Cal_ServiceListAcquired(void);

/******************************************************************************
 *
 *  Function Name : Cal_GetServiceFromServiceListByReference
 *  Description   : Gets service url
 *
 *  Params        : [IN]  const SERVICE_REF* service_ref
 *  Changes       : none
 *  Returns       : SERVICE_LIST*
 *
 ******************************************************************************/
SERVICE_LIST* Cal_GetServiceFromServiceListByReference(const SERVICE_REF *service_ref);

/******************************************************************************
 *
 *  Function Name : SetSeedForRandomNumberGeneration
 *  Description   : Sets timer for event list update
 *
 *  Params        : UBYTE seed
 *  Returns       : none
 *
 ******************************************************************************/
void SetSeed(USHORT seed);

/******************************************************************************
 *
 *  Function Name : RetrieveContentDetail
 *  Description   : Retrieves content detail
 *
 *  Params        : [IN] CAL_SESSION *cal_session
 *                  [IN] CMDC_API_Content_List_Response_t *response
 *  Changes       : none
 *  Returns       : STATUS OK      success
 *                         NOT_OK  failure
 *
 ******************************************************************************/
STATUS RetrieveContentDetail(CAL_SESSION *cal_session, void *ptr);

/******************************************************************************
 *
 *  Function Name : RetrieveScheduleInfo
 *  Description   : Retrieves schedule information could be inband or on demand
 *
 *  Params        : [IN] CAL_SESSION *cal_session
 *                  [IN] CMDC_API_Schedule_Response_t *response
 *  Changes       : none
 *  Returns       : STATUS OK      success
 *                         NOT_OK  failure
 *
 ******************************************************************************/
STATUS RetrieveScheduleInfo(CAL_SESSION *cal_session, void *ptr);


/******************************************************************************
 *
 *  Function Name : Cal_ResetEitServices
 *  Description   : Resest number of eit services
 *
 *  Params        : none
 *
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_ResetEitServices(void);

/******************************************************************************
 *
 *  Function Name : GetInbandEitService
 *  Description   : Gives the pointer to the eit service
 *
 *  Params  : [IN] const SERVICE_REF *service_ref
 *          : [OUT] ULONG *num_of_events     number of events in a service
 *
 *  Returns : Pointer to the eit service
 *
 ******************************************************************************/
CAL_EVENT_INFO* GetInbandEitService(const SERVICE_REF *service_ref, ULONG *num_of_events);

/******************************************************************************
 *
 *  Function Name : CAL_GetEventByEventId
 *  Description   : Get the event details by event id
 *
 *  Params        : [IN]    CAL_EVENT_INFO *eit_service_ptr
 *                : [IN] USHORT event_id
 *                : [IN] ULONG num_of_events
 *
 *  Returns       : pointer to CAL_EVENT_INFO
 *
 ******************************************************************************/
CAL_EVENT_INFO* CAL_GetEventByEventId(CAL_EVENT_INFO *eit_service_ptr, USHORT event_id, ULONG num_of_events);

/******************************************************************************
 *
 *  Function Name : ExtractExtEvInfo
 *  Description   :
 *
 *  Input Params  :
 *  Output Params :
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ExtractEvInfo(MEMORY_TAG resp_tag,
                     MEMORY_TAG service_mem_tag,
                     ULONG num_of_events,
                     USHORT event_id);

/******************************************************************************
 *
 *  Function Name : CheckAndScheduleServiceEitsc
 *  Description   : It checks for al the services whether eitsc is available or
 *                  not, if not, it will schedule eitsc for that service with
 *                  cmdc
 *
 *  Params        : none
 *
 *  Returns       : none
 *
 ******************************************************************************/
void CheckAndScheduleServiceEitsc(void);

/******************************************************************************
 *
 *  Function Name : RetryScheduleServiceEitscOnFailure
 *  Description   : Retries to schedule EITSC for service in case of 
 *                  server error or http communication error
 *
 *  Params        : none
 *
 *  Returns       : none
 *
 ******************************************************************************/
void RetryScheduleServiceEitscOnFailure(void);

/****************************************************************************
*
*  Function Name:  UpdateEITRetryInfo   
*  Description   : Resets the Parameters related with EIT
*  Parameters    :None
*  Returns       :None
*    
*****************************************************************************/
void UpdateEITRetryInfo(void);

/******************************************************************************
 *
 *  Function Name : ResetEitscRetryCountForServerError
 *  Description   : Resets the EITSC retry count in case of server or communication error
 *
 *  Params        : none
 *
 *  Returns       : none
 *
 ******************************************************************************/
void ResetEitscRetryCountForServerError(void);

/****************************************************************************
*
*  Function Name:  Eitsc_GetEITCacheRetryCount   
*  Description   : Get the Eitsc Cache Retry Count
*  Parameters    :        
*  Returns       : Retruns the number of times retry happened for eit cache.
*    
*****************************************************************************/
UBYTE Eitsc_GetEITCacheRetryCount(void);

/****************************************************************************
*
*  Function Name:  Eitsc_GetServiceEITCacheRetryCount
*  Description   : Get the Eitsc Cache Retry Count for a service for which EITSC acquisition has
*                       failed due to server error or some problem with communication with server.
*  Parameters    :        
*  Returns       : Retruns the number of times retry happened for eit cache.
*    
*****************************************************************************/
UBYTE Eitsc_GetServiceEITCacheRetryCount(void);

#ifdef FEATURE_DEBUG_DIAGNOSTICS
/******************************************************************************
 *
 *  Function Name : Cal_SetLastInBandEventListCacheTime
 *  Description   : Sets the last time when the inband event list was cached.
 *
 *  Params        : SYSTEMTIME_CLOCK_CALENDAR *cache_time
 *
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_SetLastInBandEventListCacheTime(SYSTEMTIME_CLOCK_CALENDAR *cache_time);

/******************************************************************************
 *
 *  Function Name : Cal_GetLastInBandEventListCacheTime
 *  Description   : Gets the last time when the inband event list was cached.
 *
 *  Params        : UBYTE *diagnostics_info,
 *                : USHORT buffer_size
 *
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_GetLastInBandEventListCacheTime(UBYTE *diagnostics_info, USHORT buffer_size);

/******************************************************************************
 *
 *  Function Name : Cal_GetEventListCacheInfo
 *  Description   : Gets the number of services for whcih the cache was updated,
 *                       also gets the number of services and their service references
 *                       for which the cache failed if any.
 *
 *  Params        : UBYTE *diagnostics_info, USHORT buffer_size
 *
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_GetEventListCacheInfo(UBYTE *diagnostics_info, USHORT buffer_size);

/******************************************************************************
 *
 *  Function Name : SetLastServiceListCacheTime
 *  Description   : Sets the last time when the service list was cached.
 *
 *  Params        : SYSTEMTIME_CLOCK_CALENDAR *cache_time
 *
 *  Returns       : none
 *
 ******************************************************************************/
void SetLastServiceListCacheTime(SYSTEMTIME_CLOCK_CALENDAR *cache_time);

/******************************************************************************
 *
 *  Function Name : GetLastServiceListCacheTime
 *  Description   : Gets the last time when the service list was cached.
 *
 *  Params        : UBYTE *diagnostics_info,
 *                : USHORT buffer_size
 *
 *  Returns       : none
 *
 ******************************************************************************/
void GetLastServiceListCacheTime(UBYTE *diagnostics_info, USHORT buffer_size);

/******************************************************************************
 *
 *  Function Name : GetNextCacheUpdateTime
 *  Description   : Gets the next time when the service list/EIT will be cached.
 *
 *  Params        : CAL_UPDATE_TYPE update_type,
 *                : SYSTEMTIME_CLOCK_CALENDAR *next_update_time
 *
 *  Returns       : SYSTEM_STATUS
 *
 ******************************************************************************/
SYSTEM_STATUS GetNextCacheUpdateTime(CAL_UPDATE_TYPE update_type, SYSTEMTIME_CLOCK_CALENDAR *next_update_time);
#endif /* FEATURE_DEBUG_DIAGNOSTICS */

/******************************************************************************
 *
 *  Function Name : Cal_UTF_SystemStringGetBytes
 *  Description   : Gets string from system string handle
 *
 *  Params        : [IN]  SYSTEMSTRING_Handle handle
 *                : [IN]  USHORT buffer_len
 *                : [OUT] UBYTE *buffer
 *                : [OUT] USHORT *actual_len
 *  Changes       : none
 *  Returns       : STATUS OK       success
 *                         NOT_OK   failure
 *
 ******************************************************************************/
STATUS Cal_UTF_SystemStringGetBytes(SYSTEMSTRING_Handle handle,
                                 UBYTE *buffer,
                                 ULONG buffer_len,
                                 ULONG *actual_len);


STATUS Cal_SystemStringGetBytesPrefEncoding(SYSTEMSTRING_Handle handle,
                                 UBYTE *buffer,
                                 ULONG buffer_len,
                                 ULONG *actual_len);
void CAL_CmdcConfigDocResponseCb (CMDC_API_Notify_Response_t *response);

STATUS CAL_Perform_ConfigDocRequest(CAL_CMDC_REQUEST_CLASS *this_request);


SYSTEM_STATUS Get_PropertyInt(CMDC_API_Object_Handle object_handle,
                                      ULONG prop_id,
                                      ULONG *result);
SYSTEM_STATUS Get_PropertyBool(CMDC_API_Object_Handle object_handle,
                                        ULONG prop_id,
                                        CMDC_API_Boolean_Type_t *result);

CAL_RESTART_TV_TYPE RetrievRestartTvType(CMDC_API_Service_AbrNdsDelivery_RestartType_t restartType);

STATUS CAL_SI_RESPONSE_Process_ServiceList(CAL_CMDC_RESPONSE_OBJECT *current_response);

void Cal_ResetServiceList(void);

void GetBouquetIDAsSystemStringHandle(SYSTEMSTRING_Handle *boquet_handle);

STATUS PerformServiceListRequest(CAL_CMDC_REQUEST_CLASS *this_request);

void CAL_CmdcServiceListResponseCb(CMDC_API_Notify_Response_t *response);

void CAL_CmdcCridInfoResponseCb(CMDC_API_Notify_Response_t *response);

void CAL_CmdcImmediateSearchResponseCb(CMDC_API_Notify_Response_t *response);

void CAL_CmdcOOBExtendedEventInfo(CMDC_API_Notify_Response_t *response);

STATUS SI_RESPONSE_Process_ServiceList(CAL_CMDC_RESPONSE_OBJECT * current_response,CAL_SESSION *cal_session);

STATUS CmdcServiceListRequest(const CAL_INFO_REQ *cal_info_req );

/* CQ 1266623 */
void CAL_CmdcTotResponseCb(CMDC_API_Notify_Response_t *response);
STATUS CAL_RESPONSE_TimeOffset(CAL_CMDC_RESPONSE_OBJECT *current_response);

SYSTEM_STATUS Cal_SystemLocatorGetDvbQuadraplet(SYSTEMLOCATOR_Handle dvbQuadraplet,
                                                DVB_EVENT_REF *ev_ref);
UBYTE GetRegionCode(void);
COUNTRY_CODE GetCountryCode(void);

STATUS GetCurrentApplicableTimeOffset(CAL_COUNTRY_REGION_CODES country_region_codes,
                                             ULONG current_time,
                                             CAL_TIME_OFFSET *current_time_offset,
                                             ULONG *minimum_time_diff,
                                             LONG *applicable_offset);

/* Inband Processing functions for CMDCv2 */
void CAL_CmdcInbandResponseCb(CMDC_API_Notify_Response_t *response) ;
STATUS CAL_RESPONSE_InbandSchedule(CAL_CMDC_RESPONSE_OBJECT *current_response);
STATUS CAL_Perform_InbandScheduleRequest(CAL_CMDC_REQUEST_CLASS *this_request) ;

STATUS CAL_Perform_GridWindowRequest(CAL_CMDC_REQUEST_CLASS *this_request);
void CAL_CmdcGridWindowResponseCb(CMDC_API_Notify_Response_t *response);
STATUS CAL_RESPONSE_GridWindow(CAL_CMDC_RESPONSE_OBJECT *current_response);

/******************************************************************************
 *
 *  Function Name : Cal_CreateGridWindowMemory
 *  Description   :
 *
 *  Params        :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void* Cal_CreateGridWindowMemory(ULONG num_services,
                                 ULONG num_events);

/******************************************************************************
 *
 *  Function Name : MatchServiceRef
 *  Description   :
 *
 *  Params        :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/

/******************************************************************************
 *
 *  Function Name : Cal_FreeGridWindowMemory
 *  Description   :
 *
 *  Params        :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void Cal_FreeGridWindowMemory(void *tag);

/******************************************************************************
 *
 *  Function Name : GetGridWindowBuffer
 *  Description   :
 *
 *  Params        :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void *GetGridWindowBuffer(void);

BOOLEAN MatchServiceRef(const SERVICE_REF *serv1, const SERVICE_REF *serv2);


/******************************************************************************
 *
 *  Function Name : Cal_GetEventDetailsFromGridResp
 *  Description   :
 *
 *  Params        :
 *
 *  Changes       :
 *  Returns       :
 *
 ******************************************************************************/
void* Cal_GetEventDetailsFromGridResp(USHORT event_id,
                                      const SERVICE_REF *service_ref);


/******************************************************************************
 *
 *  Function Name : ConvertOsStatusToCoreStatus
 *  Description   :
 *
 *  Params        :
 *                :
 *  Returns       :
 *
 ******************************************************************************/
STATUS ConvertOsStatusToCoreStatus(OS_STATUS os_status);

STATUS CmdcGridWindowRequest(const CAL_INFO_REQ *cal_info_req);

STATUS ExtractGridWindowResponse(CAL_CMDC_RESPONSE_OBJECT *current_response);
STATUS ProcessGridWindowResp(CAL_SESSION *cal_session);
UBYTE CheckServiceProviderLimit(USHORT serv_indx, UBYTE max_size);
UBYTE GetNumGenresByIndex(USHORT serv_indx);
void RetrieveGenreByteByIndex(EPG_INFO_FROM_SDT *epg_information, USHORT serv_indx);
void GetServiceRefbyIndex(USHORT serv_index,SERVICE_REF *service_ref);
UBYTE CheckServiceNameLimit(USHORT serv_indx, UBYTE max_size);
UBYTE CheckLengthLimit(UBYTE length, UBYTE max_size);
void GetServiceName(UBYTE *name, USHORT serv_indx, UBYTE name_length);
void GetServiceProviderName(UBYTE *provider, USHORT serv_indx, UBYTE provider_length);
void PopulateServiceInfo(SERV_INFO *service_info, USHORT serv_indx);
UBYTE ServiceTypeByIndex(ULONG serv_indx);
STATUS PopulateServiceRef(SERVICE_REF *service_ref, USHORT serv_indx);
STATUS ProcessServiceReference(UBYTE service_type, SERVICE_REF *service_ref, USHORT serv_indx );
UBYTE GetServiceTypeByIndex(USHORT serv_indx);
USHORT GetPseudoChannelNumber(USHORT serv_indx);
MEMORY_OBJECT* GetCMDCServiceId(USHORT service_indx);
CAL_RESTART_TV_TYPE GetRestartType(USHORT indx);
ULONG GetRestartWindow(USHORT indx);
void GetRestartURI(UBYTE *url, USHORT indx);
SERVICE_LIST* GetServiceListByRef(USHORT service_indx);
void UpdateNumServices(ULONG num_result_elems);
/*ULive01745534*/
USHORT GetNumberOfInvalidServices(void);
void IncreamentNumOfInvalidServicesByOne(void);
void IncreamentNumOfServiceByOne(void);
void CAL_Release_Individual_Handles(CAL_CMDC_REQUEST_CLASS *request_class, BYTE indx);

STATUS CAL_SetFilterParam_Language(CAL_SESSION *calSession, CAL_CMDC_REQUEST_CLASS *this_request) ;
STATUS CAL_SetFilterParam_RegionID(CAL_SESSION *calSession, CAL_CMDC_REQUEST_CLASS *this_request) ;
void Cal_SetTimer(ULONG delay, ULONG msg_ev, CAL_SESSION *cal_session);
void GetStartTimeAndEndTime(CAL_EVENT_INFO_REQ *cal_ev_info_req);
void PrintGridResponse(const CAL_GRID_WINDOW_RESP *resp);
void Cal_UpdateResponseHandler(USHORT si_req_id);
void SchNormal_response_callback(CAL_SESSION *cal_session, CAL_CMDC_RESPONSE_PL *cmdc_response_payload);
void SchCancel_response_callback(CAL_SESSION *cal_session,CAL_CMDC_RESPONSE_PL *cmdc_response_payload);

/******************************************************************************
 *
 *  Function Name : Cal_SystemLocatorDestroy
 *  Description   : Destroys system locator
 *
 *  Params        : [IN] SYSTEMLOCATOR_Handle handle
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
void Cal_SystemLocatorDestroy(SYSTEMLOCATOR_Handle handle);

/******************************************************************************
 *
 *  Function Name : Cal_CreateGenericSystemLocator
 *  Description   : Creates the systemlocator of type SYSTEMLOCATOR_TYPE_GENERIC_ID
 *                  using SYSTEMLOCATOR_PROTOCOL_GENERIC_ID protocol, and sets
 *                  the necessary properties of the locator
 *
 *  Params        : [IN] UBYTE *string
 *                : [OUT] SYSTEMLOCATOR_Handle *handle
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
void Cal_CreateGenericSystemLocator(const UBYTE *string,
                                           SYSTEMLOCATOR_Handle *handle);

/****************************************************************************
*
*  Function Name:  RetrieveCMDCResponseHandle
*  Description   :Retrives the Cal session object and Check for error status
*  Parameters    :CAL_SESSION **cal_session,CAL_CMDC_RESPONSE_PL *payload
*  Returns       : STATUS
*
*****************************************************************************/
STATUS RetrieveCMDCResponseHandle(CAL_SESSION **cal_session,
                                  CAL_CMDC_RESPONSE_PL *payload);

/****************************************************************************
*
*  Function Name:  CalSession_free
*  Description   :Release the Cal Session
*  Parameters    : CAL_SESSION *cal_session, CAL_CMDC_RESPONSE_PL *payload
*  Returns       : void
*
*****************************************************************************/
void CalSession_free(CAL_SESSION *cal_session, CAL_CMDC_RESPONSE_PL *payload);

/****************************************************************************
*
*  Function Name : GetCalTaskSourceId
*  Description   : Returns cal task source id
*  Parameters    : none
*  Returns       : source id of cal task
*
*****************************************************************************/
UBYTE GetCalTaskSourceId(void);

extern BOOLEAN IsIpAddressAcquired(void);

/****************************************************************************
*
*  Function Name :  GetSystemLangISO639
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void Cal_GetSystemLangISO639(SYSTEMLANG_ISO639 *system_lang);

void Cal_GridWindowInit(void);
void* Cal_GetGridWindowMemory(void);
void Cal_PutGridWindowMemory(void *tag);

BOOLEAN CalCheckForCRIDINFO(CAL_EVENT_INFO *event_info);
STATUS Crid_Info_Process(CRID_INFO *crid_info, CAL_CMDC_RESPONSE_OBJECT *currentResponse);
STATUS Immediate_Search_Response (CAL_CMDC_RESPONSE_OBJECT *cal_cmdc_response_object, MEMORY_OBJECT *mem_obj, ULONG *count);
STATUS PerformCridInfoRequest(CAL_CMDC_REQUEST_CLASS* this_request);
STATUS PerformImmediateSearchRequest(CAL_CMDC_REQUEST_CLASS *this_request);
STATUS PerformExtendedInfoRequest(CAL_CMDC_REQUEST_CLASS* this_request);
STATUS Extended_Info_Process(CAL_SESSION *cal_session, CAL_CMDC_RESPONSE_OBJECT *response_object);
void PendOnCalSyncSem(CAL_REQ_ID  cal_req_id);

void CalResetServiceListBouquetHandler(void);
void ClearServiceListTimer(void);
void ClearEventListTimer(void);
ULONG GetEventListTimerId(void);
void SetEventListTimerId(ULONG timer_id);

/****************************************************************************
*
*  Function Name : GetSysLocHandlesFromServiceRef
*  Description   : Converts service reference to cmdc service id and creates
*                  system locaters
*  Parameters    :
*  Returns       :
*  CQ 1490697 - Change interpretation of CMDC service id from Int to string
*****************************************************************************/
void GetSysLocHandlesFromServiceRef(SERVICE_REF *service_ref,
                                    SYSTEMLOCATOR_Handle *sys_loc_handle,
                                    ULONG num_of_services);

/* ULive01465880 */
/******************************************************************************
*
*  Function Name : DestroySysLocHandles
*  Description   : Destroys array of systemLocator handles.
*  Parameters    : [IN]numOfHdls - number of systemlocator handles passed
*                  [IN]sysLocHdls - array of SystemLocator handles
*  Returns       : void
*
*******************************************************************************/
void DestroySysLocHandles(ULONG numOfHdls,
                          SYSTEMLOCATOR_Handle *sysLocHdls);

TIME_STAMP GetLastCachedEvEndTime(const SERVICE_REF *service_ref);

TIME_STAMP GetFirstCachedEvStartTime(const SERVICE_REF *service_ref);

BOOLEAN GridEvBoundaryCheck(EV_START_AND_END_TIME_STAMP *req_time,
                            NDS_TIME *ev_start_time,
                            ULONG ev_duration);

void PostPayloadToCAL(CMDC_API_Notify_Response_t *response, ULONG event);

/****************************************************************************
*
*  Function Name : GetSystemStringByteLength
*  Description   : Gets byte length of system string
*  Parameters    : [In] SYSTEMSTRING_Handle handle
*  Returns       : ULONG byte length
*
*****************************************************************************/
ULONG GetSystemStringByteLength(SYSTEMSTRING_Handle handle);

/****************************************************************************
*
*  Function Name : CAL_CmdcRegionInfoResponseCb
*  Description   : Callback function for region information request to CMDCv2,
*                  called in cmdc context
*  Params        : [IN] CMDC_API_Notify_Response_t *response
*  Returns       : none
*
*****************************************************************************/
void CAL_CmdcRegionInfoResponseCb(CMDC_API_Notify_Response_t *response);

/****************************************************************************
*
*  Function Name : ActionRegionInfoResponse
*  Description   : Collect response from cmdc for region information request
*                  then parse it.
*  Parameters    : [In] void *payload
*  Returns       : none
*
*****************************************************************************/
void ActionRegionInfoResponse(void *payload);

/****************************************************************************
*
*  Function Name : ActionRegionInfoRequest
*  Description   : Cal handler for passing region info request to CMDC
*  Parameters    : [In] void *payload
*  Returns       : none
*
*****************************************************************************/
void ActionRegionInfoRequest(void *payload);

/****************************************************************************
*
*  Function Name : InitLinkageServiceList
*  Description   : Initialize g_linkage_service_list
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void InitLinkageServiceList(void);

/****************************************************************************
*
*  Function Name : Cal_RegionInfoRequest
*  Description   : Requesting region information from CMDC
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void Cal_RegionInfoRequest(void);

void PostPayloadToCAL(CMDC_API_Notify_Response_t *response, ULONG event);

void ResetEventListTimerId(void);

/******************************************************************************
 *
 *  Function Name : GetLastAcquiredServIndex
 *  Description   : Gets Last Acquired Service Index
 *
 *  Returns       : index USHORT
 *
 ******************************************************************************/
USHORT GetPresentServIndex(CAL_SESSION *cal_session);

/******************************************************************************
 *
 *  Function Name : RepeatServiceListRequest
 *  Description   : Repeats the service list Request
 *
 *  Returns       : void
 *
 ******************************************************************************/
STATUS RepeatServiceListRequest(CAL_CMDC_RESPONSE_OBJECT * current_response,CAL_SESSION *cal_session);

/******************************************************************************
 *
 *  Function Name : SetLastAcquiredServIndex
 *  Description   : Sets Last Acquired Service Index
 *
 *  Returns       : void
 *
 ******************************************************************************/
void SetPresentServIndex(USHORT indx, CAL_SESSION *cal_session);

/******************************************************************************
 *
 *  Function Name : DestroyServiceLocator
 *  Description   : Destroys the service locator
 *
 *  Returns       : void
 *
 ******************************************************************************/
/*ULive01466857*/
void DestroyServiceLocator(CAL_SESSION *cal_session);
void HandleInbandAcquisitionFailure(CAL_EIT_STATUS eit_status);
void HandleRecoverableInbandAcquisitionFailure(CAL_EIT_STATUS eit_status);
void UpdateFailureStatus(ULONG service_index, CAL_EIT_STATUS eit_status);
BOOLEAN IsEitscScheduleInProgress(ULONG service_index);

/* ULive01721935 */
/*******************************************************************************
 *
 *  Function Name : IsServiceListAcquisitionInProgress
 *  Description   : This function returns cal_session corresponding to a service list
 *                        if there is an ongoing service list request
 *
 *  Parameters    :     Input-  None
 *
 *  Changes       : In case there is an ongoing service list request , return corresponding cal_session
 *  Returns       : CAL_SESSION * corresponding to ongoing service list request, if any
 *
 ******************************************************************************/
CAL_SESSION *IsServiceListAcquisitionInProgress(CAL_SESSION *cal_session,
                                                CAL_REQ_TYPE cal_request_type);

void UpdateServiceListData(void);
USHORT GetServListCountActualArray(void);
USHORT GetServListCountUpdateArray(void);
SERVICE_LIST *GetServListByRefActualArray(USHORT serv_indx);
SERVICE_LIST *GetServListByRefUpdateArray(USHORT serv_indx);
void ClearUpdateArrayEntries(void);

void ClearCalInfoReq(CAL_INFO_REQ *cal_info_req);

#ifdef CORE_CMDC_DBG
void PrintActualUpdateArrayEntries(void);
#endif
#ifdef ENABLE_DRM_ABR
/******************************************************************************
 *
 *  Function Name : CAL_GetCMDCServiceIDFromServiceRef
 *  Description   : Gets cmdc service id from service ref
 *
 *  Returns       : status
 *
 ******************************************************************************/
STATUS CAL_GetCMDCServiceIDFromServiceRef(const SERVICE_REF *service_ref, UBYTE* cmdc_service_id, ULONG* size);
#endif /* ENABLE_DRM_ABR */

void ActionCmdcInitTotRequest(void *payload);

void ActionCmdcTotRequest(void *payload);

void ActionCmdcTotReqTimeout(void *payload);

void ActionCmdcTotResponse(void *payload);

/*ULive01750017*/
/****************************************************************************
*
*  Function Name : HandleTdtAvailableNotification
*  Description   : TDT is now available now eitsc request can be sent to CMDC
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HandleTdtAvailableNotification(void);

/****************************************************************************
*
*  Function Name : HandleEitscFinishSchedultOrderNotification
*  Description   : Eitsc service registration is done, now start requesting
*                  EITSC from cmdc, if all other required events are occurred
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void HandleEitscFinishSchedultOrderNotification(void);

/****************************************************************************
*
*  Function Name : HandleIpAddressAcquiredNotification
*  Description   : Handle ip address acquired notification, service list can
*                  be requested from cmdc. This has to be executed from CAL task
*                  context only
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void HandleIpAddressAcquiredNotification(void);

/****************************************************************************
*
*  Function Name : HandleCarrierLostNotification
*  Description   : Handle carrier lost notification
*                  This has to be executed from CAL task context only
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void HandleCarrierLostNotification(void);

/****************************************************************************
*
*  Function Name : HandleSacStatusNotification
*  Description   : If SAC is established service list can be requested with CMDC.
*                  This has to be executed in cal task context only.
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void HandleSacStatusUpdatedNotification(void);

/****************************************************************************
*
*  Function Name : HandleCmdcServerAddressSetNotification
*  Description   : Cmdc server ip address set, service list can be rerquested
*                  from cmdc now.
*  Parameters    : none
*  Returns       : none
*  Comments      : This function has to be executed from cal task context only
*
*****************************************************************************/
void HandleCmdcServerAddressSetNotification(void);
/****************************************************************************
*
*  Function Name : Cal_RegionCodeInitialized
*  Description   : To notify cal if REGIUON Code is initialised
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void Cal_RegionCodeInitialized(void);
/****************************************************************************
*
*  Function Name : HandleBouquetIdRegisteredNotification
*  Description   : Bouquet id is registered, service list can be requested
*                  from cmdc now.
*  Parameters    : none
*  Returns       : none
*  comment       : This function has to be executed from cal task context only
*
*****************************************************************************/
void HandleBouquetIdRegisteredNotification(void);
/****************************************************************************
*
*  Function Name : HandleRegionCodeInitialized
*  Description   : Region code is initialized, tot can be requested from CMDC now.
*  Parameters    : none
*  Returns       : none
*  Comments      : This function has to be executed in cal context only
*****************************************************************************/
void HandleRegionCodeInitialized(void);
/****************************************************************************
*
*  Function Name : HandleSntpcInitializedNotification
*  Description   : Sntpc is initialized, tot can be requested from CMDC now.
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void HandleSntpcInitializedNotification(void);

/****************************************************************************
*
*  Function Name : ActionSntpStopped
*  Description   : Since Sntp is stopped reset cal tot data.
*  Parameters    : none
*  Returns       : none
*  Comments      : This function has to be executed in cal context only
*****************************************************************************/
void HandleSntpcStoppedNotification(void);

/****************************************************************************
*
*  Function Name : Cal_TdtAcquired
*  Description   : Update handler for tot req, if sntpc is already up, issue
*                  tot request
*  Parameters    : none
*  Returns       : none
*  Comments      : This function should be executed in cal context only
*****************************************************************************/
void TriggerTotReq(void);

/****************************************************************************
*
*  Function Name : ActionSetServiceListTimer
*  Description   : Set service list timer
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void ActionSetServiceListTimer(void *payload);

/******************************************************************************
 *
 *  Function Name : CAL_HandleServiceAcqTimedOut
 *  Description   : Handles service list acquisition from cmdc timeout
 *
 *  Params        : none
 *  Changes       : none
 *  Returns       : STATUS
 *
 ******************************************************************************/
void ActionServiceListTimedOut(void *payload);

/****************************************************************************
*
*  Function Name : ActionServiceListUpdate
*  Description   : Service list needs to be updated
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void ActionServiceListUpdate(void *payload);

/******************************************************************************
 *
 *  Function Name : ActionHandleIpStatusNotification
 *  Description   : Handles ip status notification from net-utils
 *
 *  Params        : payload
 *  Changes       : none
 *  Returns       : void
 *
 ******************************************************************************/
void ActionHandleIpStatusNotification(void *payload);

/******************************************************************************
*
*  Function Name : UpdateCmdcSiEventlist
*  Description   : Start updating cached event list
*
*  Params        : void *payload
*
*  Returns       : none
*
******************************************************************************/
void ActionCmdcInbandUpdateTimer(void *payload);

/****************************************************************************
*
*  Function Name : ActionCmdcInbandClearTimer
*  Description   : Clear Event List Timer
*  Parameters    : void *payload
*  Returns       : none
*
*****************************************************************************/
void ActionCmdcInbandClearTimer(void *payload);

/****************************************************************************
*
*  Function Name : Cal_ClearEventListTimer
*  Description   : Clear Event List Timer
*  Parameters    : none
*  Returns       : none
*
*****************************************************************************/
void Cal_ClearEventListTimer(void);

/****************************************************************************
*
*  Function Name : HandleServiceListAcquiredNotification
*  Description   : Service list is acquired, now eitsc request can be sent to CMDC
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HandleServiceListAcquiredNotification(void);

/****************************************************************************
*
*  Function Name : HandleLanguageChangeNotification
*  Description   : Language has been changed hence re acquire the service list
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HandleLanguageChangeNotification(void);

/****************************************************************************
*
*  Function Name : HandleServiceListAcquiredNotification
*  Description   : Service list is acquired, now eitsc request can be sent to CMDC
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
void HandleServiceListAcquiredNotification(void);

/* ULive01721935 */
/****************************************************************************
*
*  Function Name:  CancelServiceListInProgress
*  Description   : Cancel ongoing service list request, session details held in
*                  IN parameter cal_session_serv_list
*  Parameters    : IN : CAL_SESSION *cal_session_serv_list
*  Returns       : void
*  Changes : global cal_session
*****************************************************************************/
void CancelServiceListReqInProgress(CAL_SESSION *cal_session_serv_list);

/****************************************************************************
*
*  Function Name:  RequestServiceList
*  Description   :Triggers Service List Request
*  Parameters    : CAL_SESSION *cal_session
*  Returns       : void
*
*****************************************************************************/
void RequestServiceList(CAL_SESSION *cal_session);

/****************************************************************************
*
*  Function Name : IsServiceRefValid
*  Description   : Check if service reference is valid
*  Parameters    : SERVICE REF
*  Returns       : boolean
*
*****************************************************************************/

BOOLEAN IsServiceRefValid(const SERVICE_REF *service_ref);

UBYTE Cal_SystemStringToHex(SYSTEMSTRING_Handle handle);
#endif /* __CAL__ */


