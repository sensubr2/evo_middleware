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
 *  Project Name        :  AppEngine
 *  Task/Module Name    :  Engine interface for SYS HISTORY Module
 *  File Name           :  syshistory.c
 *  Author              :  Vasundhara Kamat
 *  Originated          :
 *
 *************************************************************************************/
/* General Includes */
#include "type.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apiinit.h"

/* Sys_history Client interface */
#include "syshistory_api.h"

/* Internal includes */
#include "appenglog.h"
#include "syshistory.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_SYSHISTORY_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/***************************Global and static variables ************************/

static SYSHISTORY_FETCH_RESPONSE *f_read_data = NULL;

/***************** local structure and enumaration declaration ****************/


/***************** local static function declaration **************************/


/************************** External functions ********************************/
SYSHISTORY_API_STATUS ENGAPISYSHISTORYLogText(_in_ UBYTE *component_name,
                                              _in_ SYSHISTORY_TEXT_RECORD *text_record)
{
    SYSHISTORY_API_STATUS status = SYSHISTORY_API_STATUS_FAILED;

    EPGE_ENTRY_DBG(("ENGAPISYSHISTORYLogText"));

    if ((NULL == component_name) || (NULL == text_record))
    {
        EPGE_ERROR_DBG(("ENGAPISYSHISTORYLogText: null input param"));
        return SYSHISTORY_API_STATUS_INVALID_PARAMETER;
    }

    EPGE_DBG(("ENGAPISYSHISTORYLogText: comp name [%s] severity [%d] record [%s]",
                                                       component_name,
                                                       text_record->severity,
                                                       text_record->record));

    status = SYSHISTORY_API_LogText(component_name, text_record);

    EPGE_DBG(("ENGAPISYSHISTORYLogText: status[%d] ", status));

    EPGE_EXIT_DBG(("ENGAPISYSHISTORYLogText"));
    return status;
}


SYSHISTORY_API_STATUS ENGAPISYSHISTORYFetchStart(
                                        _in_ UBYTE *component_name,
                                        _out_ SYSHISTORY_HANDLE *handle)
{
    SYSHISTORY_API_STATUS status = SYSHISTORY_API_STATUS_FAILED;

    EPGE_ENTRY_DBG(("ENGAPISYSHISTORYFetchStart"));

    if ((NULL == component_name) || (NULL == handle))
    {
        EPGE_ERROR_DBG(("ENGAPISYSHISTORYFetchStart: null input param"));
        return SYSHISTORY_API_STATUS_INVALID_PARAMETER;
    }

    EPGE_DBG(("ENGAPISYSHISTORYFetchStart: comp name [%s]", component_name));

    status = SYSHISTORY_API_FetchStart(component_name, handle);

    EPGE_DBG(("ENGAPISYSHISTORYFetchStart: SYSHISTORY_API_Fetch_Start: status[%d] handle [%x]",
                              status, *handle));

    EPGE_EXIT_DBG(("ENGAPISYSHISTORYFetchStart"));
    return status;
}

