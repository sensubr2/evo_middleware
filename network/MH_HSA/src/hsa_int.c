/*****************************************************************************
*  Copyright (c) 2015  : Cisco
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco Systems Inc. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************/

/* Number of bits in a file offset, on hosts where this is settable. */
#define _FILE_OFFSET_BITS 64

#include <stdio.h>
#include <stdbool.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdint.h>
#include <sys/types.h>
#include <netinet/in.h>
#include <stropts.h>
#include <poll.h>

#include "systemtime.h"

#include "hsa_api.h"
#include "hsa_int.h"
#include "hsa_config_util.h"
#include "hsa_httpserver_util.h"
#include "hsa_mem_util.h"
#include "hsa_os_util.h"
#include "httpserver_api.h"
#include "hsa_threadpool_util.h"

#define HSA_MAX_DATETIME_CHAR_LEN                             (32)

#define HSA_HTTP_CODE_400                                     (400)
#define HSA_HTTP_CODE_404                                     (404)
#define HSA_HTTP_CODE_200                                     (200)
#define HSA_HTTP_CODE_206                                     (206)

#define HSA_VIDEO_FORMAT_MP4                                   "mp4"
#define HSA_VIDEO_FORMAT_AVI                                   "avi"
#define HSA_VIDEO_FORMAT_FLV                                   "flv"
#define HSA_VIDEO_FORMAT_MKV                                   "mkv"
#define HSA_VIDEO_FORMAT_MP3                                   "mp3"
#define HSA_VIDEO_FORMAT_TS                                    "TS"
#define HSA_VIDEO_FORMAT_ts                                    "ts"
#define HSA_VIDEO_FORMAT_M3U8                                  "M3U8"
#define HSA_VIDEO_FORMAT_m3u8                                  "m3u8"

#define HSA_REQUEST_RANGE_OFFSET                               (6)

#define HSA_HTTP_STATUS_BAD_REQUEST                            "Bad Request"
#define HSA_HTTP_CONTENT_TYPE_APP_TEXT                         "application/text"

