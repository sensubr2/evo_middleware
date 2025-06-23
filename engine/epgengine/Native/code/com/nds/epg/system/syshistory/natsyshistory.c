/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  VMEngine                                            *
*  Task/Module Name    :  Native part of System Module                        *
*  File Name           :  natSystem.c                                         *
*  Author              :  Raghu G, Dipankar D                                 *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with EPG SI                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.25  $$Author:   satisha  $$Date:   Jun 26 2007 14:31:24  $ *
*                                                                             *
******************************************************************************/

/* System common headers */
#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "syshistory_api.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include <safe_lib.h>
#endif

/* AppEngine specific headers */
#include "syshistory.h"
#include "appenglog.h"

/* VMEngine specific headers */
#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "nat.h"
#endif

#include "nds_comm.h"
#include "jni.h"
#include "natutil.h"
#include "nat.h"
#include "natdata.h"
#include "natsyshistory.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_SYSHISTORY_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/********************************* Local Macros *******************************/


/************************** Local Structures **********************************/
typedef struct _SYS_HISTORY_WRITER_INFO
{
    SYSHISTORY_RECORD_SEVERITY severity;
    UBYTE component_name[SYSHISTORY_MAX_COMP_NAME_LEN];
    UBYTE record[SYSHISTORY_MAX_RECORD_LEN];
} SYS_HISTORY_WRITER_INFO;

typedef struct _SYS_HISTORY_READER_INFO
{
    SYSHISTORY_RECORD_SEVERITY severity;
    UBYTE component_name[SYSHISTORY_MAX_COMP_NAME_LEN];
    SYSHISTORY_RECORD_POS position;
    SYSHISTORY_FETCH_DIR direction;
    SYSHISTORY_HANDLE handle;
} SYS_HISTORY_READER_INFO;

/*************************** Static Data **************************************/



/****************************Static Functions Declaration *********************/
static SYSHISTORY_API_STATUS DeSerializeWriterInfo(
                                    _in_ NatEnv *env,
                                    _in_ jobject jWriterObj,
                                    _out_ SYS_HISTORY_WRITER_INFO *writer_info);

static SYSHISTORY_API_STATUS DeSerializeReaderInfo(
                                        _in_ NatEnv *env,
                                        _in_ jobject jReaderObj,
                                        _out_ SYS_HISTORY_READER_INFO *reader_info);

static SYSHISTORY_API_STATUS SerializeRecordInfo(
                                    _in_ NatEnv *env,
                                    _in_ jobject jRecordObj,
                                    _in_ SYSHISTORY_READ_RECORD *record_info);



/*************************** EXTERNAL FUNCTIONS *******************************/
NATEXPORT jint NATCALL NATSYSHISTORY_natLogText(
                                            _in_ NatEnv *env,
                                            _in_ jobject jWriterObj)
{
    SYSHISTORY_API_STATUS   status = SYSHISTORY_API_STATUS_INVALID_PARAMETER;
    SYS_HISTORY_WRITER_INFO writer_info = {0};
    SYSHISTORY_TEXT_RECORD  text_record = {0};

    if ((env == NULL) || (jWriterObj == 0))
    {
        EPGE_DBG(("NATSYSHISTORY_natLogText: Null params"));
        return status;
    }

    status = DeSerializeWriterInfo(env, jWriterObj, &writer_info);

    if (SYSHISTORY_API_STATUS_SUCCESS == status)
    {
        text_record.severity= writer_info.severity;

        EPGE_DBG(("NatLogText writer_info.severity:: %d",writer_info.severity));
        EPGE_DBG(("NatLogText text_record.severity:: %d",text_record.severity));

        if(EOK != strncpy_s((char *)&text_record.record[0],
                                (rsize_t)SYSHISTORY_MAX_RECORD_LEN,
                                (const char *)&(writer_info.record[0]),
                                (rsize_t)strlen(writer_info.record)))
        {
            EPGE_DBG(("NATSYSHISTORY_natLogText: strncpy_s() failed for record "));
        }

        status = ENGAPISYSHISTORYLogText(&writer_info.component_name[0], &text_record);
        EPGE_DBG(("NATSYSHISTORY_natLogText: ENGAPISYSHISTORYLogText: status[%d]", status));
    }

    EPGE_DBG(("NATSYSHISTORY_natLogText: status[%d]", status));
    return (jint)status;
}