SYSHISTORY_API_STATUS ENGAPISYSHISTORYGetRecordCount(_in_ SYSHISTORY_HANDLE handle,
                                    _in_ SYSHISTORY_FETCH_REQUEST *request,
                                    _out_ USHORT *readLineCount)
{
    SYSHISTORY_API_STATUS status = SYSHISTORY_API_STATUS_FAILED;

    EPGE_ENTRY_DBG(("ENGAPISYSHISTORYGetRecordCount"));

    if( (NULL == request) || (NULL == readLineCount))
    {
        EPGE_ERROR_DBG(("ENGAPISYSHISTORYGetRecordCount: null input param"));
        return SYSHISTORY_API_STATUS_INVALID_PARAMETER;
    }

    f_read_data = (SYSHISTORY_FETCH_RESPONSE *)APIMalloc(sizeof(SYSHISTORY_FETCH_RESPONSE));

    if( NULL != f_read_data)
    {
        f_read_data->record = (SYSHISTORY_READ_RECORD *)APIMalloc(request->record_cnt * sizeof(SYSHISTORY_READ_RECORD));

        if (f_read_data->record != NULL)
        {
            status = SYSHISTORY_API_Fetch(handle, request, f_read_data);

            if ( SYSHISTORY_API_STATUS_SUCCESS == status || SYSHISTORY_API_STATUS_DISCONTINUITY == status)
            {
                *readLineCount = f_read_data->record_cnt;
            }
            else
            {
                APIFree(f_read_data->record);
                f_read_data->record = NULL;

                APIFree(f_read_data);
                f_read_data = NULL;
            }
        }
        else
        {
            EPGE_ERROR_DBG(("ENGAPISYSHISTORYGetRecordCount: memory allocation failed for f_read_data->record"));
            status = SYSHISTORY_API_STATUS_FAILED;
            APIFree(f_read_data);
            f_read_data = NULL;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPISYSHISTORYGetRecordCount: memory allocation failed for f_read_data"));
        status = SYSHISTORY_API_STATUS_FAILED;
    }

    EPGE_DBG(("ENGAPISYSHISTORYGetRecordCount :: status = [%d]",status));

    EPGE_EXIT_DBG(("ENGAPISYSHISTORYGetRecordCount"));
    return status;

}

SYSHISTORY_API_STATUS ENGAPISYSHISTORYFetch(
                                    _in_ SYSHISTORY_HANDLE handle,
                                    _out_ SYSHISTORY_FETCH_RESPONSE *response)
{
    SYSHISTORY_API_STATUS status = SYSHISTORY_API_STATUS_FAILED;
    USHORT loop = 0;

    EPGE_ENTRY_DBG(("ENGAPISYSHISTORYFetch"));

    if ( NULL == response )
    {
        EPGE_ERROR_DBG(("ENGAPISYSHISTORYFetch: null input param"));
        return SYSHISTORY_API_STATUS_INVALID_PARAMETER;
    }

    if( f_read_data != NULL )
    {
        response->record_cnt = f_read_data->record_cnt;
        response->record_format = f_read_data->record_format;

        status = SYSHISTORY_API_STATUS_SUCCESS;

        for (loop = 0; loop < f_read_data->record_cnt; loop++)
        {
            strncpy_s((char *)response->record[loop].component_name,SYSHISTORY_MAX_COMP_NAME_LEN,
                (const char *)f_read_data->record[loop].component_name, 
                 strnlen_s((const char *) f_read_data->record[loop].component_name,SYSHISTORY_MAX_COMP_NAME_LEN));

            response->record[loop].date = f_read_data->record[loop].date;

            response->record[loop].severity = f_read_data->record[loop].severity;

            strncpy_s((char *)response->record[loop].record,SYSHISTORY_MAX_RECORD_LEN,(const char *)f_read_data->record[loop].record,
                        strnlen_s((const char *)f_read_data->record[loop].record,SYSHISTORY_MAX_RECORD_LEN));

            response->record[loop].record_size = f_read_data->record[loop].record_size;

            EPGE_DBG(("ENGAPISYSHISTORYFetch: status[%d] resp cnt [%d] format [%d]"
                   "record info: comp [%s] date [%ld] sev [%d] rec [%s] size [%ld]",
                                                    status,
                                                    response->record_cnt,
                                                    response->record_format,
                                                    response->record[loop].component_name,
                                                    response->record[loop].date,
                                                    response->record[loop].severity,
                                                    response->record[loop].record,
                                                    response->record[loop].record_size));

        }
    }
    else
    {
        EPGE_DBG(("ENGAPISYSHISTORYFetch::f_read_data memory is not allocated"));
        status = SYSHISTORY_API_STATUS_FAILED;
    }

    if (f_read_data->record != NULL)
    {
        APIFree(f_read_data->record);
        f_read_data->record = NULL;

        f_read_data->record_cnt = 0;
        f_read_data->record_format = SYSHISTORY_RECORD_FORMAT_TEXT;

        APIFree(f_read_data);
        f_read_data = NULL;
    }

    EPGE_DBG(("Fetch End Status [%d]",status));
    EPGE_EXIT_DBG(("ENGAPISYSHISTORYFetch"));
    return status;
}

SYSHISTORY_API_STATUS ENGAPISYSHISTORYFetchStop(_in_ SYSHISTORY_HANDLE handle)
{
    SYSHISTORY_API_STATUS status = SYSHISTORY_API_STATUS_FAILED;

    EPGE_ENTRY_DBG(("ENGAPISYSHISTORYFetchStop"));

    EPGE_DBG(("ENGAPISYSHISTORYFetchStop: handle [%x]", handle));

    status = SYSHISTORY_API_FetchStop(handle);

    EPGE_DBG(("ENGAPISYSHISTORYFetchStop: SYSHISTORY_API_Fetch_Stop: status[%d] ", status));

    EPGE_EXIT_DBG(("ENGAPISYSHISTORYFetchStop"));
    return status;
}