const char * const wkday[] =
{"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"};
const char * const month[]=
{ "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };

#define my_snprintf(buf, size, offset, ...)\
            if (offset < size) offset += snprintf(buf+offset, size-offset, __VA_ARGS__)

static HSA_MUTEX f_stream_mutex = HSA_INVALID_MUTEX;

#define MAX_HTTP_HEADER_BUFFER_SIZE   4096u
#define MAX_HTTP_HEADERS              20u

typedef struct {
    int key;
    char *value;
} HSA_KEY_VALUE;

typedef struct HSA_URI_CB_PARAM_
{
    HSA_HTTPSERVER_CONN_HANDLE handle;
    char header_buffer[MAX_HTTP_HEADER_BUFFER_SIZE];
    char *header_name[MAX_HTTP_HEADERS];
    char *header_value[MAX_HTTP_HEADERS];
    size_t header_name_len[MAX_HTTP_HEADERS];
    size_t header_value_len[MAX_HTTP_HEADERS];
    int request_header_count;
    int sock_fd;
}HSA_URI_CB_PARAM;

static HSA_KEY_VALUE http_status_code[] = {
    { 100, "Continue" },
    { 101, "Switching Protocols" },
    { 102, "Processing" },
    { 200, "OK" },
    { 201, "Created" },
    { 202, "Accepted" },
    { 203, "Non-Authoritative Information" },
    { 204, "No Content" },
    { 205, "Reset Content" },
    { 206, "Partial Content" },
    { 207, "Multi-status" },
    { 300, "Multiple Choices" },
    { 301, "Moved Permanently" },
    { 302, "Found" },
    { 303, "See Other" },
    { 304, "Not Modified" },
    { 305, "Use Proxy" },
    { 306, "(Unused)" },
    { 307, "Temporary Redirect" },
    { 400, "Bad Request" },
    { 401, "Unauthorized" },
    { 402, "Payment Required" },
    { 403, "Forbidden" },
    { 404, "Not Found" },
    { 405, "Method Not Allowed" },
    { 406, "Not Acceptable" },
    { 407, "Proxy Authentication Required" },
    { 408, "Request Timeout" },
    { 409, "Conflict" },
    { 410, "Gone" },
    { 411, "Length Required" },
    { 412, "Precondition Failed" },
    { 413, "Request Entity Too Large" },
    { 414, "Request-URI Too Long" },
    { 415, "Unsupported Media Type" },
    { 416, "Requested Range Not Satisfiable" },
    { 417, "Expectation Failed" },
    { 422, "Unprocessable Entity" },
    { 423, "Locked" },
    { 424, "Failed Dependency" },
    { 426, "Upgrade Required" },
    { 500, "Internal Server Error" },
    { 501, "Not Implemented" },
    { 502, "Bad Gateway" },
    { 503, "Service Not Available" },
    { 504, "Gateway Timeout" },
    { 505, "HTTP Version Not Supported" },
    { 507, "Insufficient Storage" },

    { -1, NULL }
};


uint32_t workerThreadCnt;

/* function declarations */
static const char *GetHttpStatusName(int idx);

static void GetDateTimeInfo(_out_ char *output_buffer, _in_ uint32_t output_buffer_length);

static void FormHttpResponseHeader(_in_ bool req_valid,
                            _in_ bool range_set,
                           _in_ HSA_RANGE_PARAM *range_val,
                           _in_ unsigned long req_file_size,
                           _in_out_ uint8_t *p_header,
                           _in_out_ uint16_t *header_len);

static unsigned long ReadFileSize(char* file);

static void ReadRequestParamRange(_in_ char *text,_out_ HSA_RANGE_PARAM *retVal);

static void WorkHandler(_in_ void *p_param);

static HSA_INT_STATUS HttpUriCB(_in_ HSA_HTTPSERVER_CONN_HANDLE handle);

/* function definations */
static const char *GetHttpStatusName(int idx)
{

    int i;
    for (i = 0; http_status_code[i].value; i++) {
        if (http_status_code[i].key == idx)
        {
            return http_status_code[i].value;
        }
    }
    return NULL;
}

static void GetDateTimeInfo(_out_ char *output_buffer, _in_ uint32_t output_buffer_length)
{
    SYSTEMTIME_TIMEDATE output_st_td;
    SYSTEMTIME_CLOCK_CALENDAR clock_calendar;
    uint8_t l_weekday = 0U;
    uint8_t l_month = 0U;
    SYSTEM_STATUS l_status = SYSTEMTIME_STATUS_OK;

    if(SYSTEMTIME_STATUS_OK != (l_status=SYSTEMTIME_GetTime(&output_st_td)))
    {
        HSA_ERROR(("SYSTEMTIME_GetTime FAILED (status : %#x)",l_status));
    }
    else if(SYSTEMTIME_STATUS_OK != (l_status=SYSTEMTIME_ConvertTimeDateToClockCalendar(output_st_td,&clock_calendar)))
    {
        HSA_ERROR(("SYSTEMTIME_ConvertTimeDateToClockCalendar FAILED (status : %#x)",l_status));
    }
    else
    {
        /* Day of the week (0 = Monday) */
        if(6U >= clock_calendar.day_of_week)
        {
           l_weekday = clock_calendar.day_of_week;
        }

        /*The month of the year (1 = January) */
        if((12U >= clock_calendar.month)
              && (1U <= clock_calendar.month))
        {
           l_month = (clock_calendar.month - 1U);
        }

        (void)snprintf((char *)output_buffer,
                       output_buffer_length,
                       "%s, %02d %s %4d %02d:%02d:%02d GMT",
                       wkday[l_weekday],
                       clock_calendar.day,
                       month[l_month],
                       clock_calendar.year,
                       clock_calendar.hour,
                       clock_calendar.minute,
                       clock_calendar.second);
    }
}

/*******************************************************************************
*
*  Function Name : FormHttpResponseHeader
*  Description   : Forms Http header based on req_valid, range_set, range_value & req_file_size.
*  Parameters    :
*  Changes	   : None
*  Returns	   : HSA_INT_STATUS
*
******************************************************************************/
static void FormHttpResponseHeader(_in_ bool req_valid,
                             _in_ bool range_set,
                            _in_ HSA_RANGE_PARAM *range_val,
                            _in_ unsigned long req_file_size,
                            _in_out_ uint8_t *p_header,
                            _in_out_ uint16_t *header_len)
{
    int offset = 0;
    char date_time[HSA_MAX_DATETIME_CHAR_LEN] = {0};

    GetDateTimeInfo((char *)date_time,(uint32_t)(sizeof(date_time)-1));

    if(req_valid == true)
    {
        if(range_set == true)
        {
            my_snprintf((char*)p_header, *header_len, offset, "HTTP/1.1 %d %s\r\n", (int)HSA_HTTP_CODE_206, (const char *)GetHttpStatusName(HSA_HTTP_CODE_206));
            my_snprintf((char*)p_header, *header_len, offset, "Date: %s\r\n",date_time);
            my_snprintf((char*)p_header, *header_len, offset, "Server: lighttpd/1.4.28\r\n");
            my_snprintf((char*)p_header, *header_len, offset, "Accept-Ranges: bytes\r\n");
            my_snprintf((char*)p_header, *header_len, offset, "Content-Length: %lu\r\n",range_val->endOffset - range_val->startOffset +1);
            my_snprintf((char*)p_header, *header_len, offset, "Content-Range: bytes %lu-%lu/%lu\r\n",range_val->startOffset,range_val->endOffset,req_file_size);
            my_snprintf((char*)p_header, *header_len, offset, "Content-Type: application/octet-stream\r\n");
        }
        else
        {
            my_snprintf((char*)p_header, *header_len, offset, "HTTP/1.1 %d %s\r\n", (int)HSA_HTTP_CODE_200, (const char *)GetHttpStatusName(HSA_HTTP_CODE_200));
            my_snprintf((char*)p_header, *header_len, offset, "Date: %s\r\n",date_time);
            my_snprintf((char*)p_header, *header_len, offset, "Server: lighttpd/1.4.28\r\n");
            my_snprintf((char*)p_header, *header_len, offset, "Accept-Ranges: bytes\r\n");
            my_snprintf((char*)p_header, *header_len, offset, "Content-Length: %lu\r\n",req_file_size);
            my_snprintf((char*)p_header, *header_len, offset, "Content-Type: application/octet-stream\r\n");
        }
    }
    else
    {
        my_snprintf((char*)p_header, *header_len, offset, "HTTP/1.1 %d %s\r\n", (int)HSA_HTTP_CODE_400, (const char *)GetHttpStatusName(HSA_HTTP_CODE_400));
        my_snprintf((char*)p_header, *header_len, offset, "Date: %s\r\n",date_time);
        my_snprintf((char*)p_header, *header_len, offset, "Server: lighttpd/1.4.28\r\n");
        my_snprintf((char*)p_header, *header_len, offset, "Content-Length: %lu\r\n",req_file_size);
    }

    my_snprintf((char*)p_header, *header_len, offset, "\r\n");
    HSA_DBG_LOW(("Response Header \n\r %s",p_header));
    *header_len = strlen((char*)p_header);
}

/*******************************************************************************
 *
 *  Function Name : ReadRequestParamRange
 *  Description   : processes get request & fetch range info.
 *  Parameters    : text that contains range info, HSA_RANGE_PARAM stores range start & end value
 *  Changes       : None
 *  Returns       : range value
 *
 ******************************************************************************/
static void ReadRequestParamRange(_in_ char *text,_out_ HSA_RANGE_PARAM *rangeVal) 
{
    char *p1 = strstr((const char*)text, (const char*)"bytes=")+HSA_REQUEST_RANGE_OFFSET;
    char *p2 = strstr((const char*)p1, (const char*)"-");
    unsigned long startVal=0,endVal=0;
    size_t len = p2-p1;
    char *res = NULL;

    rangeVal->isStartOffsetValid = false;
    rangeVal->isEndOffsetValid = false;

    if(p1 != NULL) 
    {
        if (len != 0)
        {
            res = (char*)HSA_MEM_UTIL_Malloc(sizeof(char)*(len+1));
            strncpy(res, (const char*)p1, len);
            res[len] = '\0';
            startVal = strtoul(res, NULL, 10);
            HSA_MEM_UTIL_Free(res);
            rangeVal->isStartOffsetValid = true;
        }
        else
        {
            rangeVal->isStartOffsetValid = false;
        }

    }
    /*avoiding '-' char and reading the end val*/
    if(p2!= NULL && *(p2+1) != NULL)
    {
        rangeVal->isEndOffsetValid = true;
        endVal = strtoul(p2 + 1, NULL, 10);
    }
    else
    {
        rangeVal->isEndOffsetValid = false;
    }
    rangeVal->startOffset = startVal;
    rangeVal->endOffset= endVal;
    return;
}


/*******************************************************************************
 *
 *  Function Name : ReadFileSize
 *  Description   : processes get request.
 *  Parameters    : file path
 *  Changes       : None
 *  Returns       : size of file, -1 on error
 *
 ******************************************************************************/
static unsigned long ReadFileSize(_in_ char* file) {
    struct stat sb;

    if (stat(file, &sb) == -1) {
        perror("stat");
        return -1;
    }
    HSA_DBG_LOW(("size of %s is %lu bytes",file,(unsigned long)sb.st_size));
    return (unsigned long)sb.st_size;
}

/*******************************************************************************
 *
 *  Function Name : WorkHandler
 *  Description   : Handler function to proccess http request related to stream based on registered uri.
 *  Parameters    :
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
static void WorkHandler(_in_ void *p_param)
{
    HSA_INT_STATUS status = HSA_INT_STATUS_ERROR;
    HSA_HTTPSERVER_REQ_PARAMS req_params = {{0},{0}};
    HSA_URI_CB_PARAM *param = NULL;
    uint32_t count = 0;
    HSA_RANGE_PARAM range_val = {0};
    uint32_t req_file_size = 0;
    uint8_t header[HSA_HTTPSERVER_MAX_HEADER_SIZE] = {0};
    uint16_t header_len =HSA_HTTPSERVER_MAX_HEADER_SIZE;
    bool range_set = false;
    bool req_valid = false;

    HSA_DECLARE_FUNCTION("HSA_INT_UriCBWorkkHandler");
    HSA_ENTRY();
    workerThreadCnt++;

    param = (HSA_URI_CB_PARAM*)p_param;
    status = HSA_HTTPSERVER_UTIL_GetRequestParams(param->handle, &req_params);

    if(status != HSA_INT_STATUS_OK)
    {
        HSA_DBG_LOW(("path:%s method:%s",req_params.path,req_params.method));
        if(!strcmp((char*)req_params.method,"GET") || !strcmp((char*)req_params.method,"HEAD"))
        {
            /* Validate for the formats supported*/
            if((NULL != strstr((const char *)req_params.path,(const char *)HSA_VIDEO_FORMAT_MP4))
                 || (NULL != strstr((const char *)req_params.path,(const char *)HSA_VIDEO_FORMAT_MKV))
                 || (NULL != strstr((const char *)req_params.path,(const char *)HSA_VIDEO_FORMAT_FLV))
                 || (NULL != strstr((const char *)req_params.path,(const char *)HSA_VIDEO_FORMAT_AVI))
                 || (NULL != strstr((const char *)req_params.path,(const char *)HSA_VIDEO_FORMAT_TS))
                 || (NULL != strstr((const char *)req_params.path,(const char *)HSA_VIDEO_FORMAT_ts))
                 || (NULL != strstr((const char *)req_params.path,(const char *)HSA_VIDEO_FORMAT_M3U8))
                 || (NULL != strstr((const char *)req_params.path,(const char *)HSA_VIDEO_FORMAT_m3u8))
                 || (NULL != strstr((const char *)req_params.path,(const char *)HSA_VIDEO_FORMAT_MP3)))
            {
                 req_valid = true;
            }

            /* Parse the request & cache the information */
            param->request_header_count = 0;
            for (count = 0; count < MAX_HTTP_HEADERS; count++)
            {
                if (HTTPSERVER_STATUS_OK != (status = HTTPSERVER_API_GetHeaderById((HTTPSERVER_API_Connection_t)param->handle,
                                     count,
                                     &param->header_name[count],
                                     &param->header_name_len[count],
                                     &param->header_value[count],
                                     &param->header_value_len[count])))
                {
                    HSA_DBG_LOW(("HTTPSERVER_API_GetHeaderById current count %d, returned 0x%x",count, status));
                    break;
                }

                HSA_DBG_LOW(("Header[%d]: Name : [%s], Value : [%s]", count, param->header_name[count],
                                                                             param->header_value[count]));

                strlwc(param->header_name[count],param->header_name[count]);
                if(strcmp(param->header_name[count],"range") == 0 && (!strcmp((char*)req_params.method,"GET")))
                {
                    range_set = true;
                    ReadRequestParamRange((char *)param->header_value[count],&range_val);
                    HSA_DBG_LOW(("rangeStartOffset [%lu] rangeEndOffset [%lu] isStartOffsetValid=[%s] isEndOffsetValid=[%s]", 
                                 range_val.startOffset, range_val.endOffset, range_val.isStartOffsetValid?"yes":"no", range_val.isEndOffsetValid?"yes":"no"));
                }
                param->request_header_count++;
            }

            req_file_size = ReadFileSize((char *)req_params.path);
            
            if (range_set == true) 
            {
                /* if range_set is true then at least one of startOffset or endOffset will be set. */
                /* 1. if startOffset is not valid, then client sent a range like "-50" i.e. last 50 bytes */
                if (range_val.isStartOffsetValid == false)
                {
                    /* make sure we're not going beyond beginning of file */
                    if (range_val.endOffset > req_file_size)
                    {
                        HSA_ERROR(("client requested for offset bigger than file size, sending bad request status"));
                        req_valid = false;
                    }
                    else
                    {
                        range_val.startOffset = req_file_size - range_val.endOffset;
                        range_val.endOffset = req_file_size - 1;
                    }
                }
                /* 2. if enfdoffset is not valid, then set the file end as end offset i.e. client sent a range like "0-" or "100-" */
                if (range_val.isEndOffsetValid == false)
                {
                    range_val.endOffset = req_file_size;
                }
            }
            else if (range_set == false) 
            {
                /* client wants the entire file to be served */
                range_val.startOffset = 0;
                range_val.endOffset = req_file_size;
            }

            HSA_DBG_LOW(("For file: StartOffset=[%lu] EndOffset=[%lu]", range_val.startOffset, range_val.endOffset));

            /* Form response header */
            FormHttpResponseHeader(req_valid, range_set, &range_val, req_file_size,header,&header_len);

            /* Send response */
            status=HSA_HTTPSERVER_UTIL_SendResponse(param->handle, header, header_len, req_valid, &range_val, req_params.path);
        }
        else
        {
            HSA_ERROR(("Handling for %s method is not supported ",(char*)req_params.method));
        }
    }
    else
    {
        HSA_ERROR(("HSA_HTTPSERVER_UTIL_GetRequestParams failed with status %d",status));
    }

    HSA_MEM_UTIL_Free((void*)p_param);
    workerThreadCnt--;
    HSA_EXIT(status);
}

