



#ifndef HTTP_EVENT_HEADER_INC
#define HTTP_EVENT_HEADER_INC


#define MAX_DOMAIN_NAME_LEN  (255)  /* including null-termination */
/* CQ784007-Enhancement for HTTP redirection support. */
/* Maximum number of redirects handled */
#define HTTP_MAX_REDIRECTS          (5)
#define HTTP_INVALID_REDIRECTS      (0)


/* HTTP event definitions */

#include "httpcevent_definitions.h"
//#include "http_resp_export.h"
/*CQ1000971*/
#define  HTTP_RESP_STATUS_400         (400)
#define  HTTP_RESP_STATUS_600         (600)

/*CQ1137193*/
#ifndef HTTP_MAX_100_CONTINUE_RESP_COUNT
#define HTTP_MAX_100_CONTINUE_RESP_COUNT (5)
#endif


#ifndef __HAVE_HTTP_TIME_STAMP
#define __HAVE_HTTP_TIME_STAMP
typedef ULONG HTTP_TIME_STAMP;
#endif /*__HAVE_HTTP_TIME_STAMP*/

typedef void (*HTTPFNCLBK)(ULONG event, void *payload, UBYTE payload_size);

typedef enum
{
  ACTIVATE_READ = 0,
  ABANDON_READ
}HTTP_READ_ACTION;

typedef ULONG HTTP_OBJECT_TIMESTAMP  ;


typedef enum _http_header_type
{
    HTTP_HEADER_TYPE_ENTRY_CLIENT_PROP = 1,
    HTTP_HEADER_TYPE_ENTRY_STD_HTTP = 2,
    HTTP_HEADER_TYPE_FULL = 4
}HTTP_HEADER_TYPE;

/* CQ 982743 - HTTP prioritization required for Streaming and Background data */
typedef enum _tag_http_priority
{
    HTTP_PRIORITY_LOW = 0,
    HTTP_PRIORITY_MEDIUM = 1,
    HTTP_PRIORITY_HIGH = 2
}HTTP_DOWNLOAD_PRIORITY;


typedef struct http_extra_params
{
  BOOLEAN                       client_provides_memory;
  BOOLEAN                       http_response_hdr_req;
  ULONG                         obj_acquisition_timeout;
  USHORT                        http_acq_priority;
  HTTP_HEADER_TYPE              header_type_bitmask;
  MEMORY_TAG                    http_std_or_full_hdr_tag;
  ULONG                         http_std_or_full_hdr_size;
  MEMORY_TAG                    http_client_proprietary_hdr_tag;
  ULONG                         http_client_proprietary_hdr_size;
  BOOLEAN                       enable_sgw_processing;
  BOOLEAN                       http_last_chunk_required ; 
  OFS_HTTP_VALIDATION_MODEL     validation_obj;
  OFS_HTTP_REDIRECTION_PROPERTY redirection_prop;   
  HTTP_DOWNLOAD_PRIORITY        http_download_priority; 
  BOOLEAN                       http_error_resp_required;  
  BOOLEAN                       http_is_streaming_data;    
  #ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
  OFS_HTTP_INTERFACE_PREFERENCE http_interface_preference;
  #endif
}HTTP_EXTRA_PARAMS;

typedef struct http_request
{
  HTTPFNCLBK                    client_id;
  ULONG                         req_type;         /* hold an HTTP_EV..... */
  OBJ_TAG                       object_tag;
  HTTP_OBJECT_TIMESTAMP         last_modified;
  MEMORY_TAG                    relativeuUli_tag; /* net path and object's absolute path
                                                                                    (eg. //www.w3.org/protocol/rfc2068
                                                                                    where www.w3.org is the net path and
                                                                                    /protocol/rfc2068 is the absolute path) */
  ULONG                         incData_size;     /* zero if no attached data */
  MEMORY_TAG                    incData_tag;      /* NULL if no attached data */
  BOOLEAN                       security_scheme;  /* true for HTTPS scheme, false for HTTP scheme */
  HTTP_EXTRA_PARAMS             xtra_params;
}HTTP_REQUEST;