NATEXPORT jint NATCALL NATSYSHISTORY_natFetchStart(
                                            _in_ NatEnv *env,
                                            _in_ jobject jReaderObj)
{
    SYSHISTORY_API_STATUS   status = SYSHISTORY_API_STATUS_INVALID_PARAMETER;
    SYS_HISTORY_READER_INFO reader_info = {0};
    SYSHISTORY_HANDLE handle = 0;
    JNI_SYS_HISTORY_READER_INFO_REF jni_reader = NULLVAL;

    if ((env == NULL) || (jReaderObj == 0))
    {
        EPGE_DBG(("NATSYSHISTORY_natFetchStart: Null params"));
        return status;
    }
    status = DeSerializeReaderInfo(env, jReaderObj, &reader_info);

    if (SYSHISTORY_API_STATUS_SUCCESS == status)
    {
        status = ENGAPISYSHISTORYFetchStart(&reader_info.component_name[0], &handle);
        EPGE_DBG(("NATSYSHISTORY_natFetchStart: ENGAPISYSHISTORYFetchStart: status [%d] handle [%ld]",
                                                                status, handle));

        if (SYSHISTORY_API_STATUS_SUCCESS == status)
        {
            jni_reader = (JNI_SYS_HISTORY_READER_INFO_REF)NAT_GET_OBJREF(env, jReaderObj);
            if (NULLVAL != jni_reader)
            {
                NAT_SET_LONG_FROM_CINT(env, jni_reader, readHandle, handle);
            }
        }
    }

    EPGE_DBG(("NATSYSHISTORY_natFetchStart: status[%d] handle [%ld]", status,handle));
    return (jint)status;
}


NATEXPORT jint NATCALL NATSYSHISTORY_natFetchStop(
                                            _in_ NatEnv *env,
                                            _in_ jobject jReaderObj)
{
    SYSHISTORY_API_STATUS status = SYSHISTORY_API_STATUS_INVALID_PARAMETER;
    SYS_HISTORY_READER_INFO reader_info = {0};

    if ((env == NULL) || (jReaderObj == 0))
    {
        EPGE_DBG(("NATSYSHISTORY_natFetchStop: Null params"));
        return status;
    }
    status = DeSerializeReaderInfo(env, jReaderObj, &reader_info);

    if (SYSHISTORY_API_STATUS_SUCCESS == status)
    {
        status = ENGAPISYSHISTORYFetchStop(reader_info.handle);
        EPGE_DBG(("NATSYSHISTORY_natFetchStop: ENGAPISYSHISTORYFetchStop: status [%d] handle [%ld]",
                                                   status, reader_info.handle));
    }

    EPGE_DBG(("NATSYSHISTORY_natFetchStop: status[%d]", status));
    return (jint)status;
}

NATEXPORT jint NATSYSHISTORY_natGetRecordCount(
                                            _in_ NatEnv *env,
                                            _in_ jobject jReaderObj,
                                            _in_ jint reqdLine)
{
    jint jRet = JNI_ERROR;
    SYSHISTORY_API_STATUS status = SYSHISTORY_API_STATUS_INVALID_PARAMETER;
    SYSHISTORY_FETCH_REQUEST request = {0};
    SYS_HISTORY_READER_INFO reader_info = {0};
    jint read_count = 0;

    if ((env == NULL) || (jReaderObj == 0))
    {
        EPGE_DBG(("NATSYSHISTORY_natGetRecordCount: Null params"));
        return status;
    }

    status = DeSerializeReaderInfo(env, jReaderObj, &reader_info);

    if (SYSHISTORY_API_STATUS_SUCCESS == status)
    {
        request.direction = reader_info.direction;
        request.position = reader_info.position;
        request.record_cnt = (USHORT)reqdLine;
        request.severity = reader_info.severity;
        EPGE_DBG(("NATSYSHISTORY_natGetRecordCount: request params:"
                   "handle [%x] direction [%d] position [%d] cnt [%d] severity [%d]",
                                                       reader_info.handle,
                                                       reader_info.direction,
                                                       reader_info.position,
                                                       (USHORT)reqdLine,
                                                       reader_info.severity));

        status = ENGAPISYSHISTORYGetRecordCount(reader_info.handle, &request, &read_count);
    }


    return read_count;
}

