/******************************************************************************
*           Copyright (c) 2008       : NDS - News Digital Systems           
*                                                                             
*            P R O P R I E T A R Y       C O N F I D E N T I A L              
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       
* without whose prior written permission its contents must not be published,  
* adapted or reproduced in any form or disclosed or issued to any third party.
*******************************************************************************
*                                                                             
*  Project Name         :  VMEngine                                          
*  Task/Module Name     :  Native part of IP manager module                  
*  File Name            :  natip.h                                            
*  Author               :  SHIV KEDIA                                          
*  Originated           :                                                     
*                                                                             
*  Description          :  Interface to deal with IP Manager                  
*                                                                        
*                                                                            
*******************************************************************************
*                                                                             
*  Last Modification  (Ref. PVCS for Modification History)                    
*  -------------------------------------------------------                    
******************************************************************************/

#ifndef _NAT_NATIP_H_
#define _NAT_NATIP_H_

typedef struct 
    _JNI_IPADDRESS
    {
        jbyteArray ipAddress;
        jint       Addresstype;
    } JNI_IPADDRESS;

typedef struct 
    _JNI_IPDIAGNOSTICS
    {
        jint       nwDevType;
    } JNI_IPDIAGNOSTICS;

typedef struct 
    _JNI_EXTENDED_SERVER_INFO
    {
        jbyteArray ipAddress;
        jint       port;
    } JNI_EXTENDED_SERVER_INFO;


typedef struct 
    _JNI_SERVER_INFO_FILTER
    {
	    jint serverType;
    } JNI_SERVER_INFO_FILTER;

typedef struct 
    _JNI_SERVER_INFORMATION
    {
        jobject   serverStatusHandler;
        jstring    protocol;
        jstring    hostName;
        jstring    userInfo;
        jstring     serverIPAddress;
        jint        timeOut;
        jint        retries;
        jint        portNumber;
    } JNI_SERVER_INFORMATION;

typedef struct
    _JNI_NAME_RESOLUTION_REQUEST
    {
        jobject     reqListener;
        jobject     handler;
        jobject     responseEvent;
        jstring     name;
        jint        requestType;
        jint        lookInCache;
        jint        requestHandle;
    } JNI_NAME_RESOLUTION_REQUEST;

typedef struct
    _JNI_PING_REQUEST
    {
        jobject     reqListener;
        jobject     handler;
        jstring     address;
        jint        timeout;
        jint        numOfRetry;
        jint        requestHandle;
        jint        deviceType;
    } JNI_PING_REQUEST;


typedef struct
    _JNI_IP_PROVISION_INFO
    {
        jstring     resPath;
        jbyteArray  operatorId;
        jint        regionId;
    }JNI_IP_PROVISION_INFO;

typedef struct 
    _JNI_OIG_REQUEST_INFORMATION
    {
        jstring    requestQuery;
        jstring    url;
        jlong      timeout;
        jint        requestTag;
        jint        retries;
        jint        protocolType;
    } JNI_OIG_REQUEST_INFORMATION;

typedef struct
    _JNI_OIG_RESPONSE_INFORMATION
    {
        jbyteArray  responseBuffer;
        jint        requestTag;
    } JNI_OIG_RESPONSE_INFORMATION;

/* Represents Error Info Object of Java Layer */
typedef struct 
    _JNI_DIAG_ERROR_INFO
    {
        jint  errorCode;
        jint  errorTime;
    } JNI_DIAG_ERROR_INFO;

typedef struct 
    _JNI_NAME_RESOLUTION_RESPONSE_EVENT
    {
        jobject  requestor;
        jint     status;
    }JNI_NAME_RESOLUTION_RESPONSE_EVENT;