/*******************************************************************************
 *
 *  Function Name : HttpUriCB
 *  Description   : This function is registered with http for uri callback.
 *  Parameters    :
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static HSA_INT_STATUS HttpUriCB(_in_ HSA_HTTPSERVER_CONN_HANDLE handle)
{
    HSA_INT_STATUS status = HSA_INT_STATUS_OK;
    HSA_URI_CB_PARAM *p_param = NULL;

    HSA_DECLARE_FUNCTION("HttpUriCB");

    p_param = (HSA_URI_CB_PARAM*)HSA_MEM_UTIL_Malloc(sizeof(HSA_URI_CB_PARAM));

    if(p_param != NULL)
    {
        ThreadPoolJob job = {0};
        p_param->handle = handle;

        //printf("\n Active worker threads %u\n",workerThreadCnt);
        HSA_JobInit( &job, ( start_routine ) WorkHandler, ( void * )p_param );
        HSA_JobSetFreeFunction( &job, NULL );
        HSA_JobSetPriority( &job, HIGH_PRIORITY );

        if (HSA_INT_STATUS_OK != HSA_Add(HSA_GetThreadPooldata(), &job, NULL))
        {
            HSA_ERROR(("HttpUriCB : ThreadPoolAdd Failed !"));
            /* TODO: Report server is not handling the request */
            status = HSA_INT_STATUS_ERROR;
        }
    }
    else
    {
        status = HSA_INT_STATUS_OUT_OF_MEMORY;
    }

    return status;
}