NATEXPORT jint NATSYSHISTORY_natFetchRecord(
                                            _in_ NatEnv *env,
                                            _in_ jobject jReaderObj,
                                            _out_ jobjectArray jRecordArray)
{
    jint jRet = JNI_ERROR;
    SYSHISTORY_API_STATUS status = SYSHISTORY_API_STATUS_INVALID_PARAMETER;
    SYS_HISTORY_READER_INFO reader_info = {0};
    SYSHISTORY_FETCH_RESPONSE response = {0};
    USHORT index = 0;

    UBYTE   length  =   0;

    if ((env == NULL) || (jReaderObj == 0))
    {
        EPGE_DBG(("NATSYSHISTORY_natFetchRecord: Null params"));
        return status;
    }

    length = (UBYTE)NAT_GET_ARRAY_LEN(env, jRecordArray);
    EPGE_DBG(("Get lenght :: %d",length));
    {
        memzero_s(&response, sizeof(SYSHISTORY_FETCH_RESPONSE));
        response.record_cnt = length;
        response.record = (SYSHISTORY_READ_RECORD *)APIMalloc(
                      sizeof(SYSHISTORY_READ_RECORD) * length);
        if (NULL != response.record)
        {
            memzero_s(response.record,
                      sizeof(SYSHISTORY_READ_RECORD) * length);

            status = ENGAPISYSHISTORYFetch(reader_info.handle, &response);
            EPGE_DBG(("NATSYSHISTORY_natFetchRecord: ENGAPISYSHISTORYFetch:"
                                          "status [%d] cnt [%d] format [%d]",
                                          status, response.record_cnt,
                                          response.record_format));
        }
    }
        if (SYSHISTORY_API_STATUS_SUCCESS == status || SYSHISTORY_API_STATUS_DISCONTINUITY == status)
        {
            for (index = 0; index < response.record_cnt; index ++)
            {
                if (SYSHISTORY_API_STATUS_SUCCESS != SerializeRecordInfo(env,
                    NAT_GET_OBJECTARRAY_ELEMENT(env, jRecordArray, index),
                    &(response.record[index])))
                {
                    break;
                }

                EPGE_DBG(("NATSYSHISTORY_natFetchRecord :: comp_name [%s], Date[%d], record[%s], record_size [%d], severity [%d] ",
                            response.record[index].component_name,response.record[index].date,response.record[index].record,
                            response.record[index].record_size,response.record[index].severity));
            }
        }

        APIFree(response.record);
        response.record = NULL;

    jRet = (jint)status;
    EPGE_DBG(("NATSYSHISTORY_natFetchRecord: jRet[%d]", jRet));
    return jRet;
}


static SYSHISTORY_API_STATUS DeSerializeWriterInfo(
                                    _in_ NatEnv *env,
                                    _in_ jobject jWriterObj,
                                    _out_ SYS_HISTORY_WRITER_INFO *writer_info)
{
    SYSHISTORY_API_STATUS           status = SYSHISTORY_API_STATUS_INVALID_PARAMETER;
    JNI_SYS_HISTORY_WRITER_INFO_REF jni_writer = NULLVAL;
    jstring                         jClientStr = 0;
    jstring                         jRecordStr = 0;

    jni_writer = (JNI_SYS_HISTORY_WRITER_INFO_REF)NAT_GET_OBJREF(env, jWriterObj);
    if (NULLVAL != jni_writer)
    {
        status = SYSHISTORY_API_STATUS_SUCCESS;

        writer_info->severity = NAT_GET_INT(env, jni_writer, severity);
        EPGE_DBG(("DeSerializeWriterInfo: severity[%d]", writer_info->severity));
        jClientStr = NAT_GET_OBJECT(env, jni_writer, clientName, NAT_SIG_JSTRING);
        if (0 != jClientStr)
        {
            if (OK != JavaStringToUTF8ByteArray(env, jClientStr,
                                    writer_info->component_name, SYSHISTORY_MAX_COMP_NAME_LEN))
            {
                EPGE_DBG(("DeSerializeWriterInfo: Failed to get UTF8 string for comp name"));
                status = SYSHISTORY_API_STATUS_FAILED;
            }
            EPGE_DBG(("DeSerializeWriterInfo: client_str[%s]", writer_info->component_name));
        }

        if(status == SYSHISTORY_API_STATUS_SUCCESS)
        {
            jRecordStr = NAT_GET_OBJECT(env, jni_writer, text, NAT_SIG_JSTRING);
            if (0 != jRecordStr)
            {
                if (OK != JavaStringToUTF8ByteArray(env, jRecordStr,
                                        writer_info->record, SYSHISTORY_MAX_RECORD_LEN))
                {
                    EPGE_DBG(("DeSerializeWriterInfo: Failed to get UTF8 string for record"));
                    status = SYSHISTORY_API_STATUS_FAILED;
                }
                EPGE_DBG(("DeSerializeWriterInfo: record_str[%s]", writer_info->record));
            }
        }
    }

    EPGE_DBG(("DeSerializeWriterInfo: status[%d]", status));
    return status;
}


