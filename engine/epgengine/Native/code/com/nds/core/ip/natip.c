/******************************************************************************
*           Copyright (c) 2007       : NDS - News Digital Systems
*
*            P R O P R I E T A R Y       C O N F I D E N T I A L
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.
* without whose prior written permission its contents must not be published,
* adapted or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*
*  Project Name        :  VMEngine
*  Task/Module Name    :  Native part of ipdiag and prov info + OIG Query
*  File Name           :  natip.c
*  Author              :  SHIV KEDIA
*  Originated          :
*
*  Description         :  Native part for IP Package of EPGE
*
*******************************************************************************/

#include "type.h"

#ifdef FEATURE_IP_SUPPORT
#include "stdlib.h"
#include <string.h>
/* System common headers */
#include "device.h"

#if API >= 40
#include "xtv1_037.h"
#endif

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apioig.h"

/*CORE api_4_0 ip specific header*/
#include "apiprov.h"
#include "apioig.h"
#include "apierror.h"
#include "coresock.h"
#include "apirtc.h"
#include "apisienq.h"
#include "apigui.h"
#include "api_cmm.h"
/*Interactive Header Includes*/
#include "apiofs.h"
#include "appip.h"
#include "appmgr.h"
#include "applog.h"

/* AppEngine header includes */
#include "appbase.h"

/* VMEngine specific headers */
#include "natdata.h"
#include "nat.h"
#include "jni.h"
#include "natip.h"
#include "natutil.h"

#include "nds_comm.h"
/*#include "nat.h"*/
#define EPGE_DBG(params)


/* Macro for different OIG status */
#define OIG_STATUS_OK (JNI_OK)
#define OIG_STATUS_NETWORK_CONNECTIVITY_LOST (0x07)
#define OIG_STATUS_ERROR_BUFFER_OVERFLOW (0xF0)

typedef enum _IP_REQUEST_TYPE
{
    IP_REQUEST_TYPE_NONE = 0x00,
    IP_REQUEST_TYPE_PING = 0x01,
    IP_REQUEST_TYPE_NAME_RESOLUTION = 0x02
} IP_REQUEST_TYPE;

typedef enum _NAME_RESOLUTION_STATUS
{
    NAME_RESOLUTION_STATUS_SUCCESS = 0,
    NAME_RESOLUTION_STATUS_FAILURE = 1
}NAME_RESOLUTION_STATUS;

typedef struct _SERVER_STATUS_LISTENER_LIST_ENTRY
{
    struct _SERVER_STATUS_LISTENER_LIST_ENTRY    *next;
    jobject handler; /* The Java listener object ID */
	NAT_METHOD methp;
    USHORT request_id;
} SERVER_STATUS_LISTENER_LIST_ENTRY;

typedef struct _JNI_CONNECTION_INFO
{
    jint jXConnection;
    jint jConnectionType;
}JNI_CONNECTION_INFO;

typedef struct _JNI_MULTICAST_INFO
{
    jbyteArray ipAddress;
    jint port;
}JNI_MULTICAST_INFO;


typedef struct _IP_REQUEST_LIST_ENTRY
{
    ULONG request_handle;
    IP_REQUEST_TYPE req_type;
    jobject jRequestObj;
    NAT_METHOD notify_status_methp;
    NatEnv *cb_env;
    struct _IP_REQUEST_LIST_ENTRY *next;
} IP_REQUEST_LIST_ENTRY;

static IP_REQUEST_LIST_ENTRY *f_ip_req_list_head = NULL;

/* Static functions */
static STATUS DeSerialiseOIGSendRequest(NatEnv * env, jobject jIPRequest,
            APPMGR_CB_OIG_SEND_REQUEST_INFO* request_data);

static STATUS DeSerialiseIpDiagObject( NatEnv *env,
            jobject jNwDevTypeObject, NW_DEV_TYPE *nw_dev_type);

static STATUS DeSerializeServerInfoFilter(NatEnv * env, jobject jServerInfoFilter,
            APPMGR_CB_IP_GET_PROVISION_INFO_DATA* data);

static STATUS SerialiseIPAddress(NatEnv * env, const IPADDRESS* ipaddress,
            JNI_IPADDRESS* jAddress);

static STATUS SerialiseServerInformation(NatEnv * env , jobjectArray jObjArray,
            OCT_SERVER_INFORMATION_EX *ip_provision_info, int list_index);

static void GetJStringFromCByteArray(NatEnv* env, jstring* jni_server_info,UBYTE* server_info);

static STATUS DeSerialiseServerInformation(NatEnv * env ,
            JNI_SERVER_INFORMATION_OBJREF jni_server_info,
            OCT_SERVER_INFORMATION_EX *ip_provision_info);

static STATUS NATIP_Itoa(_in_ ULONG number, _out_ UBYTE *buf, _in_ UBYTE base);

static STATUS SerialiseOperatorIDForIPProvisionInfo(NatEnv * env ,
            jobject jIPProvisionInfo, PROVISION_INFORMATION *prov_info);

static STATUS SerialiseResPkgForIPProvisionInfo(NatEnv * env ,
            jobject jIPProvisionInfo, PROVISION_INFORMATION *prov_info);

static STATUS SerializeDiagnosticsErrorInfo(NatEnv * env ,
            const DIAG_ERROR_INFO* error_info, JNI_DIAG_ERROR_INFO_OBJREF jErrorInfo);

static STATUS DeSerializeDiagErrorInfo(NatEnv * env, jobject jErrorInfo,
            APPMGR_CB_IP_SET_DIAG_ERROR_INFO* data);

static void NotifyJava_OCTEvent(UBYTE notification_type, USHORT status);

static void NotifyJava_OIGEvent(unsigned int request_status, USHORT request_tag);

static STATUS SerialiseIPAddressInfo(NatEnv* env,
            const IPADDRESS_AND_PORT* ip_address_info,
            JNI_EXTENDED_SERVER_INFO* jAddress);

static void NotifyJava_ServerStatus(NatEnv *payload);

static jint CreateIPAddressListForIPProvisioning(jint list_type);

static jint GetIPAddressListForIPProvisioning(NatEnv * env ,jint list_type,
            jobjectArray jAddressList,jint jStartIdx, jint jListelement);

static jint getOIGStatusFromCoreOIGStatus(STATUS connection_status);

static IP_REQUEST_LIST_ENTRY* GetIpRequestHandlerEntry(
    _in_ ULONG request_handle,
    _in_ IP_REQUEST_LIST_ENTRY **handlers_head ,_in_ IP_REQUEST_TYPE ip_req_type);

static STATUS AddToIpRequestList(_in_ NatEnv *env, _in_ jobject jIpReqObj ,
    _in_ IP_REQUEST_TYPE ip_req_type ,_in_ ULONG req_handle);

static void RemoveIpRequestHandlerEntry(_in_ ULONG request_handle,
    _in_ IP_REQUEST_TYPE req_type);

static void RemoveIpRequestHandlerList(void);

static BOOLEAN IsListenerRegistered(_in_ IP_REQUEST_LIST_ENTRY **list_head,
                _in_ IP_REQUEST_TYPE req_type);

static BOOLEAN IsListenerDeregistered(_in_ IP_REQUEST_LIST_ENTRY **list_head,
                _in_ IP_REQUEST_TYPE req_type);

static STATUS DeSerializePingRequest(_in_ NatEnv *env, _in_ jobject jPingReqObj,
    _out_ APPMGR_CB_PING_REQUEST *ping_request);

static STATUS DeSerializeNameResolutionRequest(_in_ NatEnv *env, _in_ jobject jNameResReqObj,
    _out_ APPMGR_CB_NAME_RESOLUTION_REQUEST *name_res_request);

static void NotifyJava_PingRequestStatus(_in_ ULONG request_handle,
                           _in_ ULONG round_trip_time,
                           _in_ ULONG ping_status,
                           _in_ ULONG error_code);

static void NotifyJava_NameResolutionRequestStatus(_in_ ULONG dns_status,
                            _in_ ULONG  request_handle);

static SERVER_STATUS_LISTENER_LIST_ENTRY *fFileListHead = NULL;
static NatEnv* gEnv = NULL;
/* IP Message callback members */
static jobject   OCTEventCallbackObj        = 0;
static NAT_METHOD OCTEventCallbackMeth       = NULLVAL;
static jobject   OIGEventCallbackObj        = 0;
static NAT_METHOD OIGEventCallbackMeth       = NULLVAL;

/* Recover Network Callback members */
static jobject    f_RecoverNwStatusCallbackObj = 0;
static NAT_METHOD f_RecoverNwStatusCallbackMeth = NULLVAL;


/*****************************************************************************
*
* Function Name :   SerialiseIPAddress
* Description   :   Converts a IP_ADDRESS UNION to JNI_IPADDRESS
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static STATUS SerialiseIPAddress(NatEnv * env, const IPADDRESS* ipaddress,
                                 JNI_IPADDRESS* jAddress)
{
    STATUS  status       = ERROR;
    ULONG   ipv4_address = 0;

    /* Get the Address from the IPADDRESS data structure    */
    if ((jAddress != NULL)&&(ipaddress != NULL))
    {
        switch (ipaddress->type)
        {
        case IPV6_ADDRESS_TYPE:
                /* Get the Address(string) IPv6 from the IP ADDRESS
                   data structure   */
                jAddress->ipAddress = JavaByteArrayFromCDataArray(env,
                    &((((IPADDRESS*)ipaddress)->address).IPv6_Address[0]),IPV6_ADDRESS_LENGTH);
                jAddress->Addresstype = (jint) IPV6_ADDRESS_TYPE;
                status                 = OK;
                break;

        case IPV4_ADDRESS_TYPE:
                /* Get the Address(string)IPv4 from the IP ADDRESS
                   data structure   */
                ipv4_address           = ipaddress->address.IPv4_Address;
                jAddress->ipAddress   = JavaByteArrayFromCDataArray(env,
                                (UBYTE *)&ipv4_address,IPv4_ADDRESS_LENGTH);
                jAddress->Addresstype = (jint)IPV4_ADDRESS_TYPE;
                status                 = OK;
                break;

        default:
                status = ERROR;
                break;

        }
    }
    return status;
}

