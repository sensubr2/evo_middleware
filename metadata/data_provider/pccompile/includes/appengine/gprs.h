/******************************************************************************
*           Copyright (c) 2011       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  GPRS information module                             *
*  File Name           :  gprs.h                                              *
*  Author              :  Akil R                                              *
*  Originated          :                                                      *
*  Description         :  This module interacts with Core and application for *
*                         GPRS information                                    *
*******************************************************************************/
#ifdef FEATURE_GPRS_PROXIMITY
#include "api_gprsmm.h"

#ifndef _GPRS_H_
#define _GPRS_H_
#endif

#define GET_ULONG_FROM_BYTE_ARRAY(des,src)\
    des = (((ULONG)src[3]) << 24) | \
    (((ULONG)src[2]) << 16) | \
    (((ULONG)src[1]) << 8) | \
    ((ULONG)src[0]);

/* EV_CA_MIDDLEWARE_PROBLEM specific  mask*/
#define GSMID_MISMATCH_MASK                 (0x0001)
#define STATION_LIST_MISMATCH_MASK          (0x0002)
#define STATION_LIST_EMPTY_MASK             (0x0004)
#define GPRSM_SIGNATURE_CHECK_FAILED_MASK   (0x0008)

/* Reason Code are Mapped to GPRS Exception Class*/
typedef enum _REASON_CODE
{
    REASON_CODE_NONE,
    REASON_CODE_OPERATION_FAILED,
    REASON_CODE_DEVICE_INACTIVE,
    REASON_CODE_DEVICE_STATE_UNKNOWN,
    REASON_CODE_BASE_STATION_LIST_CREATION_FAILED,
    REASON_CODE_MEMORY_UNAVAILABLE,
    REASON_CODE_COMMIT_FAILED_SCAN_NOT_SUCCESSFUL
}REASON_CODE;

typedef enum _GPRS_MIDDLEWARE_PROBLEM
{
    GSMID_MISMATCH =                41,
    STATION_LIST_MISMATCH =         42,
    STATION_LIST_EMPTY =            43,
    GPRSM_SIGNATURE_CHECK_FAILED =  44
}GPRS_MIDDLEWARE_PROBLEM;

typedef struct _GPRS_DIAGNOSTICS
{
    ULONG imei_number;
    ULONG gprs_sw_version;
    ULONG gprs_module_status;
}GPRS_DIAGNOSTICS;

/*GPRS notification callback*/
typedef void (*NotifyGPRSStatusCallBack)(_in_ ULONG event_description);

/*****************************************************************************
*
* Function Name :   GPRS_EventHandler
* Description   :
* Parameters    :   [ULONG] event Type
*                   [void*] payload which contains the desription of the event.
*
* Returns       :   void
*****************************************************************************/
STATUS GPRS_EventHandler(_in_ ULONG event, _in_ void *payload);

/******************************************************************************
* Function Name :   GPRS_InitGlobals
* Description   :   Initialize all the global vairables of the module
*
* Parameters    :   None
*
* Returns       :   void
******************************************************************************/
void GPRS_InitGlobals(void);

/*****************************************************************************
*
* Function Name :   ENGAPIRegisterGPRSStatusHandler
* Description   :
*
* Parameters    :   NotifyGPRSStatusCallBack NotifyGPRSStatusCallBack handler for GPRS  status
* Returns       :   void
*****************************************************************************/
void ENGAPIRegisterGPRSStatusHandler(_in_ NotifyGPRSStatusCallBack notifyGPRSStatusCallBack);

/*****************************************************************************
*
* Function Name :   ENGAPIGPRSStartScan
* Description   :   Method to start GPRS Scan
*
* Parameters    :  Void
* Returns       :   STATUS OK - if invocation of scan request is successful.
*                   ERROR - if invocation of scan request fails.
*****************************************************************************/
STATUS ENGAPIGPRSStartScan(ULONG* reason_code);

/*****************************************************************************
*
* Function Name :   ENGAPIGPRSGetBaseStationListCount
* Description   :   Method to get the Base Station List Size.
*
* Parameters    :   out : base_station_count
* Returns       :   status -
*****************************************************************************/
STATUS ENGAPIGPRSGetBaseStationListCount(_out_ UBYTE* base_station_count);

/*****************************************************************************
*
* Function Name :   ENGAPIGPRSGetBaseStationList
* Description   :   Method to get the Base Station List retieved from GPRS
*                      during the Last Scan Opration
*
* Parameters    :   Void
* Returns       :   STATUS OK - if invocation of get scan result  is successful.
*                   ERROR - if invocation of get scan result fails.
*****************************************************************************/
STATUS ENGAPIGPRSGetBaseStationList(_in_ UBYTE base_station_count, _out_ UBYTE* result_count, _out_ GPRS_STATION_PROPERTIES *gprs_station_properties);

/*****************************************************************************
*
* Function Name :   ENGAPIGPRSCommitStationList
* Description   :   Method to Commit the Base Station List with Core.
*
* Parameters    :  Void
* Returns       :   STATUS OK - if commit of scan result is successful.
*                    ERROR - if commit  of scan result fails.
*****************************************************************************/
STATUS ENGAPIGPRSCommitStationList(_out_ ULONG* reason_code);

/*****************************************************************************
*
* Function Name :   ENGAPIGPRSSetRemoteServerInfo
* Description   :   Method to Set the Remote Server Info With the Core where the
*                   GPRS Base Station Lsit will be Send to Authentication Sever.
*
* Parameters    :   Void
* Returns       :   STATUS OK - if Server Info is Set Properly.
*                   ERROR - if Server Info is Not Set Properly.
*****************************************************************************/
STATUS ENGAPIGPRSSetRemoteServerInfo(_in_ IP_SETTING_PARAMS* ip_setting_params);

/*****************************************************************************
*
* Function Name :   ENGAPIGPRSGetRemoteServerInfo
* Description   :   Method to Get the Remote Server Info From the NVRAM
*
* Parameters    :   Void
* Returns       :   STATUS OK - if Server Info is Set Properly.
*                   ERROR - if Server Info is Not Set Properly.
*****************************************************************************/
STATUS ENGAPIGPRSGetRemoteServerInfo(_out_ IP_SETTING_PARAMS* ip_setting_param);

/*****************************************************************************
*
* Function Name :   ENGAPIGetGPRSDiagnostics
* Description   :   Method to get the GPRS Module Diagnostics Information.
*
* Parameters    :   Void
* Returns       :   STATUS OK - if Get Diagnostics Properites Success.
*                   ERROR - if Get Diagnostics Properites fails.
*****************************************************************************/
STATUS ENGAPIGetGPRSDiagnostics(_out_ GPRS_DIAGNOSTICS *gprs_properties);

/*****************************************************************************
*
* Function Name :   GPRS_ConfigureServerInfoOnBootup
* Description   :   Fill the IP_SETTING_PARAMS structure from NVRAM and sets this value with core.
*                   Note this API will be called on every boot up.
* Returns       :   OK - On Success
*					ERROR - On Failure
*****************************************************************************/

STATUS GPRS_ConfigureServerInfoOnBootup(void);

#endif /*FEATURE_GPRS_PROXIMITY*/