/*******************************************************************************
 *
 *  Function Name : HSA_INT_SnapshotInit
 *  Description   : initializes stream functionalities.
 *  Parameters    :
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_INT_StreamInit(void)
{
    HSA_INT_STATUS status = HSA_INT_STATUS_ERROR;
    HSA_STRING_PARAM p_string_param = {NULL,0};
    uint8_t reg_uri[HSA_MAX_HTTP_STREAMING_REG_URI_LEN] = {0};

    HSA_DECLARE_FUNCTION("HSA_INT_SnapshotInit");
    HSA_ENTRY();

    if (f_stream_mutex == HSA_INVALID_MUTEX)
    {
        status = HSA_OS_UTIL_CreateMutex(&f_stream_mutex);
        if(status == HSA_INT_STATUS_OK)
        {
            p_string_param.p_data = reg_uri;
            p_string_param.length = HSA_MAX_HTTP_STREAMING_REG_URI_LEN;
            (void)HSA_CONFIG_UTIL_GetStrParam (HSA_CONFIG_PARAM_STR_STREAMING_HTTP_REG_URI,&p_string_param);
            sprintf((char*)p_string_param.p_data,"%s*",(char*)p_string_param.p_data);
            //printf("\n*********p_data[%s]*********\n",p_string_param.p_data);
            p_string_param.length++;

            status = HSA_HTTPSERVER_UTIL_RegisterUri(p_string_param.p_data,p_string_param.length,HttpUriCB);
            if (status != HSA_INT_STATUS_OK)
            {
                HSA_ERROR(("HSA_HTTPSERVER_UTIL_RegisterUri failed with status = %d",status));
                (void) HSA_OS_UTIL_DestroyMutex(f_stream_mutex);
            }
        }
        else
        {
            HSA_ERROR(("HSA_OS_UTIL_CreateMutex failed with status = %d",status));
        }
    }
    else
    {
        HSA_DBG_LOW(("Stream has alreay been initialized"));
        status = HSA_INT_STATUS_OK;
    }

    HSA_EXIT(status);

    return status;
}


/*******************************************************************************
 *
 *  Function Name : HSA_INT_SnapshotTerm
 *  Description   : Terminates snapshot functionalities.
 *  Parameters    :
 *  Changes       : None
 *  Returns       : HSA_INT_STATUS
 *
 ******************************************************************************/