/*****************************************************************************
*
* Function Name :   SerialiseIPAddressInfo
* Description   :   Converts a IP_ADDRESS_INFO to JNI_IPADDRESS
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static STATUS SerialiseIPAddressInfo(NatEnv * env,
    const IPADDRESS_AND_PORT* ip_address_info,JNI_EXTENDED_SERVER_INFO* jAddress)
{
    STATUS status = ERROR;

    if ((NULL != ip_address_info) && (NULL != jAddress))
    {
        if(ip_address_info->ipaddr.type == IPV4_ADDRESS_TYPE)
        {
            jAddress->ipAddress =
                JavaByteArrayFromCDataArray(env, (UBYTE *)&(ip_address_info->ipaddr.address.IPv4_Address), IPv4_ADDRESS_LENGTH);
        }
        else if (ip_address_info->ipaddr.type == IPV6_ADDRESS_TYPE)
        {
            jAddress->ipAddress = JavaByteArrayFromCByteArray(env, (UBYTE *)&(ip_address_info->ipaddr.address.IPv6_Address[0]));
        }

        jAddress->port= ip_address_info->port;
    }

    return status;
}

/*****************************************************************************
*
* Function Name :   DeSerializeServerInfoFilter
* Description   :
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/

static STATUS
    DeSerializeServerInfoFilter(NatEnv * env, jobject jServerInfoFilter,
                            APPMGR_CB_IP_GET_PROVISION_INFO_DATA* data)
{
    STATUS                      status                      = ERROR;

	JNI_SERVER_INFO_FILTER_OBJREF jni_server_info_filter = NULLVAL;
    if (jServerInfoFilter != 0)
    {
	jni_server_info_filter = (JNI_SERVER_INFO_FILTER_OBJREF) NAT_GET_OBJREF(env,jServerInfoFilter);
    }
    if ( (jni_server_info_filter != NULLVAL) && (data != NULL) )
    {
 	    data->prov_info_filter = (PROV_INFO_TYPE)NAT_GET_INT(env, jni_server_info_filter,serverType);
        status = OK;
    }
    return status;
}

/*****************************************************************************
*
* Function Name :   SerialiseServerInformation
* Description   :   Converts a OCT_SERVER_INFORMATION structure to
*                   JNI_SERVER_INFORMATION
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static STATUS SerialiseServerInformation(NatEnv * env , jobjectArray jObjArray, OCT_SERVER_INFORMATION_EX *ip_provision_info, int list_index)
{
    STATUS	status  = OK;
    JNI_SERVER_INFORMATION_OBJREF jni_server_info = NULLVAL;
    JNI_SERVER_INFORMATION jni_temp_server_info = {0};
    jsize array_len = 0;
    jstring  jTempHostName = 0;
    jstring  jTempProtocol = 0;
    jstring  jTempUserInfo = 0;

    if ( ip_provision_info != NULL )
    {
           GetJStringFromCByteArray(env, &jni_temp_server_info.hostName, ip_provision_info->server);
            jTempHostName = NAT_SET_PERSIST_OBJECT(env, jni_temp_server_info.hostName);
           GetJStringFromCByteArray(env,&jni_temp_server_info.protocol, ip_provision_info->protocol);
            jTempProtocol = NAT_SET_PERSIST_OBJECT(env, jni_temp_server_info.protocol);
           GetJStringFromCByteArray(env,&jni_temp_server_info.userInfo, ip_provision_info->parameter);
            jTempUserInfo = NAT_SET_PERSIST_OBJECT(env, jni_temp_server_info.userInfo);
           GetJStringFromCByteArray(env,&jni_temp_server_info.serverIPAddress, ip_provision_info->server_ip_address);

           array_len = NAT_GET_ARRAY_LEN(env,jObjArray);
           if(list_index < array_len)
           {
                 jni_server_info=(JNI_SERVER_INFORMATION_OBJREF )NAT_GET_OBJREF(env,NAT_GET_OBJECTARRAY_ELEMENT(env, jObjArray, list_index));
                 if(jni_server_info != NULLVAL)
                 {
        			NAT_SET_OBJECT( env, jni_server_info, hostName,"Ljava/lang/String;", jni_temp_server_info.hostName);
        			NAT_SET_OBJECT( env, jni_server_info, protocol,"Ljava/lang/String;", jni_temp_server_info.protocol );
        			NAT_SET_OBJECT( env, jni_server_info, userInfo,"Ljava/lang/String;", jni_temp_server_info.userInfo);
        			NAT_SET_OBJECT( env, jni_server_info, serverIPAddress,"Ljava/lang/String;", jni_temp_server_info.serverIPAddress);
        			NAT_SET_INT(env, jni_server_info, portNumber, (jint)atoi((const char *)ip_provision_info->port));
        			NAT_SET_INT(env, jni_server_info, timeOut, (jint)(ip_provision_info->timeout));
        			NAT_SET_INT(env, jni_server_info, retries, (jint)(ip_provision_info->retries));
                 }
                 else
                 {
                     status = ERROR;
                 }
           }
           else
           {
               status = ERROR;
           }
            NAT_CLEAR_PERSIST_OBJECT(env, jTempHostName);
            NAT_CLEAR_PERSIST_OBJECT(env, jTempProtocol);
            NAT_CLEAR_PERSIST_OBJECT(env, jTempUserInfo);
    }
    return status;
}

static void GetJStringFromCByteArray(NatEnv* env, jstring* jni_server_info,UBYTE* server_info)
{
    USHORT  length = 0;

    if((ENGAPIAppBaseStrLen(server_info,&length) == OK) && (length > 0))
    {
          *jni_server_info = JavaStringFromCByteArray(env,server_info);
    }
    else
    {
          EPGE_DBG(("GetJStringFromCByteArray: length[%d] ",length));
    }
}

/*****************************************************************************
*
* Function Name :  SerializeDiagnosticsErrorInfo
* Description   :  Converts a DIAG_ERROR_INFO structure to JNI_ERROR_INFO
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static STATUS
    SerializeDiagnosticsErrorInfo(NatEnv * env ,const DIAG_ERROR_INFO* error_info, JNI_DIAG_ERROR_INFO_OBJREF jErrorInfo)
{
    STATUS status   = ERROR;
    ULONG ansi_time = 0;

    if ( (jErrorInfo!= NULLVAL) && (env != NULL) && (error_info != NULL) )
    {
		NAT_SET_INT(env, jErrorInfo, errorCode, (jint)error_info->error_code);
        APINdsTimeToAnsiTimeType(&(error_info->error_time),&ansi_time);

 		NAT_SET_INT(env, jErrorInfo, errorTime, (jint)ansi_time);
        status = OK;

    }
    return status;
}
/*****************************************************************************
*
* Function Name :   DeSerializeDiagErrorInfo
* Description   :   Converts a JNI_ERROR_INFO structure to DIAG_ERROR_INFO
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/

static STATUS
    DeSerializeDiagErrorInfo(NatEnv * env, jobject jErrorInfo, APPMGR_CB_IP_SET_DIAG_ERROR_INFO* data)
{
    STATUS                      status          = ERROR;
    JNI_DIAG_ERROR_INFO_OBJREF  jni_error_info  = NULLVAL;
    NDS_TIME                    nds_time        = {0,0};

	jint temp_errorTime = 0;
	jint temp_errorCode = 0;
    if ((jErrorInfo != 0) && (env != NULL))
    {
		jni_error_info = (JNI_DIAG_ERROR_INFO_OBJREF)NAT_GET_OBJREF(env, jErrorInfo);
    }
	if ((jni_error_info != NULLVAL) && (data != NULL))
    {
        /*Masking of error code with 0xFFF0 will give the error group for passed error code*/
		temp_errorCode = NAT_GET_INT(env, jni_error_info, errorCode);
		data->error_group_type = (DIAG_ERROR_TYPE)( temp_errorCode & 0xFFF0);
		data->diag_error_info.error_code = (ULONG)temp_errorCode;
		temp_errorTime = NAT_GET_INT(env, jni_error_info, errorTime);
		status = APIAnsiTimeTypeToNdsTime((ULONG*)&temp_errorTime, &nds_time);

        if (status == OK)
        {
            data->diag_error_info.error_time= nds_time;
        }
    }
    return status;
}

/*****************************************************************************
*
* Function Name :   DeSerialiseServerInformation
* Description   :   Converts a JNI_SERVER_INFORMATION structure to OCT_SERVER_INFORMATION_EX
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static STATUS
    DeSerialiseServerInformation(NatEnv * env , JNI_SERVER_INFORMATION_OBJREF jni_server_info , OCT_SERVER_INFORMATION_EX *ip_provision_info)
{
    STATUS  status      = ERROR;
    size_t  str_len     = 0;

    if ( NULL != jni_server_info )
    {
		str_len = (size_t)CollapseJavaStringToANSI(env, NAT_GET_OBJECT(env,jni_server_info, hostName, "Ljava/lang/String;"));

        if (str_len <= MAX_SERV_STR_LEN)
        {
            memcpy(&(ip_provision_info->server[0]), &(tempStringBuffer[0]), str_len);
        }
		str_len = (size_t)CollapseJavaStringToANSI(env, NAT_GET_OBJECT(env,jni_server_info, protocol, "Ljava/lang/String;"));

        if (str_len <= MAX_PROTOCOL_STR_LEN)
        {
            memcpy(&(ip_provision_info->protocol[0]), &(tempStringBuffer[0]), str_len);
        }

		str_len = (size_t)CollapseJavaStringToANSI(env, NAT_GET_OBJECT(env,jni_server_info, userInfo, "Ljava/lang/String;"));
        if (str_len <= MAX_PARAM_STR_LEN)
        {
            memcpy(&(ip_provision_info->parameter[0]), &(tempStringBuffer[0]), str_len);
        }
        str_len = (size_t)CollapseJavaStringToANSI(env, NAT_GET_OBJECT(env,jni_server_info, serverIPAddress, "Ljava/lang/String;"));
        if (str_len <= MAX_SERV_IP_STR_LEN)
        {
            memcpy(&(ip_provision_info->server_ip_address[0]), &(tempStringBuffer[0]), str_len);
        }

		NATIP_Itoa(NAT_GET_INT(env, jni_server_info, portNumber), &(ip_provision_info->port[0]), 10);
		ip_provision_info->timeout		= (UBYTE)NAT_GET_INT(env, jni_server_info, timeOut);
		ip_provision_info->retries		=  (UBYTE)NAT_GET_INT(env, jni_server_info, retries);

		status = OK;
    }
    return status;
}

static STATUS
    NATIP_Itoa(_in_ ULONG number, _out_ UBYTE *buf, _in_ UBYTE base)
    {
        STATUS              status          = ERROR             ;
        ULONG               new_num         = number            ;
        UBYTE               char_count      = 1                 ;

        while (new_num >= base)
        {
            new_num = new_num/base;
            ++char_count;
        }

        new_num = number;

        buf[char_count] = 0x00;
        while (char_count != 0)
        {
            if ((base > 10) && ((new_num%base) > 9))
            {
                buf[--char_count] = (UBYTE)(new_num%base) - 10 + 'A';
            }
            else
            {
                buf[--char_count] = (UBYTE)(new_num%base) + '0';
            }
            new_num = new_num / base;
        }

        status = OK;

        return status;
    }

static STATUS
    SerialiseResPkgForIPProvisionInfo(NatEnv * env , jobject jIPProvisionInfo, PROVISION_INFORMATION *prov_info)
{
    STATUS                  status          = ERROR ;
    jstring  jtempResPkg = 0;
	JNI_IP_PROVISION_INFO_OBJREF jni_ip_prov_info = NULLVAL;

    if ( prov_info != NULL )
    {
        if (prov_info->epg_rsrc_pkg.filename_len > 1)
        {
            jtempResPkg = JavaStringFromCDataArray(env, &(prov_info->epg_rsrc_pkg.filename[0]),
                                                                                prov_info->epg_rsrc_pkg.filename_len);

			jni_ip_prov_info = (JNI_IP_PROVISION_INFO_OBJREF) NAT_GET_OBJREF(env, jIPProvisionInfo);

            if ( jni_ip_prov_info != NULLVAL )
            {
				NAT_SET_OBJECT(env, jni_ip_prov_info, resPath,"Ljava/lang/String;", jtempResPkg);
                if (jtempResPkg )
                {
                    status = OK;
                }
            }
        }
    }
    return status;
}

static STATUS
    SerialiseOperatorIDForIPProvisionInfo(NatEnv * env , jobject jIPProvisionInfo, PROVISION_INFORMATION *prov_info)
{
    STATUS                  status          = ERROR ;
    jbyte                   *new_arrP = NULL;
    jbyteArray  jtempOperatorId = 0;
    JNI_IP_PROVISION_INFO_OBJREF jni_ip_prov_info = NULLVAL;

    if ( prov_info != NULL )
    {
        status = OK;

        if (prov_info->operator_id.id_length > 0)
        {
            status = ERROR;
			jtempOperatorId = NAT_ALLOCATE_BYTEARRAY(env, prov_info->operator_id.id_length);
			jni_ip_prov_info = (JNI_IP_PROVISION_INFO_OBJREF) NAT_GET_OBJREF(env, jIPProvisionInfo);
            if ( jni_ip_prov_info != NULLVAL)
            {
				NAT_SET_OBJECT(env, jni_ip_prov_info, operatorId, "[B", jtempOperatorId);
                if ( jtempOperatorId )
                {
					new_arrP = (u8 *)NAT_GET_BYTEARRAY_ELEMENTS(env, jtempOperatorId);
					if(new_arrP != NULL)
					{
                                        memcpy(new_arrP, prov_info->operator_id.operator_id, prov_info->operator_id.id_length);
 					    NAT_RELEASE_BYTEARRAY_ELEMENTS(env, NAT_GET_OBJECT(env, jni_ip_prov_info, operatorId, "[B"), new_arrP);
					    status = OK;
					}
                }
            }
        }
    }

        return status;
}

/*****************************************************************************
*
* Function Name :   NotifyJava_OCTEvent
* Description   :   callback function for the OCT event update
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static void
    NotifyJava_OCTEvent(UBYTE notification_type, USHORT status)
{

    if (OCTEventCallbackMeth != NULLVAL)
    {

	CALL_VOID_METHOD_NPARAMS(gEnv, OCTEventCallbackMeth,
		OCTEventCallbackObj, 0, 2, (jint)notification_type,
		(jint)status);
    }
}

/*****************************************************************************
*
* Function Name :   NotifyJava_ServerStatus
* Description   :   callback function for the server status event
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static void
    NotifyJava_ServerStatus(NatEnv  *payload)
{

    PL_PROV_SERVER_STATUS *pl_srv_stat = (PL_PROV_SERVER_STATUS *)payload;
    SERVER_STATUS_LISTENER_LIST_ENTRY *cur_ptr = fFileListHead;

    while(cur_ptr != NULL)
    {
        if (cur_ptr->request_id == pl_srv_stat->request_id)
        {
            break;
        }
        cur_ptr = cur_ptr->next;
    }

    if ( (NULL != cur_ptr) && (cur_ptr->handler != 0) )
    {

	CALL_VOID_METHOD_NPARAMS(gEnv, cur_ptr->methp,
		cur_ptr->handler, 0, 1, (jint)pl_srv_stat->server_status);
    }
}

static void NotifyJava_PingRequestStatus(_in_ ULONG request_handle,
                           _in_ ULONG round_trip_time,
                           _in_ ULONG ping_status,
                           _in_ ULONG error_code)
{
    IP_REQUEST_LIST_ENTRY *notification_handler_entry = NULL;
    JNI_PING_REQUEST_OBJREF jni_request_obj = NULLVAL;
    jobject jHandler = 0;

    notification_handler_entry = GetIpRequestHandlerEntry(request_handle,
        &f_ip_req_list_head, IP_REQUEST_TYPE_PING);

    if(notification_handler_entry != NULL)
    {
        jni_request_obj = (JNI_PING_REQUEST_OBJREF) NAT_GET_OBJREF(notification_handler_entry->cb_env,
            notification_handler_entry->jRequestObj);
        if (jni_request_obj != NULLVAL)
        {
            jHandler = NAT_GET_OBJECT(notification_handler_entry->cb_env, jni_request_obj,
                handler, "Lcom/nds/core/ip/PingRequestImpl$PingRequestHandler;");

            CALL_VOID_METHOD_NPARAMS(notification_handler_entry->cb_env,
                notification_handler_entry->notify_status_methp, jHandler, 0x01, 4,
                notification_handler_entry->jRequestObj, ping_status,
                error_code, round_trip_time);
        }
        RemoveIpRequestHandlerEntry(request_handle, IP_REQUEST_TYPE_PING);
    }
}

static void NotifyJava_NameResolutionRequestStatus(_in_ ULONG dns_status,
                            _in_ ULONG  request_handle)
{
    IP_REQUEST_LIST_ENTRY *notification_handler_entry = NULL;
    JNI_NAME_RESOLUTION_REQUEST_OBJREF jni_request_obj = NULLVAL;
    jobject jHandler = 0;

    notification_handler_entry = GetIpRequestHandlerEntry(request_handle,
        &f_ip_req_list_head ,IP_REQUEST_TYPE_NAME_RESOLUTION);

    if(notification_handler_entry != NULL)
    {
        jni_request_obj = (JNI_NAME_RESOLUTION_REQUEST_OBJREF) NAT_GET_OBJREF(notification_handler_entry->cb_env,
            notification_handler_entry->jRequestObj);

        if (jni_request_obj != NULLVAL)
        {
            jHandler = NAT_GET_OBJECT(notification_handler_entry->cb_env, jni_request_obj,
                handler, "Lcom/nds/core/ip/NameResolutionRequestImpl$NameResolutionRequestHandler;");
            CALL_VOID_METHOD_NPARAMS(notification_handler_entry->cb_env,
                notification_handler_entry->notify_status_methp,
                jHandler, 0x01, 2,
                notification_handler_entry->jRequestObj, dns_status);
        }
        if(dns_status != UTIL_DNS_REQUEST_SENT)
        {
            RemoveIpRequestHandlerEntry(request_handle,notification_handler_entry->req_type);
        }
    }
}
/*****************************************************************************
*
* Function Name :   NotifyJava_OIGEvent
* Description   :   Call back to the first method for the OIG Event Listener
*                   registered by Application.
*                   callback function for the OIG REQUEST STATUS EVENT
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static void
    NotifyJava_OIGEvent(unsigned int request_status, USHORT request_tag)
{

    if (OIGEventCallbackMeth != NULLVAL)
    {

	CALL_VOID_METHOD_NPARAMS(gEnv, OIGEventCallbackMeth,
		OIGEventCallbackObj, 0, 2, (jint)request_status,
		(jint)request_tag);
    }
}

static void
     NotifyJava_RecoverNetworkStatusHandler(_in_ ULONG status)
     {
         /* make sure there are listeners */
         if (f_RecoverNwStatusCallbackMeth!= NULLVAL)
         {
             /* Call the callback method of the object registered earlier */
             CALL_VOID_METHOD_NPARAMS(gEnv,
                                          f_RecoverNwStatusCallbackMeth,
                                          f_RecoverNwStatusCallbackObj,
                                          0,    /* refs mask */
                                          1,
                                          (jint)status);
         }
     }

