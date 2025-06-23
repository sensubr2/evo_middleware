/******************************************************************************
*           Copyright (c) 2011       : NDS -                                  *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  EPGEngine                                           *
*  Task/Module Name    :  Native part of GPRS Module                          *
*  File Name           :  natgprs.h                                           *
*  Author              :  Akil R                                              *
*  Description         :  Native interface to deal with gprs feature          *
*                      :                                                      *
*******************************************************************************/
#ifdef FEATURE_GPRS_PROXIMITY

#ifndef _NAT_GPRS_H_
#define _NAT_GPRS_H_

/*Strcuture for the Base Station Info*/
typedef struct _JNI_BASE_STATION_INFO
{
    jint locationAreaCode;
    jint mobileCountryCode;
    jint cellIdentity;
    jint baseStationId;
    jint signalStrength;
    jint mobileNWCode;
}JNI_BASE_STATION_INFO;

/*Strucutre for the Remote Server Info*/
typedef struct _JNI_REMOTE_SERVER_INFO
{
    jbyteArray  address; /*GPRS Remote Server IP Address or Host Name*/
    jbyteArray  hostName;
    jint        portNo;
    jint       addressType;/*IP Address or Domain Name*/
    jint       ipVersion;/*IPV4 or IPV6*/
}JNI_REMOTE_SERVER_INFO;

/*Strucutre for the GPRS Diagnostics*/
typedef struct _JNI_GPRS_DIAGNOSTICS
{
    jint imeiNumber;
    jint swVersion;
    jint gprsModuleStatus;
}JNI_GPRS_DIAGNOSTICS;

#ifndef FEATURE_STANDARD_JNI
typedef JNI_REMOTE_SERVER_INFO* JNI_REMOTE_SERVER_INFO_OBJREF;
typedef JNI_BASE_STATION_INFO* JNI_BASE_STATION_INFO_OBJREF;
typedef JNI_GPRS_DIAGNOSTICS* JNI_GPRS_DIAGNOSTICS_OBJREF;
#else
typedef jobject JNI_REMOTE_SERVER_INFO_OBJREF;
typedef jobject JNI_BASE_STATION_INFO_OBJREF;
typedef jobject JNI_GPRS_DIAGNOSTICS_OBJREF;
#endif

void com_nds_core_epg_gprs_shutdown(void);

#define NATGPRS_natSetGPRSStatusCallback \
    Java_com_nds_core_epg_gprs_GPRSManagerImpl_natSetGPRSStatusCallback

#define NATGPRS_natGPRSStartScan \
    Java_com_nds_core_epg_gprs_GPRSManagerImpl_natGPRSStartScan

#define NATGPRS_natGPRSCancelScan \
    Java_com_nds_core_epg_gprs_GPRSManagerImpl_natSetRemoteServerInfo

#define NATGPRS_natGetBaseStationCount \
    Java_com_nds_core_epg_gprs_BaseStationListImpl_natGetBaseStationCount

#define NATGPRS_natGetBaseStationList \
    Java_com_nds_core_epg_gprs_BaseStationListImpl_natGetBaseStationList

#define NATGPRS_natCommitBaseStationList \
    Java_com_nds_core_epg_gprs_BaseStationListImpl_natCommitBaseStationList

#define NATGPRS_natSetRemoteServerInfo \
    Java_com_nds_core_epg_gprs_GPRSManagerImpl_natSetRemoteServerInfo

#define NATGPRS_natGetRemoteServerInfo \
    Java_com_nds_core_epg_gprs_GPRSManagerImpl_natGetRemoteServerInfo

#define NATGPRS_natGetGPRSDiagnostics \
    Java_com_nds_core_epg_gprs_GPRSDiagnosticsImpl_natGetGPRSDiagnostics

#endif /* _NAT_GPRS_H_ */

#endif /*FEATURE_GPRS_PROXIMITY*/