/* HTTP request link list */
typedef struct pending_req_entry
{
  HTTP_REQUEST *p_req;
  MEMORY_TAG   req_tag;
  struct pending_req_entry *next;

}PENDING_REQ_ENTRY;


/* Event Payload Definitions
   =========================

   Events sent OFS ==> HTTPC
   -------------------------
*/


/* net path */
typedef struct _net_loc
{
  UBYTE host_id[MAX_DOMAIN_NAME_LEN]; /* server identity - either in form of domain name or ip address */
  USHORT port;                        /* connecting port */
  USHORT secure_port;                 /* connecting secure http port */
}NET_LOC;


/* server details */
typedef struct _server_info
{
  NET_LOC host;               /* destination host */
  UBYTE server_type;          /* proxy or others */
}SERVER_INFO;

typedef struct _http_connection
{
    HTTPFNCLBK  http_client_id;
    SERVER_INFO server_info; /* PROXY SERVER information */
    MEMORY_TAG  user_agent_tag; /* User Agent Tag used in HTTP request */
#ifdef HTTP_SGW_USED
    MEMORY_TAG server_cookie_tag;
#endif
}HTTP_CONNECTION;

typedef struct
{
  OBJ_TAG          object_tag;
  UBYTE            *ptr_object;
  ULONG            object_size;
  HTTP_READ_ACTION action_status;
} HTTP_PL_READ_OBJECT;


typedef struct
{
  MEMORY_TAG ifaceCfg_tag;
  HTTPFNCLBK client_id;
} HTTP_PL_RETURN_PATH_CONFIGURATION;


typedef struct
{
    HTTPFNCLBK client_id;
    SERVER_INFO *server_info;
	MEMORY_TAG servCfg_tag;
}HTTP_PL_SERVER_CONFIGURATION;


typedef struct
{
    HTTP_CONNECTION *htt_conn_entry;
	MEMORY_TAG userAgent_tag;
}HTTP_PL_USER_AGENT_CONFIG;

typedef struct
{
    HTTPFNCLBK client_id;
    IP_IF_TYPE if_type;
}HTTP_PL_OPEN_COMM_LINK;

typedef struct
{
    HTTPFNCLBK client_id;
}HTTP_PL_CLOSE_COMM_LINK;

/* this is required when OSQEasyPostSync() is used */
typedef struct
{
  STATUS status;
}HTTP_PL_SYNC_RETURN;

typedef struct
{
  OBJ_TAG          object_tag;
} HTTP_PL_ABORT_OBJECT;

typedef struct
{
	OBJ_TAG object_tag;
}HTTP_PL_SUSPEND_OBJECT;
typedef struct
{
  LONG          socket_desc;
  ULONG         flags;
} HTTP_PL_SOCKET_DATA_ARRIVED;

/*
   Events sent HTTPC ==> OFS
   -------------------------
*/

typedef enum
{
  HTT_RESPONSE_RECVD_WITH_PAYLOAD = 0,
  HTT_RESPONSE_RECVD_WITH_OUT_PAYLOAD,
  HTT_ACCEPTED_FOR_PROCESSING,
  HTT_NEW_RESOURCE_CREATED,
  HTT_RESOURCE_MOVED,
  HTT_RESOURCE_REDIRECTED,
  HTT_RESOURCE_NOT_MODIFIED,  /* valid only for GET method */
  HTT_BAD_REQUEST,
  HTT_ACCESS_FORBIDDEN,
  HTT_CONTENT_GONE,
  HTT_CONTENT_NOT_FOUND,
  HTT_SERVER_ERROR,
  HTT_UNSPECIFIED_ERROR,
  HTT_IP_NETWORK_DOWN,
  HTT_SOCKET_CONNECTION_ERROR,
  HTT_DATA_CORRUPTION,
  BAD_REQUEST,
  HTT_NO_INTERNAL_RESOURCE,
  HTT_UNAUTHORISED_ACCESS,
  HTT_DNS_NAME_RESOLVE_ERROR,
  HTT_REQUESTED_RANGE_NOT_SUPPORTED,
  HTT_REQ_ABORTED_BY_CLIENT
} HTT_RESULT;