static jint CreateIPAddressListForIPProvisioning(jint list_type)
{
    jint    list_size   = 0     ;
    STATUS  status      = OK    ;

    APPMGR_CB_IP_GET_PROVISION_INFO_DATA    data = {0};

    switch((int)list_type)
    {
    case LIST_TYPE_MULTICAST_SI:
         data.prov_info_filter = SI_IP_GROUP_TAG_INFO;
         break;

    case LIST_TYPE_MULTICAST_CA:
         data.prov_info_filter = CA_IP_GROUP_TAG_INFO;
         break;

    case LIST_TYPE_MULTICAST_SW_DLD:
         data.prov_info_filter = SW_DLD_MCAST_ADDRESS;
         break;

    default:
         status = ERROR;/*Requested type not supported*/
         break;
    }

    if(status == OK)
    {
        status = APPMGRIPInvokeOperation(APPMGR_CB_GET_PROVISION_INFO,
                                        (void*)&data);
        if( OK == status )
        {
            list_size = data.info.ip_info_list.size;
        }
    }

    return list_size;
}

static jint GetIPAddressListForIPProvisioning(NatEnv * env ,jint list_type,
               jobjectArray jAddressList,jint jStartIdx, jint jListelement)
{
    jint        ret         = JNI_ERROR ;
    USHORT      list_index  = 0;
    STATUS      status      = OK;

    JNI_EXTENDED_SERVER_INFO_OBJREF jni_ipAddress = NULLVAL;
    JNI_EXTENDED_SERVER_INFO jni_temp_ipAddress = {0};

    APPMGR_CB_IP_GET_PROVISION_INFO_DATA    data = {0};

    switch ((int)list_type)
    {
    case LIST_TYPE_MULTICAST_SI:
         data.prov_info_filter = SI_IP_GROUP_TAG_INFO;
         break;

    case LIST_TYPE_MULTICAST_CA:
         data.prov_info_filter = CA_IP_GROUP_TAG_INFO;
         break;

    case LIST_TYPE_MULTICAST_SW_DLD:
         data.prov_info_filter = SW_DLD_MCAST_ADDRESS;
         break;

    default:
         status = ERROR;/*Requested type not supported*/
         break;
    }
    if (status == ERROR)
    {
        return ret;
    }
    status = APPMGRIPInvokeOperation(APPMGR_CB_GET_PROVISION_INFO,
                                (void*)&data);
    if ( OK == status )
    {
        for (list_index = (USHORT)jStartIdx; list_index< (USHORT)jListelement; list_index++)
        {
			jni_ipAddress = (JNI_EXTENDED_SERVER_INFO_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jAddressList, list_index));

            if (jni_ipAddress != NULL)
            {
                SerialiseIPAddressInfo(env, (const IPADDRESS_AND_PORT *)&(data.info.ip_info_list.addr_list[list_index]), &jni_temp_ipAddress);
	 			jni_ipAddress = (JNI_EXTENDED_SERVER_INFO_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jAddressList, list_index));
                if (jni_ipAddress != NULLVAL)
                {
					NAT_SET_INT(env, jni_ipAddress, port, jni_temp_ipAddress.port);
					NAT_SET_OBJECT(env, jni_ipAddress, ipAddress, "[B", jni_temp_ipAddress.ipAddress);
                }
            }
        }
        ret = JNI_OK;
    }
    return ret;
}

/*****************************************************************************
*
* Function Name :   NATIP_natSetOCTEventCallback
* Description   :   Register a callback for OCT update event
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
NATEXPORT void NATCALL NATIP_natSetOCTEventCallback(NatEnv* env, jclass thisClass , jobject callbackObject)
{
	int meth_index = 0;
	NAT_CLASSREF clsp = NULLVAL;
    if ((env == NULL) || (callbackObject == 0))
    {
        APPMGRIPInvokeOperation(APPMGR_CB_IP_OCT_EVENT_HANDLER,NULL);
        /* ULive00795758 - Validate of callback object to avoid crash */
        if (OCTEventCallbackObj != 0)
        {
			NAT_CLEAR_PERSIST_OBJECT(env, OCTEventCallbackObj);
        }
        OCTEventCallbackMeth = NULL;
		OCTEventCallbackObj  = 0;
    }
    else
    {
		clsp                 = NAT_GET_OBJCLASSREF(env, callbackObject);
		if(clsp != NULLVAL)
		{
    	    OCTEventCallbackObj  = callbackObject;
#ifndef FEATURE_STANDARD_JNI
			meth_index = clsp->first_method_index;
#endif
			OCTEventCallbackMeth =   NAT_GET_METHOD(env, clsp, meth_index, "event", "(II)V");
			if(OCTEventCallbackObj != (jobject)0)
			{
				OCTEventCallbackObj =  NAT_SET_PERSIST_OBJECT(env, OCTEventCallbackObj);
			}
			gEnv = env;
	        APPMGRIPInvokeOperation(APPMGR_CB_IP_OCT_EVENT_HANDLER,(void *)(NotifyJava_OCTEvent));
		}
		else
		{
			EPGE_DBG(("NATIP_natSetOCTEventCallback: Failed to set the call back"));
		}
    }
}

/*****************************************************************************
*
* Function Name :   NATIP_natSetOIGRequestStatusEventCallback
* Description   :   Register Call back for the OIG Event Listener by Application.
*                   Register a callback for OIG Request Status event
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
NATEXPORT void NATCALL NATIP_natSetOIGRequestStatusEventCallback(NatEnv* env, jclass thisClass , jobject callbackObject)
{
    int meth_index = 0;
    NAT_CLASSREF clsp = NULLVAL;

    if ((env == NULL) || (callbackObject == 0))
    {
        APPMGRIPInvokeOperation(APPMGR_CB_OIG_EVENT_HANDLER, NULL);
        /* ULive00795758 - Validate of callback object to avoid crash */
        if (OIGEventCallbackObj != 0)
        {
		 	NAT_CLEAR_PERSIST_OBJECT(env, OIGEventCallbackObj);
        }
        OIGEventCallbackMeth    = NULL;
        OIGEventCallbackObj     = 0;
    }
    else
    {
	       clsp = NAT_GET_OBJCLASSREF(env,callbackObject);
		   if(clsp != NULLVAL)
		   {
	    	    OIGEventCallbackObj     = callbackObject;
#ifndef FEATURE_STANDARD_JNI
				meth_index = clsp->first_method_index;
#endif
				OIGEventCallbackMeth = NAT_GET_METHOD(env, clsp, meth_index, "event", "(II)V");
				if(OIGEventCallbackObj != (jobject)0)
				{
					 OIGEventCallbackObj = NAT_SET_PERSIST_OBJECT(env, OIGEventCallbackObj);
				}
			       gEnv=env;
		        APPMGRIPInvokeOperation(APPMGR_CB_OIG_EVENT_HANDLER, (void *)NotifyJava_OIGEvent);
		  }
		   else
		   {
		   		EPGE_DBG(("NATIP_natSetOIGRequestStatusEventCallback: Failed to set the call back"));
		   }
    }
}