static SYSHISTORY_API_STATUS DeSerializeReaderInfo(
                                        _in_ NatEnv *env,
                                        _in_ jobject jReaderObj,
                                        _out_ SYS_HISTORY_READER_INFO *reader_info)
{
    SYSHISTORY_API_STATUS                status = SYSHISTORY_API_STATUS_INVALID_PARAMETER;
    JNI_SYS_HISTORY_READER_INFO_REF      jni_reader = NULLVAL;
    JNI_SYS_HISTORY_READ_FILTER_INFO_REF jni_read_filter = NULLVAL;
    jstring                              jClientStr = 0;
    jobject                              jFilterObj = 0;

    jni_reader = (JNI_SYS_HISTORY_READER_INFO_REF)NAT_GET_OBJREF(env, jReaderObj);
    if (NULLVAL != jni_reader)
    {
        status = SYSHISTORY_API_STATUS_SUCCESS;
        reader_info->position = NAT_GET_INT(env, jni_reader, position);
        reader_info->direction = NAT_GET_INT(env, jni_reader, direction);
        reader_info->handle = NAT_GET_CINT_FROM_LONG(env, jni_reader, readHandle);

        EPGE_DBG(("DeSerializeReaderInfo :: position %d  && direction :: %d && handle :: %d",reader_info->position,reader_info->direction,reader_info->handle));
        jFilterObj = NAT_GET_OBJECT(env, jni_reader, filter, NAT_SIG_JOBJ);
        if (0 != jFilterObj)
        {
            jni_read_filter = (JNI_SYS_HISTORY_READ_FILTER_INFO_REF)NAT_GET_OBJREF(env, jFilterObj);
            if (NULLVAL != jni_read_filter)
            {
                reader_info->severity = NAT_GET_INT(env, jni_read_filter, baseSeverity);
            }

            jClientStr = NAT_GET_OBJECT(env, jni_reader, clientName, NAT_SIG_JSTRING);
            if (0 != jClientStr)
            {
                if (OK != JavaStringToUTF8ByteArray(env, jClientStr,
                           reader_info->component_name, SYSHISTORY_MAX_COMP_NAME_LEN))
                {
                    EPGE_DBG(("DeSerializeReaderInfo: Failed to get UTF8 string for comp name"));
                    status = SYSHISTORY_API_STATUS_FAILED;
                }
                EPGE_DBG(("DeSerializeReaderInfo: client_str[%s]", reader_info->component_name));
            }
        }
    }

    EPGE_DBG(("DeSerializeReaderInfo: status[%d]", status));
    return status;
}

static SYSHISTORY_API_STATUS SerializeRecordInfo(
                                    _in_ NatEnv *env,
                                    _in_ jobject jRecordObj,
                                    _in_ SYSHISTORY_READ_RECORD *record_info)
{
    SYSHISTORY_API_STATUS status = SYSHISTORY_API_STATUS_FAILED;
    JNI_SYS_HISTORY_RECORD_INFO_REF jni_record_info = NULLVAL;
    jstring jClientName = 0;
    jstring jTextData = 0;

     if ((NULL == env) || (0 == jRecordObj) || (NULL == record_info) ||
         (NULL == (jni_record_info = (JNI_SYS_HISTORY_RECORD_INFO_REF)NAT_GET_OBJREF(env, jRecordObj))))
    {
        EPGE_DBG(("SerializeRecordInfo: Null params passed"));
        return status;
    }

    NAT_SET_INT(env, jni_record_info, date, record_info->date);
    NAT_SET_INT(env, jni_record_info, severity, record_info->severity);

    jClientName = JavaStringFromUTF8ByteArray(env, record_info->component_name);
    NAT_SET_OBJECT(env, jni_record_info, clientName, NAT_SIG_JSTRING, jClientName);

    jTextData = JavaStringFromUTF8ByteArray(env, record_info->record);
    NAT_SET_OBJECT(env, jni_record_info, textData, NAT_SIG_JSTRING, jTextData);

    status = SYSHISTORY_API_STATUS_SUCCESS;
    EPGE_DBG(("SerializeRecordInfo: status[%d] ", status));
    return status;
}

