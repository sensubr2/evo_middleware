/*****************************************************************************
*  Copyright (c) 2007  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Application manager IP public interface
*  Task/Module Name    :  Application manager for IP
*  File Name           :  appip.h
*  Author              :  SHIV KEDIA
*
*  Description         :  IP Package Interface for application manager.
*
******************************************************************************
*
*
******************************************************************************/
#ifndef _APPIP_H_
#define _APPIP_H_

/* Operation identifiers (grouped according to type of operation) */
#define APPMGR_CB_IP_GET_DIAGNOSTICS                    (0x00013001)
#define APPMGR_CB_IP_OCT_EVENT_HANDLER                  (0x00013002)
#define APPMGR_CB_OIG_SEND_REQUEST                      (0x00013003)
#define APPMGR_CB_OIG_EVENT_HANDLER                     (0x00013004)
#define APPMGR_CB_OIG_GET_RESPONSE_DATA                 (0x00013005)
#define APPMGR_CB_OIG_CANCEL_REQUEST                    (0x00013006)
#define APPMGR_CB_GET_SERVER_INFO_LIST                  (0x00013007)
#define APPMGR_CB_DESTORY_SERVER_INFO_LIST              (0x00013008)
#define APPMGR_CB_OIG_FREE_RESPONSE_DATA                (0x00013009)
#define APPMGR_CB_GET_PROVISION_INFO                    (0x0001300A)
#define APPMGR_CB_SERVER_STATUS_HANDLER                 (0x0001300B)
#define APPMGR_CB_DESTORY_IP_ADD_LIST                   (0x0001300C)
#define APPMGR_CB_IP_GET_INET_ADDRESS_LIST              (0x0001300D)
#define APPMGR_CB_IP_SET_DIAGNOSTICS_ERROR_INFO         (0x0001300E)
#define APPMGR_CB_GET_DIAG_ERROR_INFO_LIST              (0x0001300F)
#define APPMGR_CB_DESTORY_DIAG_ERROR_INFO_LIST          (0x00013010)
#define APPMGR_CB_GET_IP_CONNECTION_STATUS              (0x00013011)
#define APPMGR_CB_GET_MULTICAST_GROUP_ADDRESS           (0x00013012)
#define APPMGR_CB_SEND_PING_REQUEST                     (0x00013013)
#define APPMGR_CB_SEND_NAME_RESOLUTION_REQUEST          (0x00013014)
#define APPMGR_CB_PING_REQUEST_STATUS_HANDLER               (0x00013015)
#define APPMGR_CB_NAME_RESOLUTION_REQUEST_STATUS_HANDLER    (0x00013016)

/*Terminator opID*/
#define APPMGR_CB_IP_TERMINATOR                             (0x00000000)

typedef STATUS(*APPMGR_IP_CALLBACK_FN)(ULONG opId, void *data);




/*Constants used in IPPackage*/
#define OIG_ERROR_BUFFER_OVERFLOW 0x0F

/* The Maximum Request Query Size -
    ULive00609564 increased the size of macro from 256 to max size of an Ethernet packet */
#define MAX_REQUEST_STRING_SIZE            (1500)

#define LIST_TYPE_DNS                        0x00
#define LIST_TYPE_MULTICAST                  0x01
#define  LIST_TYPE_NMS                       0x02
#define LIST_TYPE_MULTICAST_SI               0x03
#define LIST_TYPE_MULTICAST_CA               0x04
#define LIST_TYPE_MULTICAST_SW_DLD           0x05
#define LIST_TYPE_INDEXED_STB_INET           0x06
#define LIST_TYPE_INDEXED_DNS                0x07
#define LIST_TYPE_INDEXED_DHCP               0x08



#define IPv4_ADDRESS_LENGTH   4
#define IPv6_ADDRESS_LENGTH   16

/* Appmanager structure for IPDiagnostics Information EWC Support*/
typedef struct _APPMGR_CB_IP_GET_DIAGNOSTICS_INFO_DATA
{
    DIAGNOSTIC_TYPE         diagInfoType;       /* IN - diagnostics type */
    NW_DEV_TYPE             nwDevType;          /* IN - Interface type */
    DIAGNOSTIC_PARAMETER    info;               /* OUT - diagnostics info */
} APPMGR_CB_IP_GET_DIAGNOSTICS_INFO_DATA;

/* Appmanager structure for IPDiagnostics Error code Information*/
typedef struct _APPMGR_CB_IP_GET_DIAGNOSTICS_ERROR_DATA
{
    DIAG_ERROR_TYPE     diag_error_type;      /* IN - Error group  type */
    DIAG_ERROR_INFO     error_info;           /* OUT - Error code/Error Time info */
} APPMGR_CB_IP_GET_DIAGNOSTICS_ERROR_DATA;

/* Structure to Create Inet Address List */
typedef struct _APPMGR_CB_IP_GET_INET_ADDERSS_LIST
{
    ULONG        list_size;
    USHORT       list_type;
    USHORT       net_interface_info ;
} APPMGR_CB_IP_GET_INET_ADDERSS_LIST;

/* Structure to Create Inet Address List EWC Support*/
typedef struct _APPMGR_CB_IP_GET_INET_ADDERSS_LIST_EX
{
    ULONG        list_size;
    USHORT       list_type;
    USHORT       net_interface_info ;
    NW_DEV_TYPE  nw_dev_type;
} APPMGR_CB_IP_GET_INET_ADDERSS_LIST_EX;