/*   maps CORE OIG status to Engine status */
static jint getOIGStatusFromCoreOIGStatus(STATUS connection_status)
{
    jint oig_status = JNI_ERROR;

    switch(connection_status)
    {
       case OK:
            oig_status = OIG_STATUS_OK;
            break;

        case OIG_NETWORK_CONNECTIVITY_LOST:
            oig_status = OIG_STATUS_NETWORK_CONNECTIVITY_LOST;
            break;

        case OIG_ERROR_BUFFER_OVERFLOW:
            oig_status = OIG_STATUS_ERROR_BUFFER_OVERFLOW;
            break;

        default:
            oig_status = JNI_ERROR;
            break;
    }

    return oig_status;
}

/*****************************************************************************
*
* Function Name :   NATIP_natOIGSendRequest
* Description   :   Send an OIG request to Core. The implementation is through APPManager
*                   so that Intractive application can be also made the OIG request.
*
* Parameters    :   IPRequest Object
* Changes       :
* Returns       :   status
*
*****************************************************************************/
NATEXPORT jint NATCALL NATIP_natOIGSendRequest(NatEnv* env, jclass thisClass , jobject jIPRequest)
{
    APPMGR_CB_OIG_SEND_REQUEST_INFO         data                = {{0}, NULL, 0, {0}};
    JNI_OIG_REQUEST_INFORMATION_OBJREF  jni_OIG_request     = NULLVAL;
    STATUS                                  status              = ERROR     ;
    UBYTE                                   OIG_url[URL_SIZE]   = {0}; /*For OIG URL */

    data.server_config.url = OIG_url;

    if (OK == DeSerialiseOIGSendRequest(env,jIPRequest,&data))
    {
        status = APPMGRIPInvokeOperation(APPMGR_CB_OIG_SEND_REQUEST,(void*)&data);

        if (status == OK)
        {
            /* Store the Request Tag that is stored in _out_ parameter when Core API is called */
		jni_OIG_request = (JNI_OIG_REQUEST_INFORMATION_OBJREF)NAT_GET_OBJREF(env, jIPRequest);
            if (jni_OIG_request != NULL)
            {
				NAT_SET_INT(env,jni_OIG_request,requestTag,data.request_tag);
            }
        }
    }

    return (getOIGStatusFromCoreOIGStatus(status));
}

/*****************************************************************************
*
* Function Name :   DeSerialiseOIGSendRequest
* Description   :   This Function will deSerialise all the parameter requeried for OIG server
*                   to make the OIG request.
*
* Parameters    :   IPRequest Object
* Changes       :
* Returns       :   status
*
*****************************************************************************/

static STATUS DeSerialiseOIGSendRequest(NatEnv * env, jobject jIPRequest, APPMGR_CB_OIG_SEND_REQUEST_INFO* request_data)
{
    STATUS status = ERROR;
	JNI_OIG_REQUEST_INFORMATION_OBJREF jni_OIG_request = NULLVAL;

    if (jIPRequest != NULL)
    {
	    jni_OIG_request = (JNI_OIG_REQUEST_INFORMATION_OBJREF)NAT_GET_OBJREF(env, jIPRequest);
    }

    if ((jni_OIG_request != NULLVAL) && (request_data != NULL))
    {
        JavaStringToCDataArray(env,NAT_GET_OBJECT(env, jni_OIG_request, requestQuery,"Ljava/lang/String;"), request_data->requestQuery, MAX_REQUEST_STRING_SIZE);
        request_data->request_length  = NAT_GET_STRING_LEN(env, NAT_GET_OBJECT(env, jni_OIG_request, requestQuery,"Ljava/lang/String;")) ;

        JavaStringToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_OIG_request, url,"Ljava/lang/String;"), request_data->server_config.url, URL_SIZE);

        request_data->server_config.protocol_type                   = (OIG_PROTOCOL_TYPE)NAT_GET_INT(env, jni_OIG_request, protocolType);
        request_data->server_config.server_info.oqtp_config.timeout = NAT_GET_LONG_LO((NAT_GET_LONG(env, jni_OIG_request, timeout)));
        request_data->server_config.server_info.oqtp_config.retries = (USHORT)NAT_GET_INT(env, jni_OIG_request, retries);

            status = OK;

    }
    return status;
}

/*****************************************************************************
*
* Function Name :   NATIP_natGetOIGResponseData
* Description   :   This Function will return the OIG response from OIG response buffer to Application.
*
* Parameters    :   IPResponse Object
* Changes       :
* Returns       :   status
*
*****************************************************************************/
NATEXPORT jint NATCALL NATIP_natGetOIGResponseData(NatEnv* env, jclass thisClass , jobject jIPResponse)
{
    JNI_OIG_RESPONSE_INFORMATION_OBJREF jni_OIG_response  = NULLVAL;
    APPMGR_CB_IP_PL_OIG_SERVER_REQUEST_STATUS  response_data = {NULL, 0, 0UL, 0};
    STATUS  status          = ERROR;
    jint    returnValue     = JNI_ERROR ;
    jbyteArray jtempArray = 0;
    if (jIPResponse != NULL)
    {
		 jni_OIG_response = (JNI_OIG_RESPONSE_INFORMATION_OBJREF)NAT_GET_OBJREF(env, jIPResponse);
        if (jni_OIG_response != NULLVAL)
        {
	  response_data.request_tag = (USHORT)(NAT_GET_INT(env, jni_OIG_response, requestTag));
            status = APPMGRIPInvokeOperation(APPMGR_CB_OIG_GET_RESPONSE_DATA, (void*)&response_data);
        }
        if (status == OK)
        {
            jtempArray = JavaByteArrayFromCDataArray(env,
                                            response_data.response,
                                            response_data.response_len);
	      jni_OIG_response = (JNI_OIG_RESPONSE_INFORMATION_OBJREF)NAT_GET_OBJREF(env, jIPResponse);
	      if(jni_OIG_response != NULLVAL)
	      {
			 NAT_SET_OBJECT(env, jni_OIG_response, responseBuffer, "[B", jtempArray);
            }
            status = APPMGRIPInvokeOperation(APPMGR_CB_OIG_FREE_RESPONSE_DATA, (void*)(&response_data.request_tag));

            if (status == OK)
            {
                returnValue = JNI_OK;
            }
        }
    }

    return (returnValue);
}

/*****************************************************************************
*
* Function Name :   NATIP_natOIGCancelRequest
* Description   :   Native implementation of function to cancel the OIG request from Application.
*
* Parameters    :   request_tag that identify the request uniquely.
* Changes       :
* Returns       :   status
*
*****************************************************************************/
NATEXPORT jint NATCALL NATIP_natOIGCancelRequest(NatEnv* env, jclass thisClass, jint request_tag)
{
    STATUS  status     = ERROR;
    jint    ret_status = JNI_ERROR;

    if (request_tag != 0)
    {
        status = APPMGRIPInvokeOperation(APPMGR_CB_OIG_CANCEL_REQUEST, &request_tag);
        if(status == OK)
        {
            ret_status = JNI_OK;
        }
    }
    return ret_status;
}
/*****************************************************************************
*
* Function Name :   NATIP_natGetSTBIPAddress
* Description   :   Get the IP Address (STBIP/ DHCP/GETWAY/SUBNETMASK)
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
NATEXPORT jint NATCALL NATIP_natGetIPAddress(NatEnv* env, jclass thisClass ,jint jsource,jobject jInetAddress,jobject jIpDiagObject)
{
    jint           retValue           = JNI_ERROR;
    STATUS         status             = ERROR;
    JNI_IPADDRESS  jni_temp_ipaddress = {0};
    JNI_IPADDRESS_OBJREF jni_ipaddress      = NULLVAL;
    APPMGR_CB_IP_GET_DIAGNOSTICS_INFO_DATA  diag_data   = {0};


    if ((env != NULL) && (jInetAddress!= 0) && (jIpDiagObject != 0))
    { 
        /*DeSerialise the object to get the network device type*/
        status = DeSerialiseIpDiagObject(env, jIpDiagObject, &(diag_data.nwDevType));
        if(status == OK)
        {
            jni_ipaddress = (JNI_IPADDRESS_OBJREF)NAT_GET_OBJREF(env, jInetAddress);
            diag_data.diagInfoType = (int)jsource;
            status = APPMGRIPInvokeOperation(APPMGR_CB_IP_GET_DIAGNOSTICS,(void*)&diag_data);
            if (status == OK)
            {
                /*Get the IP ADDRESS(IP Address/DHCP address/Subnet mask/Gateway) */
                status = SerialiseIPAddress(env,
                          (const IPADDRESS*)&(diag_data.info.ip_address),
                          &jni_temp_ipaddress);
                jni_ipaddress = (JNI_IPADDRESS_OBJREF)NAT_GET_OBJREF(env, jInetAddress);
                NAT_SET_INT(env, jni_ipaddress, Addresstype, jni_temp_ipaddress.Addresstype);
                NAT_SET_OBJECT(env, jni_ipaddress, ipAddress, "[B", jni_temp_ipaddress.ipAddress);
            }
        }
    }
    if (status == OK)
    {
        retValue = JNI_OK;
    }
    return retValue;
}

/*****************************************************************************
*
* Function Name :   DeSerialiseIpDiagObject
* Description   :   This function de-serializes ipDaig object into 
*                   APPMGR_CB_IP_GET_DIAGNOSTICS_INFO_DATA structure member NW_DEV_TYPE
*                    
* Parameters    :   _in_: jIpDiagObject _out_: nw_dev_type
* Changes       :
* Returns       :   status (OK if success, ERROR otherwise)
*
*****************************************************************************/
static STATUS DeSerialiseIpDiagObject( NatEnv *env,
            jobject jIpDiagObject, NW_DEV_TYPE *nw_dev_type)
{
    STATUS status = ERROR ;
    JNI_IPDIAGNOSTICS_OBJREF jIPDiagObjPtr = NULLVAL;

    jIPDiagObjPtr = ( JNI_IPDIAGNOSTICS_OBJREF )NAT_GET_OBJREF( env, jIpDiagObject);

    if( jIPDiagObjPtr != NULLVAL  )
    {
        *nw_dev_type  = NAT_GET_INT( env, jIPDiagObjPtr, nwDevType );
        status = OK ;
    }
    return status ;
}

/*****************************************************************************
*
* Function Name :   NATIP_natGetPhysicalAddress
* Description   :   Get the PhysicalAddress
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
NATEXPORT jint NATCALL NATIP_natGetPhysicalAddress(NatEnv* env, jclass thisClass ,jint jsource,jbyteArray jPhysicalAddress,jobject jIpDiagObject)
{
    STATUS  status      = ERROR;
    jint    retValue    = JNI_ERROR;
    UBYTE   *jBuffer    = NULL;
    APPMGR_CB_IP_GET_DIAGNOSTICS_INFO_DATA  diag_data   = {0};

    if ((env != NULL) && (jPhysicalAddress != 0) && (jIpDiagObject != 0))
    {
        /*DeSerialise the object to get the network device type*/
        status = DeSerialiseIpDiagObject(env, jIpDiagObject, &(diag_data.nwDevType));
        if(status == OK)
        {
            jBuffer                  = (UBYTE*)NAT_GET_BYTEARRAY_ELEMENTS(env, jPhysicalAddress);
            diag_data.diagInfoType   = (int)jsource;
            if(jBuffer != NULL)
            {
                status = APPMGRIPInvokeOperation(APPMGR_CB_IP_GET_DIAGNOSTICS, (void*)&diag_data);
                if ((OK == status) && (diag_data.info.mac_address!= NULL))
                {
                    memcpy(jBuffer,diag_data.info.mac_address,MAC_ADDR_SIZE);
                    retValue = JNI_OK;
                }
                NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jPhysicalAddress, jBuffer);
            }
        }
    }
    return retValue;
}