typedef enum
{
  READ_COMPLETED = 0,
  READ_FAILED,
  READ_ABORTED_BY_CLIENT,
  READ_ERROR_RESPONSE_COMPLETED /* CQ 1000971 - HTTP error status response handling in core HTTP client */
} HTTP_READ_STATUS;

/* Payload associated with OFS_EV_HTTP_RESULT */
typedef struct ofs_pl_http_result
{
  OBJ_TAG         object_tag;
  HTT_RESULT      http_result;
  ULONG           object_size;      /* valid for HTT_REQ_DONE_WITH_REPLY */
  MEMORY_TAG      hdr_tag;          /* Assign Memory,copy header data and give it to OFS
                                       CQ867808:HTTP response is corrupted */
  ULONG           hdr_size;         /* size of http response header data */
  HTTP_TIME_STAMP      last_modified;    /* valid for HTT_REQ_DONE_WITH_REPLY */
  MEMORY_TAG      new_url;          /* valid for HTT_RESOURCE_MOVED */
  BOOLEAN         security_scheme;  /* true for HTTPS scheme, false for HTTP scheme */
  MEMORY_TAG      object_type_tag;  /* buffer to hold http mime type response */
  HTTP_TIME_STAMP      cache_lifetime;   /* time till which cached object is fresh */
} OFS_PL_HTTP_RESULT;

/* Payload associated with OFS_EV_HTTP_READ_STATUS */
typedef struct ofs_ev_http_read_status
{
  OBJ_TAG          object_tag;    /* object tag */
  UBYTE            *ptr_object;   /* memory address for this object */
  ULONG            object_size;   /* size of object acquired */
  HTTP_READ_STATUS rpt_status;    /* status report */
  BOOLEAN         security_scheme;  /* true for HTTPS scheme, false for HTTP scheme */
  ULONG           http_resp_status_code; /* CQ 1000971 - HTTP error status response handling in core HTTP client */
} OFS_PL_HTTP_READ_STATUS;

/* Payload associated with OFS_EV_HTTP_COMM_LINK_STATUS */
typedef struct ofs_pl_http_comm_link_status
{
    IP_IF_TYPE  ip_iface;
    HTTPFNCLBK client_id;
    enum {
        COMM_LINK_MODEM_NOT_CONNECTED = MODEM_NOT_CONNECTED,
        COMM_LINK_MODEM_IS_CONNECTED = MODEM_IS_CONNECTED, /* NB. MODEM_CONNECTED is an RTIP define */
        COMM_LINK_MODEM_ERROR = MODEM_ERROR,
        MODEM_CONNECT_ERROR /* new def unique to this enum */,
        MODEM_DISCONNECT_ERROR /* new def unique to this enum */
    } modem_status;
   #ifdef IOFS_NEW_INTERFACE  /* if verifier is not using new iOFS interface */
    UBYTE fault;
    UBYTE error_code;
    USHORT reserved;
   #endif
} OFS_PL_HTTP_COMM_LINK_STATUS;

/* Payload associated with OFS_EV_HTTP_RTNPATH_CONFIG_STATUS */
typedef struct ofs_pl_http_rtnpath_config_status
{
  HTTPFNCLBK client_id;
  RTNPATH_CONFIG_STATUS rtnpath_status;
} OFS_PL_HTTP_RTNPATH_CONFIG_STATUS;

/* Payload associated with OFS_EV_HTTP_SERVER_CONFIG_STATUS */
typedef struct ofs_pl_http_server_config_status
{
  HTTPFNCLBK client_id;
  SERVER_CONFIG_STATUS server_status;
} OFS_PL_HTTP_SERVER_CONFIG_STATUS;


#endif /* HTTP_EVENT_HEADER_INC */