#ifndef FEATURE_STANDARD_JNI 
	typedef	JNI_SERVER_INFO_FILTER * JNI_SERVER_INFO_FILTER_OBJREF;
	typedef JNI_SERVER_INFORMATION * JNI_SERVER_INFORMATION_OBJREF;
	typedef JNI_DIAG_ERROR_INFO *  JNI_DIAG_ERROR_INFO_OBJREF;
	typedef JNI_IP_PROVISION_INFO * JNI_IP_PROVISION_INFO_OBJREF;
	typedef JNI_EXTENDED_SERVER_INFO * JNI_EXTENDED_SERVER_INFO_OBJREF;
	typedef JNI_OIG_REQUEST_INFORMATION * JNI_OIG_REQUEST_INFORMATION_OBJREF;
	typedef JNI_OIG_RESPONSE_INFORMATION * JNI_OIG_RESPONSE_INFORMATION_OBJREF;
	typedef JNI_IPADDRESS * JNI_IPADDRESS_OBJREF;
	typedef JNI_NAME_RESOLUTION_RESPONSE_EVENT * JNI_NAME_RESOLUTION_RESPONSE_EVENT_OBJREF;
	typedef JNI_NAME_RESOLUTION_REQUEST * JNI_NAME_RESOLUTION_REQUEST_OBJREF;
	typedef JNI_PING_REQUEST * JNI_PING_REQUEST_OBJREF;
	typedef JNI_IPDIAGNOSTICS * JNI_IPDIAGNOSTICS_OBJREF;
	
#else
	typedef jobject JNI_SERVER_INFO_FILTER_OBJREF;
	typedef jobject JNI_SERVER_INFORMATION_OBJREF;
	typedef jobject JNI_DIAG_ERROR_INFO_OBJREF;
	typedef jobject JNI_IP_PROVISION_INFO_OBJREF;
	typedef jobject JNI_EXTENDED_SERVER_INFO_OBJREF;
	typedef jobject JNI_OIG_REQUEST_INFORMATION_OBJREF;
	typedef jobject JNI_OIG_RESPONSE_INFORMATION_OBJREF;
	typedef jobject JNI_IPADDRESS_OBJREF;
	typedef jobject JNI_NAME_RESOLUTION_RESPONSE_EVENT_OBJREF;
	typedef jobject JNI_NAME_RESOLUTION_REQUEST_OBJREF;
	typedef jobject JNI_PING_REQUEST_OBJREF;
	typedef jobject JNI_IPDIAGNOSTICS_OBJREF;
#endif 
/* OIG Request native calls */
#define NATIP_natOIGSendRequest \
        Java_com_nds_core_ip_IPRequestImpl_natOIGSendRequest

#define NATIP_natSetOIGRequestStatusEventCallback \
        Java_com_nds_core_ip_IPManagerImpl_natSetOIGRequestStatusEventCallback

/* Register a callback for OIG Request Status event */
#define NATIP_natOIGCancelRequest \
        Java_com_nds_core_ip_IPRequestImpl_natOIGCancelRequest

#define NATIP_natGetOIGResponseData \
        Java_com_nds_core_ip_IPResponseImpl_natGetOIGResponseData
    
/* Register a callback for OCT update event */
#define NATIP_natSetOCTEventCallback \
        Java_com_nds_core_ip_IPManagerImpl_natSetOCTEventCallback

/* IP Diagnostics information native calls*/
#define NATIP_natGetIPAddress \
        Java_com_nds_core_ip_IPDiagnosticsImpl_natGetIPAddress
        
#define NATIP_natGetPhysicalAddress \
        Java_com_nds_core_ip_IPDiagnosticsImpl_natGetPhysicalAddress
        
#define NATIP_natGetPacketsCount \
        Java_com_nds_core_ip_IPDiagnosticsImpl_natGetPacketsCount

#define NATIP_natSetDiagnosticsErrorInfo \
        Java_com_nds_core_ip_ErrorInfoImpl_natSetDiagnosticsErrorInfo