/*****************************************************************************
*
* Function Name :   NATIP_natGetConfigurationFile
* Description       :   Get the configuration file byte array
* Parameters        :
* Changes           :
* Returns               :
*
*****************************************************************************/
NATEXPORT jint NATCALL NATIP_natGetConfigurationFileName(NatEnv* env, jclass thisClass ,jbyteArray jConfigFile)
{
    STATUS  status      = ERROR;
    jint    retValue    = JNI_ERROR;
    UBYTE   *jBuffer    = NULL;
    APPMGR_CB_IP_GET_DIAGNOSTICS_INFO_DATA  diag_data = {0};

    diag_data.nwDevType = INVALID_DEV;   

    if ((env != NULL) && (jConfigFile != 0))
    {
		jBuffer = (UBYTE*)NAT_GET_BYTEARRAY_ELEMENTS(env, jConfigFile);
		if(jBuffer != NULL)
		{
        diag_data.diagInfoType = (DIAGNOSTIC_TYPE)STB_CM_CONFIG_FILE;

        status = APPMGRIPInvokeOperation(APPMGR_CB_IP_GET_DIAGNOSTICS,(void*)&diag_data);
			if ((OK == status)&&(diag_data.info.config_file_name!= NULL))
        {
            memcpy(jBuffer,diag_data.info.config_file_name,CONFIG_FILE_SIZE);
            retValue = JNI_OK;
        }
			NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jConfigFile, jBuffer);
		}
    }
    return retValue;
}

/*InetAddress List Implementation Functions*/
/*****************************************************************************
*
* Function Name :   NATIP_natCreateIPAddressListCache
* Description   :   Create an Address list
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
NATEXPORT jint NATCALL NATIP_natCreateIPAddressListCache(NatEnv* env, jclass thisClass ,jint listType, jint interfaceType, jint object_devicetype)
{
    jint    list_size   = 0 ;
    STATUS  status      = ERROR ;
    APPMGR_CB_IP_GET_INET_ADDERSS_LIST_EX diag_data = {0};

    diag_data.nw_dev_type = (int)object_devicetype;
    if (env != NULL)
    {
        diag_data.list_type = (USHORT)listType;
        diag_data.net_interface_info = (USHORT)interfaceType;

        status = APPMGRIPInvokeOperation(APPMGR_CB_IP_GET_INET_ADDRESS_LIST,
                                    (void*)&diag_data);

        if (OK == status)
        {
            list_size = (jint)diag_data.list_size;
        }
    }
    return list_size;
}

/*****************************************************************************
*
* Function Name :   natGetIPAddressList
* Description   :
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
NATEXPORT jint NATCALL NATIP_natGetIPAddressList(NatEnv* env, jclass thisClass ,
        jint jSource, jint jinterfaceType, jobjectArray jAddressList, jint jStartIdx, jint jListelement, jint jObjectDeviceType)
{

    STATUS          status              = ERROR;
    jint            ref_index           = 0;
    jint            retValue            = JNI_ERROR ;
    JNI_IPADDRESS jni_temp_ipaddress    = {0};
    JNI_IPADDRESS_OBJREF jni_ipaddress       = NULLVAL;
    APPMGR_CB_IP_GET_DIAGNOSTICS_INFO_DATA  diag_data   = {0};

    diag_data.nwDevType = (int)jObjectDeviceType;
    diag_data.diagInfoType = (int)jSource;
    for (ref_index = (int)jStartIdx; ref_index< (int)jListelement;ref_index++)
    {
         if ((jSource == STB_INDEXED_IP_ADDRESS) || (jSource == STB_INDEXED_DNS_ADDRESS) ||
                        (jSource == STB_INDEXED_DHCP_ADDRESS))
         {
            diag_data.info.indexed_ip_address.index = (UBYTE)ref_index;
            diag_data.info.indexed_ip_address.net_interface_info = (int)jinterfaceType;
            diag_data.info.indexed_ip_address.ipaddress_type = IPV4_AND_IPV6;
         }
         else
         {
             diag_data.info.ipTable.instance = (int)ref_index;
         }

        status = APPMGRIPInvokeOperation(APPMGR_CB_IP_GET_DIAGNOSTICS,
        (void*)&diag_data);

        if ( status == OK)
        {
            if ((jSource == STB_INDEXED_IP_ADDRESS) || (jSource == STB_INDEXED_DNS_ADDRESS) ||
                    (jSource == STB_INDEXED_DHCP_ADDRESS))
            {
                SerialiseIPAddress(env,
                    (const IPADDRESS*)&(diag_data.info.indexed_ip_address.ip_address),
                    &jni_temp_ipaddress);
            }
            else
            {
                SerialiseIPAddress(env,
                 (const IPADDRESS*)&(diag_data.info.ipTable.ip_address),
                 &jni_temp_ipaddress);
            }

            jni_ipaddress = (JNI_IPADDRESS_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jAddressList, ref_index));
            NAT_SET_INT(env, jni_ipaddress, Addresstype, jni_temp_ipaddress.Addresstype);
            NAT_SET_OBJECT(env, jni_ipaddress, ipAddress, "[B", jni_temp_ipaddress.ipAddress);
            retValue = JNI_OK;
        }
        else
        {
            retValue = JNI_ERROR;
            break;
        }
    }
    return retValue;
}

/*****************************************************************************
*
* Function Name :   NATIP_natGetIPPacketsCount
* Description   :   Get the Number of packets sent and recived
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
NATEXPORT jint NATCALL NATIP_natGetPacketsCount(NatEnv* env, jclass thisClass ,jint packetCountType)
{
    jint      retValue  = JNI_ERROR;
    STATUS    status    = ERROR;
    APPMGR_CB_IP_GET_DIAGNOSTICS_INFO_DATA  diag_data = {0};

    diag_data.nwDevType = INVALID_DEV;
    
    if (env != NULL)
    {
        diag_data.diagInfoType = (int)packetCountType;
        status = APPMGRIPInvokeOperation(APPMGR_CB_IP_GET_DIAGNOSTICS,
                                    (void*)&diag_data);
    }
    if (status == OK)
    {
        retValue = diag_data.info.packet_counter;
    }
    return retValue;
}

/*****************************************************************************
*
* Function Name     :   NATIP_natCreateDiagErrorInfoListCache
* Description       :   create error info list cache
* Parameters        :
* Changes           :
* Returns           :
*
*****************************************************************************/
NATEXPORT jint NATCALL NATIP_natCreateDiagErrorInfoListCache(NatEnv* env, jclass thisClass ,jint jErrorGroupType)
{
    STATUS  status   = ERROR ;
    jint    jni_ret  = JNI_ERROR ;
    APPMGR_CB_IP_GET_DIAG_ERROR_INFO data = {0};

    if (env != NULL)
    {
        data.error_group_type = (DIAG_ERROR_TYPE)jErrorGroupType;

        status = APPMGRIPInvokeOperation(APPMGR_CB_GET_DIAG_ERROR_INFO_LIST, (void*)&data);

        if (status == OK)
        {
            jni_ret = (jint)data.error_info.size;
        }
    }
    return jni_ret;
}

/*****************************************************************************
*
* Function Name :   NATIP_natGetDiagErrorInfoList
* Description       :   Get error info list cache
* Parameters        :
* Changes       :
* Returns           :
*
*****************************************************************************/
NATEXPORT jint NATCALL NATIP_natGetDiagErrorInfoList(NatEnv* env, jclass thisClass ,jobjectArray jErrorInfoList,jint jErrorGroupType,
                                        jint jStartIdx, jint jListelement)
{
    STATUS          status                  = ERROR;
    ULONG           list_index              = 0;
    jint            jni_ret                 = JNI_ERROR;
    APPMGR_CB_IP_GET_DIAG_ERROR_INFO data   = {0};
	JNI_DIAG_ERROR_INFO_OBJREF  jerror_info        = NULLVAL;
    data.error_group_type = (DIAG_ERROR_TYPE)jErrorGroupType;

    status = APPMGRIPInvokeOperation(APPMGR_CB_GET_DIAG_ERROR_INFO_LIST,(void*)&data);
    if (OK == status)
    {
        for(list_index = (ULONG)jStartIdx; list_index < (ULONG)jListelement;list_index++)
        {
			jerror_info = (JNI_DIAG_ERROR_INFO_OBJREF)NAT_GET_OBJREF(env, NAT_GET_OBJECTARRAY_ELEMENT(env, jErrorInfoList, list_index));
			if(jerror_info != NULL)
			{
                            status = SerializeDiagnosticsErrorInfo(env,&(data.error_info.error_info_list[list_index]),jerror_info);
                        }

            if(status != OK)
            {
                break;
            }
        }
        if (OK == status)
        {
            jni_ret = JNI_OK;
        }
    }
    return jni_ret;
}

/*****************************************************************************
*
* Function Name :   NATIP_natDestoryDiagErrorInfoListCache
* Description       :   Destory error info list cache
* Parameters        :
* Changes       :
* Returns           :
*
*****************************************************************************/
NATEXPORT jint NATCALL NATIP_natDestoryDiagErrorInfoListCache(NatEnv* env, jclass thisClass ,jint jErrorGroupType)
{
    STATUS  status      = ERROR;
    jint    jni_ret     = JNI_ERROR ;
    APPMGR_CB_IP_GET_DIAG_ERROR_INFO data = {0};

    data.error_group_type = (DIAG_ERROR_TYPE)jErrorGroupType;
    status = APPMGRIPInvokeOperation(APPMGR_CB_DESTORY_DIAG_ERROR_INFO_LIST,(void*)&data);

    if (OK == status)
    {
        jni_ret = JNI_OK;
    }
    return jni_ret;
}

