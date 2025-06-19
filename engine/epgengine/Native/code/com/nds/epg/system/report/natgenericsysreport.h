/****************************************************************************
 *  Copyright (c) 2019 Synamedia. All rights reserved
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Synamedia. Without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  VMEngine
 *  Task/Module Name    :  Native interface for  generic system report module.
 *  File Name           :  natgenericsysreport.h
 *  Author              :  Basavantakumar
 *  Originated          :
 *
 ******************************************************************************/

#ifndef _NAT_GENERIC_SYS_REPORT_H_
#define _NAT_GENERIC_SYS_REPORT_H_

typedef enum _SYSTEM_REPORT_STATUS
{
    SYSTEM_REPORT_STATUS_OK,
    SYSTEM_REPORT_STATUS_ASYNC
}SYSTEM_REPORT_STATUS;

typedef struct _JNI_REQUEST_DATA
{
    jobject asyncResponseHandler;
    jstring appaData;
    jint errorSource;
    jint errorId;
    jint flag;
}JNI_REQUEST_DATA;

typedef struct _JNI_SYSTEM_REPORT_INFO
{
    jstring systemReport;
    jint status;
    jint requestId;
}JNI_SYSTEM_REPORT_INFO;

#ifndef FEATURE_STANDARD_JNI
    typedef JNI_REQUEST_DATA* JNI_REQUEST_DATA_REF;
    typedef JNI_SYSTEM_REPORT_INFO* JNI_SYSTEM_REPORT_INFO_REF;
#else
    typedef jobject JNI_REQUEST_DATA_REF;
    typedef jobject JNI_SYSTEM_REPORT_INFO_REF;
#endif /* FEATURE_STANDARD_JNI */

STATUS NATGENERICSYSREPORT_SerializeReport(_in_ NatEnv *env, _in_ ULONG request_id,
    _in_ UBYTE *url, _out_ jobject jSystemReportInfo);

#define NATGENERICSYSREPORT_natGetSysReport \
    Java_com_nds_core_epg_system_report_GenericSystemReportProviderImpl_natGetSysReport

#endif /* _NAT_GENERIC_SYS_REPORT_H_ */