/* Appmanager structure for all IPPackage function registration and callback*/
typedef struct _APPMGR_IP_CALLBACK_ENTRY
{
    ULONG                       opId;
    APPMGR_IP_CALLBACK_FN       callback;
} APPMGR_IP_CALLBACK_ENTRY;

/* Appmanager structure for all server information getting from
   core through IPProvision information*/
typedef struct _OCT_SERVER_INFORMATION_LIST
{
    USHORT                  size;
    OCT_SERVER_INFORMATION_EX* oct_server_list_ex;
} OCT_SERVER_INFORMATION_LIST;

typedef struct  _SERVER_INFO_LIST
{
    BOOLEAN                     is_valid;
    UBYTE                       filter;
    OCT_SERVER_INFORMATION_LIST server_list;
} SERVER_INFO_LIST;

/*Appmanager structure to get ip provision info*/
typedef struct _APPMGR_CB_IP_GET_PROVISION_INFO_DATA
{
    PROV_INFO_TYPE          prov_info_filter;       /* IN - provision info type */
    PROVISION_INFORMATION   info;               /* OUT - Provision info */
    OCT_SERVER_INFORMATION_LIST   server_info;  /*IN_OUT*/
} APPMGR_CB_IP_GET_PROVISION_INFO_DATA;

/*Appmanager OIG server configuration structure*/
typedef struct _APPMGR_CB_OIG_SERVER_CONFIG_INFO
{
    UBYTE *url;
    OIG_PROTOCOL_TYPE protocol_type;
    union
    {
        OQTP_SERVER_CONFIG oqtp_config;
        TFTP_SERVER_CONFIG tftp_config;
    } server_info;

} APPMGR_CB_OIG_SERVER_CONFIG_INFO;

/*Appmanager OIG server Send IP request structure*/
typedef struct appmgr_cb_oig_send_request_info
{
    UBYTE requestQuery[MAX_REQUEST_STRING_SIZE];
    UBYTE* OIGResponseBuf;
    USHORT request_tag;
    APPMGR_CB_OIG_SERVER_CONFIG_INFO server_config;
    USHORT request_length;
} APPMGR_CB_OIG_SEND_REQUEST_INFO;

/*Error information List*/
/* Appmanager structure for all ip error info information getting from
   core through APIGetDiagErrorInfo information*/
typedef struct _DIAG_ERROR_INFO_LIST
{
    UBYTE            size; /* Size of List that need to create*/
    DIAG_ERROR_INFO* error_info_list;  /*OUT -diag error info*/
} DIAG_ERROR_INFO_LIST;

/*Get IP Diagnostics Error Info List data*/
typedef struct _APPMGR_CB_IP_GET_DIAG_ERROR_INFO
{
    DIAG_ERROR_TYPE       error_group_type;      /* IN - Error group  type */
    DIAG_ERROR_INFO_LIST   error_info;           /* IN_OUT*/
} APPMGR_CB_IP_GET_DIAG_ERROR_INFO;

/*Set IP Diagnostics Error Info List data*/
typedef struct _APPMGR_CB_IP_SET_DIAG_ERROR_INFO
{
    DIAG_ERROR_TYPE       error_group_type;       /* IN - Error group  type */
    DIAG_ERROR_INFO       diag_error_info;        /* IN - Error Info*/
} APPMGR_CB_IP_SET_DIAG_ERROR_INFO;

/*Get the IP connection Status*/
typedef struct _APPMGR_CB_IP_CONNECTION_STATUS
{
    ULONG ip_connection_status;
} APPMGR_CB_IP_CONNECTION_STATUS;

/*Get the Multicast Group Address */
typedef struct _APPMGR_CB_MULTICAST_GROUP_ADDRESS
{
    ULONG stream_type;
    ULONG connection_type;
    IPADDRESS_AND_PORT ip_address_and_port;
} APPMGR_CB_MULTICAST_GROUP_ADDRESS;

/*Ping request */
typedef struct _APPMGR_CB_PING_REQUEST
{
    UBYTE address[URL_SIZE];
    ULONG request_handle;
    USHORT timeout;
    USHORT max_retries;
    NW_DEV_TYPE network_device_type;
} APPMGR_CB_PING_REQUEST;

/*Name resolution request */
typedef struct _APPMGR_CB_NAME_RESOLUTION_REQUEST
{
    UBYTE name[URL_SIZE];
    ULONG request_type;
    ULONG look_in_cache;
    ULONG request_handle;
} APPMGR_CB_NAME_RESOLUTION_REQUEST;

/*type defination of PL_OIG_SERVER_REQUEST_STATUS structure to APPMGR_CB_IP_PL_OIG_SERVER_REQUEST_STATUS
structure */
typedef PL_OIG_SERVER_REQUEST_STATUS APPMGR_CB_IP_PL_OIG_SERVER_REQUEST_STATUS;

/*type defination of OIG_SERVER_REQUEST_STATUS structure to APPMGR_CB_OIG_SERVER_REQUEST_STATUS
structure */
typedef OIG_SERVER_REQUEST_STATUS APPMGR_CB_OIG_SERVER_REQUEST_STATUS;


/****************************************************************************
 *                      Function Declerations                               *
 ****************************************************************************/

STATUS APPMGRRegisterIPCallbacks(APPMGR_IP_CALLBACK_ENTRY *callbackList);
STATUS APPMGRIPInvokeOperation(ULONG opId, void * data);

#endif /*_APPIP_H_*/