/*****************************************************************************
*
* Function Name :   NATIP_natGetDiagnosticsErrorInfo
* Description   :   Get the diagnostics error codes and error time
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
NATEXPORT jint NATCALL NATIP_natSetDiagnosticsErrorInfo(NatEnv* env, jclass thisClass ,jobject jErrorInfo)
{
    jint      retValue  = JNI_ERROR;
    STATUS    status    = ERROR;
    APPMGR_CB_IP_SET_DIAG_ERROR_INFO  data = {0};

    status = DeSerializeDiagErrorInfo(env, jErrorInfo, &data);

    if (OK == status)
    {
        status = APPMGRIPInvokeOperation(APPMGR_CB_IP_SET_DIAGNOSTICS_ERROR_INFO, (void*)&data);
        if (status == OK)
        {
            retValue = JNI_OK;
        }
    }
    return retValue;
}

/*****************************************************************************
*
* Function Name :   NATIP_natCreateServerInfoCache
* Description   :   Create an serverInfoList
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
NATEXPORT jint NATCALL NATIP_natCreateServerInfoListCache(NatEnv* env, jclass thisClass, jobject jServerInfoFilter)
{
    STATUS  status   = ERROR ;
    jint    jni_ret  = JNI_ERROR ;
    APPMGR_CB_IP_GET_PROVISION_INFO_DATA data = {0};

    status = DeSerializeServerInfoFilter(env, jServerInfoFilter, &data);
    if (OK == status)
    {
        status = APPMGRIPInvokeOperation(APPMGR_CB_GET_SERVER_INFO_LIST,
                                    (void*)&data);
        if (status == OK)
        {
            jni_ret = (jint)data.server_info.size;
        }
    }
    return jni_ret;
}
/*****************************************************************************
*
* Function Name :   NATIP_natGetServerInfoList
* Description   :
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
NATEXPORT jint NATCALL NATIP_natGetServerInfoList(NatEnv* env, jclass thisClass ,jobject jServerInfoFilter,
                jobjectArray jObjArray,jint jStartIdx,  jint jEnd)
{
    STATUS   status                             = ERROR;
    int      list_index                         = JNI_ERROR;
    jint     jni_ret                            = JNI_ERROR;
    APPMGR_CB_IP_GET_PROVISION_INFO_DATA data   = {0};

    status = DeSerializeServerInfoFilter(env, jServerInfoFilter, &data);
    if (status == OK)
    {
        status = APPMGRIPInvokeOperation(APPMGR_CB_GET_SERVER_INFO_LIST,(void*)&data);
    }

    if (OK == status)
    {
        for (list_index = (int)jStartIdx; list_index < (int)jEnd;list_index++)
        {
            status = SerialiseServerInformation(env, jObjArray,
                              &(data.server_info.oct_server_list_ex[list_index]), list_index);
            if (status != OK)
            {
                break;
            }
        }
        if (OK == status)
        {
            jni_ret = JNI_OK;
        }
    }
    return jni_ret;
}

/*****************************************************************************
*
* Function Name :   NATIP_natDestoryServerInfoListCache
* Description   :
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
NATEXPORT jint NATCALL NATIP_natDestoryServerInfoListCache (NatEnv* env, jclass thisClass,jobject jServerInfoFilter)
{
    STATUS  status    = ERROR;
    jint    jni_ret   = JNI_ERROR ;
    APPMGR_CB_IP_GET_PROVISION_INFO_DATA data = {0};

    status = DeSerializeServerInfoFilter(env, jServerInfoFilter, &data);
    if (status == OK)
    {
        status = APPMGRIPInvokeOperation(APPMGR_CB_DESTORY_SERVER_INFO_LIST,
                                        (void*)&data);
        if (OK == status)
        {
            jni_ret = JNI_OK;
        }
    }
    return jni_ret;
}

/* Get the Return path interface name like Eth0 or Eth1  */
NATEXPORT jstring NATCALL
    NATIP_natGetNetworkInterfaceName(NatEnv *env,  jclass thisClass)
{
    jstring jInterfaceName                     = 0;
    STATUS  status                             = ERROR;
    APPMGR_CB_IP_GET_DIAGNOSTICS_INFO_DATA  diag_data = {0};

    diag_data.nwDevType = INVALID_DEV;

    if (env != NULL)
    {
        diag_data.diagInfoType = STB_NI_IFACE_NAME;
        status = APPMGRIPInvokeOperation(APPMGR_CB_IP_GET_DIAGNOSTICS,(void*)&diag_data);
        if (status == OK)
        {
            jInterfaceName = JavaStringFromCByteArray(env,(UBYTE *)diag_data.info.stb_iface_name);
        }
    }

    return jInterfaceName;
}

NATEXPORT void NATCALL NATIP_natAddServerStatusListener(NatEnv* env, jobject jObj, jobject listener)
{
    int meth_index = 0;
    NAT_CLASSREF clsp;
    SERVER_STATUS_LISTENER_LIST_ENTRY *head;

    /* Add this listener to our list */
    head = PDalloc(sizeof (SERVER_STATUS_LISTENER_LIST_ENTRY));
    if ((head != NULL)&&(listener != (jobject)0))
    {
       	clsp = NAT_GET_OBJCLASSREF(env, listener);
		if(clsp != NULL)
    {
		        head->handler = listener;
#ifndef FEATURE_STANDARD_JNI
			 meth_index = clsp->first_method_index;
#endif
			 head->methp = NAT_GET_METHOD(env, clsp, meth_index, "serverStatus", "(I)V");
		        if (fFileListHead == NULL)
		        {
		            /* 1st element in list */
		            head->next = NULL;
			     gEnv=env;
		            APPMGRIPInvokeOperation(APPMGR_CB_SERVER_STATUS_HANDLER, (void*) &(NotifyJava_ServerStatus));
		        }
		        else
		        {
		            /* link into existing list */
		            head->next = fFileListHead;
		        }

			 listener = NAT_SET_PERSIST_OBJECT(env, listener);
		        fFileListHead = head;
		}
    }
}

NATEXPORT void NATCALL NATIP_natRemoveServerStatusListener(NatEnv* env, jobject jObj, jobject listener)
{
    SERVER_STATUS_LISTENER_LIST_ENTRY *cur_ptr = fFileListHead;
    SERVER_STATUS_LISTENER_LIST_ENTRY *prev_ptr = NULL;

    /* Remove this listener from our list */
    while (cur_ptr != NULL)
    {
        if (cur_ptr->handler == listener)
        {
            if (cur_ptr == fFileListHead)
            {
                /* reset the list of the head */
                fFileListHead = cur_ptr->next;
            }
            else
            {
                prev_ptr->next = cur_ptr->next;
            }
			 NAT_CLEAR_PERSIST_OBJECT(env, cur_ptr->handler);
            PDfree(cur_ptr);
            cur_ptr = NULL;
            break;
        }
        prev_ptr = cur_ptr;
        cur_ptr = cur_ptr->next;
    }

    /* ULive00764326 - CLONE of 760753: Server status call back is not obtained for each queryServerStatus call made.
    * Invoke operation should be called only when fFileListHead is NULL. */
    if(fFileListHead == NULL)
    {
        APPMGRIPInvokeOperation(APPMGR_CB_SERVER_STATUS_HANDLER, NULL);
    }

}

NATEXPORT jint NATCALL NATIP_natGetIPProvisionInfo(NatEnv* env, jobject jIPProvisionInfo)
{
    jint    jni_ret  = JNI_OK;
    STATUS  status   = ERROR ;
    jint jtempRegionID = 0;
    APPMGR_CB_IP_GET_PROVISION_INFO_DATA data = {0};

	JNI_IP_PROVISION_INFO_OBJREF jni_ip_prov_info = NULLVAL;

	if(jIPProvisionInfo != 0)
    {
		jni_ip_prov_info = (JNI_IP_PROVISION_INFO_OBJREF)NAT_GET_OBJREF(env, jIPProvisionInfo);

    data.prov_info_filter = SI_REGION_IDENTIFIER;
    status = APPMGRIPInvokeOperation(APPMGR_CB_GET_PROVISION_INFO,
                            (void*)&data);
        if (status == OK)
        {
            jtempRegionID = (jint)data.info.si_region_id.si_region_id;
			NAT_SET_INT(env, jni_ip_prov_info, regionId, jtempRegionID);

    }
    data.prov_info_filter = EPG_RESOURCE_PKG;
    status = APPMGRIPInvokeOperation(APPMGR_CB_GET_PROVISION_INFO,
                                    (void*)&data);
    if (status == OK)
    {
        SerialiseResPkgForIPProvisionInfo(env, jIPProvisionInfo, &data.info);
    }

    data.prov_info_filter = OPERATOR_IDENTIFIER;
    status = APPMGRIPInvokeOperation(APPMGR_CB_GET_PROVISION_INFO,
                                    (void*)&data);
    if(status == OK)
    {
        SerialiseOperatorIDForIPProvisionInfo(env, jIPProvisionInfo, &data.info);
    }
	}
	else
	{
		jni_ret = JNI_ERROR;
	}
    return jni_ret;
}

NATEXPORT void NATCALL NATIP_natEnquireServerStatus(NatEnv* env, jobject jServerInfo)
{
    STATUS  status   = ERROR ;
    UBYTE *target    = NULL;
    UBYTE *source    = NULL;

    APPMGR_CB_IP_GET_PROVISION_INFO_DATA data = {0};
    OCT_SERVER_INFORMATION_EX ip_provision_info = {{0}};

    SERVER_STATUS_LISTENER_LIST_ENTRY *cur_ptr = fFileListHead;
    JNI_SERVER_INFORMATION_OBJREF jni_server_info = NULLVAL;

    if ( (jServerInfo != 0) && (env != NULL))
    {
  	     jni_server_info = (JNI_SERVER_INFORMATION_OBJREF)NAT_GET_OBJREF(env, jServerInfo);
    }

    if(jni_server_info != NULLVAL)
    {
    DeSerialiseServerInformation(env, jni_server_info, &ip_provision_info);

    data.prov_info_filter = SERVER_STATUS_INFO;

    /* Feed Server address */
    target = &(data.info.server_status_info.server[0]);
    source = &(ip_provision_info.server[0]);

    memcpy(target, source, sizeof(UBYTE)*MAX_SERV_STR_LEN);

    /* Feed port number */
    target = &(data.info.server_status_info.port[0]);
    source = &(ip_provision_info.port[0]);

    memcpy(target, source, sizeof(UBYTE)*MAX_PORT_STR_LEN);

    status = APPMGRIPInvokeOperation(APPMGR_CB_GET_PROVISION_INFO,
                                    (void*)&data);

    /* Update the request Id to the handler clbk */
	    while (cur_ptr != NULL)
    {
	 	    if (cur_ptr->handler == NAT_GET_OBJECT(env, jni_server_info, serverStatusHandler, "Lcom/nds/core/ip/ServerInfoImpl;"))
        {
            cur_ptr->request_id = data.info.server_status_info.request_id;
            break;
        }
        cur_ptr = cur_ptr->next;
	    }
    }
}
NATEXPORT jint NATCALL NATIP_natCreateExtendedServerInfoListCache(NatEnv* env, jclass thisClass , jint jListType)
{
    jint jRet = JNI_ERROR;

    jRet = CreateIPAddressListForIPProvisioning(jListType);

    return jRet;
}

NATEXPORT jint NATCALL NATIP_natDestoryExtendedServerInfoListCache(NatEnv* env, jclass thisClass , jint jListType)
{
    APPMGRInvokeOperation(APPMGR_CB_DESTORY_IP_ADD_LIST, (void*) &jListType);

    return JNI_OK;
}

NATEXPORT jint NATCALL NATIP_natGetExtendedServerInfoList(NatEnv* env, jclass thisClass , jint jListType, jobjectArray jAddressList,
                              jint jStartIdx, jint jListelement)
{
    jint jRet= JNI_ERROR ;

    jRet = GetIPAddressListForIPProvisioning(env, jListType, jAddressList,jStartIdx, jListelement);

    return jRet;
}

/*****************************************************************************
* Function Name : com_nds_core_ip_shutdown().
* Descriptio        : Clears up the data and closes all active sessions when the
*                   VM engine is shut down.Called by platform code on shutdown
* Parameters        : None.
* Changes       :
* Returns           : None.
*****************************************************************************/
void com_nds_core_ip_shutdown( void )
{
    SERVER_STATUS_LISTENER_LIST_ENTRY *cur_ptr = fFileListHead;

        /*  clear all the cached java OCT callback objects used for callback*/
    OCTEventCallbackObj     = 0;
    OCTEventCallbackMeth    = NULL;
    APPMGRIPInvokeOperation(APPMGR_CB_IP_OCT_EVENT_HANDLER,NULL);

        /*  clear all the cached java OIG callback objects used for callback*/
    OIGEventCallbackObj     = 0;
    OIGEventCallbackMeth    = NULL;
    APPMGRIPInvokeOperation(APPMGR_CB_OIG_EVENT_HANDLER, NULL);

        /*  clear all the cached java RecoverNetwork callback objects used for callback*/
    f_RecoverNwStatusCallbackObj  = 0;
    f_RecoverNwStatusCallbackMeth = NULL;

    gEnv = NULL;
    /*remove server status listener*/
    while (fFileListHead != NULL)
    {
        cur_ptr = fFileListHead;
        fFileListHead = fFileListHead->next;
        PDfree(cur_ptr);
    }
    if (fFileListHead == NULL)
    {
        APPMGRIPInvokeOperation(APPMGR_CB_SERVER_STATUS_HANDLER, NULL);
    }
    RemoveIpRequestHandlerList();
    APPMGRIPInvokeOperation(APPMGR_CB_PING_REQUEST_STATUS_HANDLER, NULL);
    APPMGRIPInvokeOperation(APPMGR_CB_NAME_RESOLUTION_REQUEST_STATUS_HANDLER, NULL);
}