HSA_INT_STATUS HSA_INT_StreamTerm(void)
{
    HSA_INT_STATUS status = HSA_INT_STATUS_ERROR;
    HSA_STRING_PARAM p_string_param = {NULL,0};
    uint8_t reg_uri[HSA_MAX_HTTP_STREAMING_REG_URI_LEN];

    HSA_DECLARE_FUNCTION("HSA_INT_SnapshotTerm");
    HSA_ENTRY();

    if (f_stream_mutex != HSA_INVALID_MUTEX)
    {
        memset(reg_uri,0,sizeof(reg_uri));
        p_string_param.p_data = reg_uri;
        p_string_param.length = HSA_MAX_HTTP_STREAMING_REG_URI_LEN;
        (void)HSA_CONFIG_UTIL_GetStrParam (HSA_CONFIG_PARAM_STR_STREAMING_HTTP_REG_URI,&p_string_param);
        sprintf((char*)p_string_param.p_data,"%s*",(char*)p_string_param.p_data);
        p_string_param.length++;

        status = HSA_HTTPSERVER_UTIL_DeRegisterUri (p_string_param.p_data);
        if(status == HSA_INT_STATUS_OK)
        {
            status = HSA_OS_UTIL_DestroyMutex(f_stream_mutex);
            f_stream_mutex = HSA_INVALID_MUTEX;
        }
        else
        {
            HSA_ERROR(("HSA_HTTPSERVER_UTIL_DeRegisterUri failed with status = %d",status));
        }
    }
    else
    {
        HSA_DBG_LOW(("Stream has alreay been terminated"));
        status = HSA_INT_STATUS_OK;
    }

    HSA_EXIT(status);

    return status;
}