/*IP Diagnostics Error Info List */
#define NATIP_natCreateDiagErrorInfoListCache \
        Java_com_nds_core_ip_ErrorInfoListImpl_natCreateDiagErrorInfoListCache

#define NATIP_natGetDiagErrorInfoList \
        Java_com_nds_core_ip_ErrorInfoListImpl_natGetDiagErrorInfoList

#define NATIP_natDestoryDiagErrorInfoListCache \
        Java_com_nds_core_ip_ErrorInfoListImpl_natDestoryDiagErrorInfoListCache

/*InetAddress List*/
#define NATIP_natCreateIPAddressListCache \
        Java_com_nds_core_ip_InetAddressListImpl_natCreateIPAddressListCache
    
#define NATIP_natGetIPAddressList \
        Java_com_nds_core_ip_InetAddressListImpl_natGetIPAddressList

/*Server info list native call*/
#define NATIP_natCreateServerInfoListCache \
        Java_com_nds_core_ip_ServerInfoListImpl_natCreateServerInfoListCache

#define NATIP_natGetServerInfoList \
        Java_com_nds_core_ip_ServerInfoListImpl_natGetServerInfoList

#define NATIP_natDestoryServerInfoListCache \
        Java_com_nds_core_ip_ServerInfoListImpl_natDestoryServerInfoListCache
    
#define NATIP_natGetConfigurationFileName \
        Java_com_nds_core_ip_IPDiagnosticsImpl_natGetConfigurationFileName

#define NATIP_natGetNetworkInterfaceName \
        Java_com_nds_core_ip_NetworkInterfaceInfoImpl_natGetNetworkInterfaceName

#define NATIP_natGetIPProvisionInfo \
        Java_com_nds_core_ip_IPProvisionInfoImpl_natGetIPProvisionInfo

#define NATIP_natAddServerStatusListener \
        Java_com_nds_core_ip_ServerInfoImpl_natAddServerStatusListener

#define NATIP_natEnquireServerStatus  \
        Java_com_nds_core_ip_ServerInfoImpl_natEnquireServerStatus

#define NATIP_natRemoveServerStatusListener \
        Java_com_nds_core_ip_ServerInfoImpl_natRemoveServerStatusListener

#define NATIP_natCreateExtendedServerInfoListCache \
        Java_com_nds_core_ip_ExtendedServerInfoListImpl_natCreateExtendedServerInfoListCache

#define NATIP_natDestoryExtendedServerInfoListCache \
        Java_com_nds_core_ip_ExtendedServerInfoListImpl_natDestoryExtendedServerInfoListCache

#define NATIP_natGetExtendedServerInfoList  \
        Java_com_nds_core_ip_ExtendedServerInfoListImpl_natGetExtendedServerInfoList

#define NATIP_natGetIPConnectionStatus  \
        Java_com_nds_core_ip_IPDiagnosticsImpl_natGetIPConnectionStatus

#define NATIP_natGetMulticastGroupAddress \
        Java_com_nds_core_ip_IPDiagnosticsImpl_natGetMulticastGroupAddress

#define NATIP_natSendPingRequest \
        Java_com_nds_core_ip_PingRequestImpl_natSendPingRequest

#define NATIP_natCancelPingRequest \
        Java_com_nds_core_ip_PingRequestImpl_natCancelPingRequest


#define NATIP_natSendNameResolutionRequest \
        Java_com_nds_core_ip_NameResolutionRequestImpl_natSendNameResolutionRequest

#define NATIP_natCancelNameResolutionRequest \
        Java_com_nds_core_ip_NameResolutionRequestImpl_natCancelNameResolutionRequest

#define NATIP_natGetNameResolutionRequestStatus \
        Java_com_nds_core_ip_NameResolutionRequestImpl_natGetNameResolutionRequestStatus

#define NATIP_natRecoverNetwork \
        Java_com_nds_core_ip_IPManagerImpl_natRecoverNetwork

#endif /*  _NAT_NATIP_H_ */