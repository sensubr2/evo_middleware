/*****************************************************************************
*  Copyright (c) 2000 - 2001 : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Object Filing System
*  Task/Module Name    :    OFS
*  File Name           :    OFSEVENT.H
*  Author              :    A.Boden
*  Originated          :
*
*  Description         :    The OFS event header file
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.18  $$Author:   umeshns  $$Date:   Apr 21 2007 21:10:08  $
*
******************************************************************************/

#ifndef OFS_EVENT_HEADER_INC
#define OFS_EVENT_HEADER_INC


/**********
 * events *
 **********/

/*Events sent from DSMCC & HTTP -> OFS*/

#define OFS_EVENT_BASE                      (0x000C0000UL)

#define OFS_EV_DSMCC_START_URL              (OFS_EVENT_BASE + 1)
#define OFS_EV_DSMCC_OBJECT_ACQUIRED        (OFS_EVENT_BASE + 2)
#define OFS_EV_DSMCC_OBJECT_NOT_ACQUIRED    (OFS_EVENT_BASE + 3)
#define OFS_EV_TRG_ATVEF_TRIGGER            (OFS_EVENT_BASE + 4)
#define OFS_EV_DSMCC_CAROUSEL_DISABLED      (OFS_EVENT_BASE + 5)
#define OFS_EV_DSMCC_CAROUSEL_UPDATED       (OFS_EVENT_BASE + 6)
#define OFS_EV_SERVICE_FOUND                (OFS_EVENT_BASE + 7)  /*Temp only*/
#define OFS_EV_OPEN_OBJECT                  (OFS_EVENT_BASE + 9)
#define OFS_EV_CLOSE_OBJECT                 (OFS_EVENT_BASE + 10)

#define OFS_EV_CONFIG_RETURN_PATH           (OFS_EVENT_BASE + 11)
#define OFS_EV_MAKE_CONNECTION              (OFS_EVENT_BASE + 12)
#define OFS_EV_CLOSE_CONNECTION             (OFS_EVENT_BASE + 13)
#define OFS_EV_POST_OBJECT                  (OFS_EVENT_BASE + 14)
#define OFS_EV_HTTP_RESULT                  (OFS_EVENT_BASE + 15)
#define OFS_EV_HTTP_READ_STATUS             (OFS_EVENT_BASE + 16)
#define OFS_EV_HTTP_COMM_LINK_STATUS        (OFS_EVENT_BASE + 17)
#define OFS_EV_HTTP_RTNPATH_CONFIG_STATUS   (OFS_EVENT_BASE + 18)
#define OFS_EV_HTTP_SERVER_CONFIG_STATUS    (OFS_EVENT_BASE + 19)
#define OFS_EV_SYNC_RETURN                  (OFS_EVENT_BASE + 20)
#define OFS_API_EV_CONFIG_RETURN_PATH       (OFS_EVENT_BASE + 21)
#define OFS_API_EV_CONFIG_PROXY_SERVER      (OFS_EVENT_BASE + 22)
#define OFS_API_EV_CONFIG_USER_AGENT        (OFS_EVENT_BASE + 23)
#define OFS_API_EV_MAKE_CONNECTION          (OFS_EVENT_BASE + 24)
#define OFS_API_EV_CLOSE_CONNECTION         (OFS_EVENT_BASE + 25)
#define OFS_API_EV_POST_DATA                (OFS_EVENT_BASE + 26)
#define OFS_API_EV_SET_REMOTE_LOGIN_DETAILS (OFS_EVENT_BASE + 27)
#define OFS_API_EV_SET_REMOTE_PHONE_NUMBER  (OFS_EVENT_BASE + 28)


/* added to enable CQ9452 - Simple dial up API's  - also a partial checkin of Paul D's multi-client code*/

/* not required
#define OFS_EV_HTTP_USER_AGENT_STATUS     (OFS_EVENT_BASE + 17)
*/

#define OFS_EV_ADD_MONITOR_OBJ              (OFS_EVENT_BASE + 29) /* return event = OFS_EV_RETURN_ADD_MONITOR_OBJ_COMPLETE */
#define OFS_EV_REMOVE_MONITOR_OBJ           (OFS_EVENT_BASE + 30)
#define OFS_EV_PURGE_CACHE                  (OFS_EVENT_BASE + 31)
    
#define OFS_EV_SET_OBJECT_PROPERTY          (OFS_EVENT_BASE + 32)
#define OFS_EV_GET_OBJECT_PROPERTY          (OFS_EVENT_BASE + 33)
#define OFS_EV_SET_CLIENT_PROPERTY          (OFS_EVENT_BASE + 34)