/*****************************************************************************
* Function Name :   natGetIPConnectionStatus
* Description   :   Get the IP Connection status
* Parameters    :   NONE
* Changes       :
* Returns       :   int
*****************************************************************************/
NATEXPORT jint NATCALL NATIP_natGetIPConnectionStatus(NatEnv* env, jclass thisClass)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    APPMGR_CB_IP_CONNECTION_STATUS data = {0};

    if (env != NULL)
    {
        status = APPMGRIPInvokeOperation(APPMGR_CB_GET_IP_CONNECTION_STATUS, (void *)&data);
        if (OK == status)
        {
            jRet = (jint)data.ip_connection_status;
        }
    }
    return jRet;
}

/*****************************************************************************
* Function Name :   natGetMulticastGroupAddress
* Description   :   Get the IP Connection status
* Parameters    :   NONE
* Changes       :
* Returns       :   int
*****************************************************************************/
NATEXPORT jint NATCALL NATIP_natGetMulticastGroupAddress(NatEnv* env, jclass thisClass, jint jConnectionType, jint jStreamType, jobject jInfoObject)
{
    jint jRet = JNI_ERROR;
    STATUS status = ERROR;
    #ifdef FEATURE_STANDARD_JNI
        jobject jObjPtr = NULLVAL;
        typedef jobject JNI_MULTICAST_INFO_REF ;
    #else
        JNI_MULTICAST_INFO *jObjPtr;
        typedef JNI_MULTICAST_INFO* JNI_MULTICAST_INFO_REF ;
    #endif
    APPMGR_CB_MULTICAST_GROUP_ADDRESS data = {0,0,{{0}, 0}};
    jbyteArray temp_ipAddress =0;

    if (env != NULL)
    {
        jObjPtr = (JNI_MULTICAST_INFO_REF)NAT_GET_OBJREF(env, jInfoObject);

        if (jObjPtr != NULLVAL)
        {
            data.stream_type = (int)jStreamType;
            data.connection_type = (int)jConnectionType;
            status = APPMGRIPInvokeOperation(APPMGR_CB_GET_MULTICAST_GROUP_ADDRESS, (void *)&data);
            if (OK == status)
            {
             NAT_SET_INT(env, jObjPtr, port, data.ip_address_and_port.port);

                if (data.ip_address_and_port.ipaddr.type == IPV4_ADDRESS_TYPE)
                {
                    temp_ipAddress = JavaByteArrayFromCDataArray((void *)env, (UBYTE *)&(data.ip_address_and_port.ipaddr.address.IPv4_Address), IPv4_ADDRESS_LENGTH);
                    jObjPtr = (JNI_MULTICAST_INFO_REF)NAT_GET_OBJREF(env, jInfoObject);

                        if (jObjPtr != NULLVAL)
                        {
                            NAT_SET_OBJECT(env, jObjPtr, ipAddress, "[B", temp_ipAddress);
                        }
                }
                else if (data.ip_address_and_port.ipaddr.type == IPV6_ADDRESS_TYPE)
                {
                    temp_ipAddress = JavaByteArrayFromCByteArray((void *)env, (UBYTE *)&(data.ip_address_and_port.ipaddr.address.IPv6_Address[0]));
                    jObjPtr = (JNI_MULTICAST_INFO_REF)NAT_GET_OBJREF(env, jInfoObject);

                        if (jObjPtr != NULLVAL)
                        {
                            NAT_SET_OBJECT(env, jObjPtr, ipAddress, "[B", temp_ipAddress);
                        }
                }
                jRet = JNI_OK;
            }
        }
    }
    return jRet;
}

NATEXPORT jint NATCALL NATIP_natSendPingRequest(_in_ NatEnv *env,
                                                   _in_ jobject jPingReqObj)
{
    STATUS status = ERROR;
    JNI_PING_REQUEST_OBJREF jni_ping_req = NULLVAL;
    APPMGR_CB_PING_REQUEST request = {{0},0};

    if ((env != NULL) && (jPingReqObj != 0))
    {
        status =  DeSerializePingRequest(env, jPingReqObj, &request);
        if(status == OK)
        {
            status = APPMGRIPInvokeOperation(APPMGR_CB_SEND_PING_REQUEST, (void *)&request);
        }

        if(status == OK)
        {
            jni_ping_req = (JNI_PING_REQUEST_OBJREF)NAT_GET_OBJREF(env, jPingReqObj);
            if(jni_ping_req != NULLVAL)
            {
                NAT_SET_INT(env, jni_ping_req, requestHandle, (jint)request.request_handle);

                status = AddToIpRequestList( env, jPingReqObj, IP_REQUEST_TYPE_PING,
                    request.request_handle);
            }
            else
            {
                status = ERROR;
            }
        }
    }
    return  (status == OK) ? JNI_OK : JNI_ERROR;
}
NATEXPORT jint NATCALL NATIP_natCancelPingRequest(_in_ NatEnv *env,
                                                   _in_ jobject jPingReqObj)
{
    jint jRet = JNI_ERROR;
    JNI_PING_REQUEST_OBJREF jni_ping_req = NULLVAL;

    if((env != NULL) && (jPingReqObj != 0))
    {
        jni_ping_req = (JNI_PING_REQUEST_OBJREF)NAT_GET_OBJREF(env, jPingReqObj);
        if(jni_ping_req != NULLVAL)
        {
            RemoveIpRequestHandlerEntry((ULONG)NAT_GET_INT(env, jni_ping_req, requestHandle),
                IP_REQUEST_TYPE_PING);
            jRet = JNI_OK;
        }
    }
    return jRet;
}
NATEXPORT jint NATCALL NATIP_natSendNameResolutionRequest(_in_ NatEnv *env,
                                                   _in_ jobject jNameResReqObj)
{
    STATUS status = ERROR;
    JNI_NAME_RESOLUTION_REQUEST_OBJREF jni_name_res_req = NULLVAL;
    APPMGR_CB_NAME_RESOLUTION_REQUEST request = {{0},0};

    if ((env != NULL) && (jNameResReqObj != 0))
    {
        status =  DeSerializeNameResolutionRequest(env, jNameResReqObj, &request);
        if(status == OK)
        {
            status = APPMGRIPInvokeOperation(APPMGR_CB_SEND_NAME_RESOLUTION_REQUEST, (void *)&request);
        }

        if(status == OK)
        {
            jni_name_res_req = (JNI_NAME_RESOLUTION_REQUEST_OBJREF)NAT_GET_OBJREF(env, jNameResReqObj);
            if(jni_name_res_req != NULLVAL)
            {
                NAT_SET_INT(env, jni_name_res_req, requestHandle, (jint)request.request_handle);

                status =  AddToIpRequestList(env,jNameResReqObj,IP_REQUEST_TYPE_NAME_RESOLUTION,
                    request.request_handle);
            }
            else
            {
                status = ERROR;
            }
        }
    }
    return (status == OK) ? JNI_OK : JNI_ERROR;
}

NATEXPORT void NATCALL NATIP_natGetNameResolutionRequestStatus(_in_ NatEnv *env,
                                                    _in_ jobject jNameResReqObj)
{
    STATUS status = ERROR;
    jint jRet = JNI_ERROR;
    JNI_NAME_RESOLUTION_RESPONSE_EVENT_OBJREF jni_resp_info = NULLVAL;
    JNI_NAME_RESOLUTION_REQUEST_OBJREF jni_request = NULLVAL;
    APPMGR_CB_NAME_RESOLUTION_REQUEST request = {{0},0};
    if((env != NULL) && (jNameResReqObj != 0))
    {
        status =  DeSerializeNameResolutionRequest(env, jNameResReqObj, &request);
        if(status == OK)
        {
            status = APPMGRIPInvokeOperation(APPMGR_CB_SEND_NAME_RESOLUTION_REQUEST, (void *)&request);

            jni_request = (JNI_NAME_RESOLUTION_REQUEST_OBJREF)NAT_GET_OBJREF(env, jNameResReqObj);
            jni_resp_info = (JNI_NAME_RESOLUTION_RESPONSE_EVENT_OBJREF)NAT_GET_OBJREF(env,
                NAT_GET_OBJECT(env, jni_request, responseEvent, "Lcom/nds/core/ip/NameResolutionResponseEvent;"));
            jRet = (OK == status)? NAME_RESOLUTION_STATUS_SUCCESS : NAME_RESOLUTION_STATUS_FAILURE;
            if(jni_resp_info != NULLVAL)
            {
                NAT_SET_OBJECT(env, jni_resp_info, requestor, "Lcom/nds/core/ip/NameResolutionRequest;", jNameResReqObj);
                NAT_SET_INT(env, jni_resp_info, status, jRet);
            }
        }
    }
}

NATEXPORT jint NATCALL NATIP_natCancelNameResolutionRequest(_in_ NatEnv *env,
                                                   _in_ jobject jNameResReqObj)
{
    jint jRet = JNI_ERROR;
    JNI_NAME_RESOLUTION_REQUEST_OBJREF jni_name_res_req = NULLVAL;

    if((env != NULL) && (jNameResReqObj != 0))
    {
        jni_name_res_req = (JNI_NAME_RESOLUTION_REQUEST_OBJREF)NAT_GET_OBJREF(env, jNameResReqObj);
        if(jni_name_res_req != NULLVAL)
        {
            RemoveIpRequestHandlerEntry((ULONG)NAT_GET_INT(env, jni_name_res_req, requestHandle),IP_REQUEST_TYPE_NAME_RESOLUTION);
            jRet = JNI_OK;
        }
    }
    return jRet;
}

NATEXPORT jint NATCALL NATIP_natRecoverNetwork(NatEnv* env, jclass thisClass, jobject jObjRecoverNwHandler)
{
     NAT_CLASSREF clsp = NULL;
     i16 firstMethodIndx = 0;
     STATUS status = ERROR;
     jint jRet = JNI_ERROR;

     if ((env == NULL) || (jObjRecoverNwHandler == 0))
     {
         if(f_RecoverNwStatusCallbackObj!= 0)
         {
             NAT_CLEAR_PERSIST_OBJECT(env, f_RecoverNwStatusCallbackObj);
         }
         f_RecoverNwStatusCallbackObj= 0;
         f_RecoverNwStatusCallbackMeth= NULLVAL;
     }
     else
     {
         clsp = NAT_GET_OBJCLASSREF(env, jObjRecoverNwHandler);
         if(clsp != NULLVAL)
         {
             f_RecoverNwStatusCallbackObj = jObjRecoverNwHandler;
#ifndef FEATURE_STANDARD_JNI
             firstMethodIndx = clsp->first_method_index;
#endif
             f_RecoverNwStatusCallbackMeth = NAT_GET_METHOD(env, clsp, firstMethodIndx, "notifyRecoverNetworkStatus", "()V");
             f_RecoverNwStatusCallbackObj = NAT_SET_PERSIST_OBJECT(env, f_RecoverNwStatusCallbackObj);
             gEnv = env;
             status = ENGAPIIPRecoverNetwork(NotifyJava_RecoverNetworkStatusHandler);
             if(OK == status)
             {
                jRet = JNI_OK;
             }
         }
     }
     return jRet;
}

static STATUS DeSerializePingRequest(_in_ NatEnv *env, _in_ jobject jPingReqObj,
    _out_ APPMGR_CB_PING_REQUEST *ping_request)
{

    JNI_PING_REQUEST_OBJREF jni_ping_req = NULLVAL;
    STATUS status = ERROR;
    jni_ping_req = (JNI_PING_REQUEST_OBJREF)NAT_GET_OBJREF(env, jPingReqObj);

    if(jni_ping_req != NULLVAL)
    {

        ping_request->max_retries = NAT_GET_INT(env, jni_ping_req, numOfRetry);
        ping_request->timeout = NAT_GET_INT(env, jni_ping_req, timeout);
        ping_request->request_handle = NAT_GET_INT(env, jni_ping_req, requestHandle);
        ping_request->network_device_type = NAT_GET_INT(env, jni_ping_req, deviceType);

        JavaStringToCUBYTEArray(env,NAT_GET_OBJECT(env, jni_ping_req, address, "Ljava/lang/String;"),
            ping_request->address, URL_SIZE);
        status = OK;
    }
    return status;
}

