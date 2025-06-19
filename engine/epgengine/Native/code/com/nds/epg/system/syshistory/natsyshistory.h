/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :  epgengine
 *  Task/Module Name    :  Engine Native interface for SYSTEM HISTORY Module
 *  File Name           :  natsyshistory.h
 *  Author              :  Vasundhara Kamat
 *  Originated          :
 *
 *************************************************************************************/

#ifndef _NAT_SYS_HISTORY_H_
#define _NAT_SYS_HISTORY_H_

/* JNI mappings */
typedef struct _JNI_SYS_HISTORY_WRITER_INFO
{
    jstring clientName;
    jstring text;
    jint    severity;
} JNI_SYS_HISTORY_WRITER_INFO;

typedef struct _JNI_SYS_HISTORY_READER_INFO
{
    jobject filter;
    jstring clientName;
    jlong   readHandle;
    jint    position;
    jint    direction;
} JNI_SYS_HISTORY_READER_INFO;

typedef struct _JNI_SYS_HISTORY_READ_FILTER_INFO
{
    jint baseSeverity;
} JNI_SYS_HISTORY_READ_FILTER_INFO;

typedef struct _JNI_SYS_HISTORY_RECORD_INFO
{
    jstring clientName;
    jstring textData;
    jint    date;
    jint    severity;
} JNI_SYS_HISTORY_RECORD_INFO;

/* JNI mapping for the Java class */
#ifndef FEATURE_STANDARD_JNI
    typedef JNI_SYS_HISTORY_WRITER_INFO         *JNI_SYS_HISTORY_WRITER_INFO_REF;
    typedef JNI_SYS_HISTORY_READER_INFO         *JNI_SYS_HISTORY_READER_INFO_REF;
    typedef JNI_SYS_HISTORY_READ_FILTER_INFO    *JNI_SYS_HISTORY_READ_FILTER_INFO_REF;
    typedef JNI_SYS_HISTORY_RECORD_INFO         *JNI_SYS_HISTORY_RECORD_INFO_REF;
#else
    typedef jobject                             JNI_SYS_HISTORY_WRITER_INFO_REF;
    typedef jobject                             JNI_SYS_HISTORY_READER_INFO_REF;
    typedef jobject                             JNI_SYS_HISTORY_READ_FILTER_INFO_REF;
    typedef jobject                             JNI_SYS_HISTORY_RECORD_INFO_REF;
#endif /* FEATURE_STANDARD_JNI */

/* Native Methods of sys history package */
#define NATSYSHISTORY_natLogText                   \
        Java_com_nds_core_epg_system_syshistory_SysHistoryWriterImpl_natLogText

#define NATSYSHISTORY_natFetchStart                   \
        Java_com_nds_core_epg_system_syshistory_SysHistoryReaderImpl_natFetchStart

#define NATSYSHISTORY_natFetchRecord                   \
        Java_com_nds_core_epg_system_syshistory_SysHistoryReaderImpl_natFetchRecord

#define NATSYSHISTORY_natFetchStop                   \
        Java_com_nds_core_epg_system_syshistory_SysHistoryReaderImpl_natFetchStop

#define NATSYSHISTORY_natGetRecordCount                   \
        Java_com_nds_core_epg_system_syshistory_SysHistoryReaderImpl_natGetRecordCount

#endif /*_NAT_SYS_HISTORY_H_*/