#define OFS_EV_MAKE_CONNECTION_EX           (OFS_EVENT_BASE + 35)
#define OFS_EV_IF_ACCESS_STATUS             (OFS_EVENT_BASE + 36)
#define OFS_API_EV_MAKE_CONNECTION_EX       (OFS_EVENT_BASE + 37)

#define OFS_EV_READ_OBJECT                  (OFS_EVENT_BASE + 38)
#define OFS_EV_WRITE_OBJECT                 (OFS_EVENT_BASE + 39)

#define OFS_EV_CACHE_CLEAR                  (OFS_EVENT_BASE + 40)

#define OFS_EV_OPEN_OBJECT_SYNC             (OFS_EVENT_BASE + 41)

#define OFS_EV_DSMCC_SRG_ACQUIRED           (OFS_EVENT_BASE + 42)

/* Refer CR 898856 */
#define OFS_EV_REGISTER_CLIENT              (OFS_EVENT_BASE + 43)
#define OFS_EV_REGISTER_NETWORK_STATUS      (OFS_EVENT_BASE + 44)
#define OFS_EV_GET_NETWORK_STATUS           (OFS_EVENT_BASE + 45)

#define OFS_EV_SET_OBJECT_PROPERTY_ASYNC    (OFS_EVENT_BASE + 46)

#define OFS_EV_CHECK_OFS_OBJ_STATUS_SYNC    (OFS_EVENT_BASE + 47)

#define OFS_OPEN_MODE_LENGTH                (2)

/************
 * payloads *
 ************/

/* Payload associated with srg acquisition */
typedef struct ofs_pl_dsmcc_srg_acquired
{
  ULONG carousel_id;
  UBYTE component_tag;
}OFS_PL_DSMCC_SRG_ACQUIRED;

/*Payloads for DSMCC & HTTP generic events -> OFS*/
typedef enum {EV_QUEUE, FN_CALLBACK} SEND_EVENT_TYPE;

typedef union ofs_client
{
    OS_EVENT *client_ev_queue;
    OFSFNCLBK client_callback_fn;
} OFS_CLIENT;

typedef struct ofs_send_client_event
{
    OFS_CLIENT      send_event;
    SEND_EVENT_TYPE send_event_type;
} OFS_SEND_CLIENT_EVENT;

/*Payload associated with OFS_EV_OPEN_OBJECT */
typedef struct ofs_pl_open_object
{
  UBYTE                 *object_name;   /* points to dynamic buffer */
  OFS_SEND_CLIENT_EVENT client;         /* for FILE and DSMCC schemes client event queue to post response on */
                                        /* for HTTPC scheme client OFSFNCLBK function pointer to callback to */
  OBJ_TAG               object_tag;
  UBYTE                 open_mode[OFS_OPEN_MODE_LENGTH];    /* "r" or "w" */
  ULONG                 object_size;                        /* valid for open_mode "w" only */
  OFS_VALIDATION_MODEL  model;
} OFS_PL_OPEN_OBJECT;

/*Payload associated with OFS_EV_OPEN_OBJECT_SYNC */
typedef struct ofs_pl_open_object_sync
{
  UBYTE     *object_name;     /* points to dynamic buffer */
  OBJ_TAG   object_tag;
  UBYTE     open_mode[OFS_OPEN_MODE_LENGTH];
  ULONG     *object_size;
  UBYTE     **file_base;
} OFS_PL_OPEN_OBJECT_SYNC;


/*Payload associated with OFS_EV_CLOSE_OBJECT */
typedef struct ofs_pl_close_object
{
  OBJ_TAG object_tag;
} OFS_PL_CLOSE_OBJECT;

typedef struct ofs_pl_http_suspend_object
{
  OBJ_TAG object_tag;
} OFS_PL_HTTP_SUSPEND_OBJECT;
/*Payload associated with OFS_EV_READ_OBJECT */
typedef struct ofs_pl_read_object
{
  OBJ_TAG   object_tag;
  UBYTE     *buffer;
  ULONG     length;
} OFS_PL_READ_OBJECT;

/*Payload associated with OFS_EV_WRITE_OBJECT */
typedef struct ofs_pl_write_object
{
  OBJ_TAG   object_tag;
  UBYTE     *buffer;
  ULONG     length;
} OFS_PL_WRITE_OBJECT;