static STATUS DeSerializeNameResolutionRequest(_in_ NatEnv *env, _in_ jobject jNameResReqObj,
    _out_ APPMGR_CB_NAME_RESOLUTION_REQUEST *name_res_request)
{
    JNI_NAME_RESOLUTION_REQUEST_OBJREF jni_name_res_req = NULLVAL;
    STATUS status = ERROR;

    jni_name_res_req = (JNI_NAME_RESOLUTION_REQUEST_OBJREF)NAT_GET_OBJREF(env, jNameResReqObj);

    if(jni_name_res_req != NULLVAL)
    {
        name_res_request->request_type = NAT_GET_INT(env, jni_name_res_req, requestType);
        name_res_request->look_in_cache = NAT_GET_INT(env, jni_name_res_req, lookInCache);
        JavaStringToCUBYTEArray(env, NAT_GET_OBJECT(env, jni_name_res_req, name, "Ljava/lang/String;"),
            name_res_request->name, URL_SIZE);

       status = OK;
    }
    return status;
}

static STATUS AddToIpRequestList(_in_ NatEnv *env, _in_ jobject jIpReqObj,
                _in_ IP_REQUEST_TYPE ip_req_type ,_in_ ULONG req_handle)
{
    NAT_CLASSREF clsp = NULL;
    STATUS status = OK;
    JNI_NAME_RESOLUTION_REQUEST_OBJREF jni_name_res_request = NULLVAL;
    JNI_PING_REQUEST_OBJREF jni_ping_request = NULLVAL;
    IP_REQUEST_LIST_ENTRY *handler_list_entry = NULL;
    jobject ip_req_obj = 0;

    if(env != NULL)
    {
        /* Check whether there is an entry for this request object in
           the list or not. */
        handler_list_entry =
        GetIpRequestHandlerEntry(req_handle, &f_ip_req_list_head, ip_req_type);


        if (handler_list_entry == NULL)
        {
            /* Entry not found, hence add a new entry in the list. */
            handler_list_entry = (IP_REQUEST_LIST_ENTRY *)APIMalloc(sizeof(IP_REQUEST_LIST_ENTRY));
            if (handler_list_entry != NULL)
            {
                memset(handler_list_entry, 0,
                    (sizeof(IP_REQUEST_LIST_ENTRY)));
                handler_list_entry->req_type = ip_req_type;
                handler_list_entry->jRequestObj = jIpReqObj;
                handler_list_entry->request_handle = req_handle;
                handler_list_entry->cb_env = env;
                if(ip_req_type == IP_REQUEST_TYPE_NAME_RESOLUTION)
                {
                    jni_name_res_request = (JNI_NAME_RESOLUTION_REQUEST_OBJREF)NAT_GET_OBJREF(env, jIpReqObj);
                    if(jni_name_res_request != NULLVAL)
                    {
                        ip_req_obj = NAT_GET_OBJECT(env, jni_name_res_request,
                            handler, "Lcom/nds/core/ip/NameResolutionRequestImpl$NameResolutionRequestHandler;");
                        clsp = NAT_GET_OBJCLASSREF(env, ip_req_obj);
                    }
                }else if(ip_req_type == IP_REQUEST_TYPE_PING)
                {
                    jni_ping_request= (JNI_PING_REQUEST_OBJREF)NAT_GET_OBJREF(env, jIpReqObj);
                    if(jni_ping_request != NULLVAL)
                    {
                        ip_req_obj = NAT_GET_OBJECT(env, jni_ping_request,
                            handler, "Lcom/nds/core/ip/PingRequestImpl$PingRequestHandler;");
                        clsp = NAT_GET_OBJCLASSREF(env, ip_req_obj);
                    }
                }
                if(clsp != NULL)
                {
                    handler_list_entry->notify_status_methp = NAT_GET_METHOD(env,
                        clsp, clsp->first_method_index, "requestHandler", "(I)V");
                    NAT_SET_PERSIST_OBJECT((Globals *)env, ip_req_obj);
                }

                if (f_ip_req_list_head == NULL)
                {
                    handler_list_entry->next = NULL;
                }
                else
                {
                    handler_list_entry->next = f_ip_req_list_head;
                }
                f_ip_req_list_head = handler_list_entry;

                if( FALSE == IsListenerRegistered( &f_ip_req_list_head,ip_req_type))
                {
                    if(ip_req_type == IP_REQUEST_TYPE_NAME_RESOLUTION)
                    {
                        APPMGRIPInvokeOperation(APPMGR_CB_NAME_RESOLUTION_REQUEST_STATUS_HANDLER,
                            (void*) &(NotifyJava_NameResolutionRequestStatus));
                    }
                    else
                    {
                        APPMGRIPInvokeOperation(APPMGR_CB_PING_REQUEST_STATUS_HANDLER,
                            (void*) &(NotifyJava_PingRequestStatus));
                    }
                }
            }
            else
            {
                status = ERROR;
            }
        }
    }

    return status;
}

static BOOLEAN IsListenerRegistered(_in_ IP_REQUEST_LIST_ENTRY **list_head,
                _in_ IP_REQUEST_TYPE req_type)
{
    USHORT count = 0;
    BOOLEAN ret = TRUE;
    IP_REQUEST_LIST_ENTRY *list_entry = NULL;
    if(list_head != NULL)
    {

        list_entry = *list_head;

        while(list_entry != NULL)
        {
            if(list_entry->req_type == req_type)
            {
                count++;
            }
            list_entry = list_entry->next;
        }
    }
    ret = (count == 1)?FALSE:TRUE;
    return ret;
}

static IP_REQUEST_LIST_ENTRY* GetIpRequestHandlerEntry(
    _in_ ULONG request_handle,
    _in_ IP_REQUEST_LIST_ENTRY **handlers_head, _in_ IP_REQUEST_TYPE req_type)
{
    IP_REQUEST_LIST_ENTRY *notification_handler = NULL;

    if (handlers_head == NULL)
    {
        return NULL;
    }

    notification_handler = *handlers_head;

    /* Find the linked list entry that relates to this Search Session Handle. */
    while (notification_handler != NULL)
    {
        if ((notification_handler->request_handle == request_handle) && (notification_handler->req_type == req_type))
        {
            break;
        }
        notification_handler = notification_handler->next;
    }

    return notification_handler;
}

static void RemoveIpRequestHandlerEntry(_in_ ULONG request_handle ,_in_ IP_REQUEST_TYPE req_type)
{
    IP_REQUEST_LIST_ENTRY *notification_handler_entry = f_ip_req_list_head;
    IP_REQUEST_LIST_ENTRY *prev_handler_entry = NULL;

    JNI_PING_REQUEST_OBJREF jni_ping_request = NULLVAL;
    JNI_NAME_RESOLUTION_REQUEST_OBJREF jni_request_obj = NULLVAL;

    /* Remove this listener from the linked list */
    while (notification_handler_entry != NULL)
    {
        if ((notification_handler_entry->request_handle == request_handle) && (notification_handler_entry->req_type == req_type))
        {
            if (notification_handler_entry == f_ip_req_list_head)
            {
                /* reset the head of the linked-list */
                f_ip_req_list_head = notification_handler_entry->next;
            }
            else
            {
                /* re-link the list around the node being removed */
                if (prev_handler_entry != NULL)
                {
                    prev_handler_entry->next = notification_handler_entry->next;
                }
            }

            if(req_type == IP_REQUEST_TYPE_NAME_RESOLUTION)
            {
                jni_request_obj = (JNI_NAME_RESOLUTION_REQUEST_OBJREF) NAT_GET_OBJREF(notification_handler_entry->cb_env,
                    notification_handler_entry->jRequestObj);

                if (jni_request_obj != NULLVAL)
                {
                    NAT_CLEAR_PERSIST_OBJECT(notification_handler_entry->cb_env,
                        NAT_GET_OBJECT(notification_handler_entry->cb_env, jni_request_obj, handler,
                        "Lcom/nds/core/ip/NameResolutionRequestImpl$NameResolutionRequestHandler;"));
                }
            }
            else
            {
                if(req_type == IP_REQUEST_TYPE_PING)
                {
                    jni_ping_request = (JNI_PING_REQUEST_OBJREF) NAT_GET_OBJREF(notification_handler_entry->cb_env,
                                                    notification_handler_entry->jRequestObj);
                    if(jni_ping_request != NULLVAL)
                    {
                        NAT_CLEAR_PERSIST_OBJECT(notification_handler_entry->cb_env,
                            NAT_GET_OBJECT(notification_handler_entry->cb_env, jni_ping_request, handler,
                            "Lcom/nds/core/ip/PingRequestImpl$PingRequestHandler;"));
                    }
                }
            }
            APIFree(notification_handler_entry);
            notification_handler_entry = NULL;
            break;  /* from while */
        }
        prev_handler_entry = notification_handler_entry;
        notification_handler_entry = notification_handler_entry->next;
    }

    if(FALSE == IsListenerDeregistered(&f_ip_req_list_head, req_type))
    {
        switch(req_type)
        {
        case IP_REQUEST_TYPE_NAME_RESOLUTION:
            APPMGRIPInvokeOperation(APPMGR_CB_NAME_RESOLUTION_REQUEST_STATUS_HANDLER, NULL);
            break;
        case IP_REQUEST_TYPE_PING:
            APPMGRIPInvokeOperation(APPMGR_CB_PING_REQUEST_STATUS_HANDLER, NULL);
            break;
        default:
            break;
        }
    }
    return;
}

static BOOLEAN IsListenerDeregistered(_in_ IP_REQUEST_LIST_ENTRY **list_head,
                _in_ IP_REQUEST_TYPE req_type)
{
    USHORT count = 0;
    IP_REQUEST_LIST_ENTRY *list_entry = NULL;
    BOOLEAN ret = TRUE;
    if(list_head != NULL)
    {
        list_entry = *list_head;
        while(list_entry != NULL)
        {
            if(list_entry->req_type == req_type)
            {
                count++;
            }
            list_entry = list_entry->next;
        }
    }
    ret = (count == 0)?FALSE:TRUE;
    return ret;
}

static void RemoveIpRequestHandlerList(void)
{
    IP_REQUEST_LIST_ENTRY *notification_handler_entry = NULL;
    JNI_NAME_RESOLUTION_REQUEST_OBJREF jni_request_obj = NULLVAL;
    JNI_PING_REQUEST_OBJREF jni_ping_request = NULLVAL;

    notification_handler_entry = f_ip_req_list_head;
    while (notification_handler_entry != NULL)
    {
        /* reset the head of the linked-list */
        f_ip_req_list_head = notification_handler_entry->next;

        if(notification_handler_entry->req_type == IP_REQUEST_TYPE_NAME_RESOLUTION)
        {
            jni_request_obj = (JNI_NAME_RESOLUTION_REQUEST_OBJREF)NAT_GET_OBJREF(notification_handler_entry->cb_env,
                notification_handler_entry->jRequestObj);
                if (jni_request_obj != NULLVAL)
                {
                    NAT_CLEAR_PERSIST_OBJECT(notification_handler_entry->cb_env,
                        NAT_GET_OBJECT(notification_handler_entry->cb_env, jni_request_obj, handler,
                        "Lcom/nds/core/ip/NameResolutionRequestImpl$NameResolutionRequestHandler;"));
                }
        }
        else
        {
            if(notification_handler_entry->req_type == IP_REQUEST_TYPE_PING)
            {
                jni_ping_request = (JNI_PING_REQUEST_OBJREF) NAT_GET_OBJREF(notification_handler_entry->cb_env,
                                                notification_handler_entry->jRequestObj);
                if(jni_ping_request != NULLVAL)
                {
                    NAT_CLEAR_PERSIST_OBJECT(notification_handler_entry->cb_env,
                        NAT_GET_OBJECT(notification_handler_entry->cb_env, jni_ping_request, handler,
                        "Lcom/nds/core/ip/PingRequestImpl$PingRequestHandler;"));
                }
            }
        }

        APIFree(notification_handler_entry);
        notification_handler_entry = f_ip_req_list_head;
    }

    return;
}
#endif /* FEATURE_IP_SUPPORT */

/*END OF FILE*/