/*Payload associated with OFS_EV_POST_OBJECT */
typedef struct ofs_pl_post_object
{
  OFS_SEND_CLIENT_EVENT send_event; /* client event queue to post response on */
  MEMORY_TAG            object_name_tag;
  OBJ_TAG               object_tag;
  ULONG                 data_size;
  MEMORY_TAG            data_tag;        /* data to be posted */
} OFS_PL_POST_OBJECT;

/* Monitored object structures */
/* payload for OFS_EV_ADD_MONITOR_OBJ */
typedef struct ofs_pl_add_monitor_obj
{
  TAG       *tag;
  UBYTE     *object_name;
  OS_EVENT  *client_ev_queue;
}OFS_PL_ADD_MONITOR_OBJ;

/* return payload for OFS_EV_ADD_MONITOR_OBJ */
typedef struct  ofs_pl_return_add_monitor_obj_complete
{
  STATUS status;
}OFS_PL_RETURN_ADD_MONITOR_OBJ_COMPLETE;

typedef struct ofs_pl_remove_monitor_obj
{
  TAG tag;
}OFS_PL_REMOVE_MONITOR_OBJ;

typedef struct ofs_pl_config_return_path
{
    IP_NETWK_IFACE  *if_config;
    OFSFNCLBK       OFSSendClientEvent;
} OFS_PL_CONFIG_RETURN_PATH;

typedef struct ofs_pl_api_post_data
{
    const UBYTE     *object_name;
    ULONG           post_data_size;
    const UBYTE     *post_data;
    OBJ_TAG         *object_tag;
} OFS_PL_API_POST_DATA;

/* added to enable CQ9452 - Simple dial up API's  - also a partial checkin of Paul D's multi-client code*/
typedef struct ofs_pl_set_remote_login_details
{
    UBYTE       *user_name;
    UBYTE       *password;
} OFS_PL_SET_REMOTE_LOGIN_DETAILS;

/* added to enable CQ9452 - Simple dial up API's  - also a partial checkin of Paul D's multi-client code*/
typedef struct ofs_pl_set_remote_phone_number
{
    UBYTE *phone_number;
} OFS_PL_SET_REMOTE_PHONE_NUMBER;

/* added to enable CQ9452 - Simple dial up API's */
typedef struct ofs_pl_sync_handle
{
    STATUS status;
    /*TAG handle;*/
} OFS_PL_SYNC_RETURN;

typedef struct ofs_pl_purge_cache
{
    ULONG size_to_free;
}OFS_PL_PURGE_CACHE;

typedef struct ofs_pl_object_property
{
    OBJ_TAG             object_tag;
    OFS_OBJ_PROPERTY    *obj_property;
} OFS_PL_OBJECT_PROPERTY;

typedef struct ofs_pl_client_property
{
    OFS_CLIENT_PROPERTY *client_property;
    OFSFNCLBK           SendClientEv;
} OFS_PL_CLIENT_PROPERTY;

typedef struct ofs_pl_make_connection_ex
{
    IP_IF_TYPE      if_type;
    OFSFNCLBK       OFSSendClientEvent;

}OFS_PL_MAKE_CONNECTION_EX;

typedef struct ofs_pl_establish_connection_ex
{
    IP_IF_TYPE      if_type;

}OFS_PL_ESTABLISH_CONNECTION_EX;

typedef struct ofs_pl_if_access_status
{
    IP_IF_TYPE      if_type;
    OFSFNCLBK       OFSSendClientEvent;

}OFS_PL_IF_ACCESS_STATUS;

typedef struct ofs_pl_cache_clear
{
    OBJECT_SOURCE   object_source;
    OFSFNCLBK       OFSSendClientEvent;
}OFS_PL_CACHE_CLEAR;

/* Refer CR 898856 */
typedef struct ofs_pl_client_id
{ 
    OFSFNCLBK       OFSSendClientEvent;
}OFS_PL_CLIENT_ID;

typedef struct ofs_pl_netwk_client_id
{    
    OFSFNCLBK       OFSSendClientEvent; 
    IP_IF_TYPE      if_type;   
}OFS_PL_NETWK_CLIENT_ID;

typedef struct ofs_pl_obj_file_name
{
    UBYTE *filename;
}OFS_PL_OBJ_FILE_NAME;

typedef struct ofs_pl_sync_obj_status
{
    BOOLEAN obj_status;
}OFS_PL_SYNC_OBJ_STATUS;


#ifdef HTTPC_USED
STATUS OFSGetReturnPathStatus(OFSFNCLBK client_id, OPER_STATUS *ip_if_status);
#endif /* HTTPC_USED */

#endif  /* OFS_EVENT_HEADER_INC */

