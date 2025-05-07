
#include <stdio.h>
#include <string.h>
#include "type.h"
#include "apitype.h"
#include "apirtc.h"
#include "cmi_cmm.h"
#include "mem_obj.h"
#include "http_resp_export.h"
#include "httpsm.h"
#include "http_sgw.h"
#include "http_resp_internal.h"
#include "rtc.h"
#include "http_diagnostics.h"


#ifdef FEATURE_DEBUG_DIAGNOSTICS

static int g_http_diag_list_index = 0;

HTTP_DIAG_INFO g_http_diag_list[MAX_HTTP_DIAG_INFO];

OS_EVENT * g_http_diag_sem;

static const char *f_httpDiagMonthNames[12] =
{
  "Jan", "Feb", "Mar", "Apr", "May", "Jun",
  "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
};



void InitHttpDiagSession(void)
{
    UBYTE error_flag;

    g_http_diag_sem = OSSemCreate(1);

    OSSemPend (g_http_diag_sem, OS_NO_TIMEOUT, &error_flag);

    memset(g_http_diag_list,0x0,MAX_HTTP_DIAG_INFO*sizeof(HTTP_DIAG_INFO));

    (void)OSSemPost(g_http_diag_sem);
}


HTTP_DIAG_HANDLE GetFreeHttpDiagSession(void)

{
    UBYTE error_flag;
    HTTP_DIAG_HANDLE HttpDiagHandle = NULL;

    OSSemPend (g_http_diag_sem, OS_NO_TIMEOUT, &error_flag);

    if(MAX_HTTP_DIAG_INFO == g_http_diag_list_index )
        g_http_diag_list_index = 0;


    while(g_http_diag_list_index < MAX_HTTP_DIAG_INFO)
    {
        HttpDiagHandle = (HTTP_DIAG_HANDLE)&(g_http_diag_list[g_http_diag_list_index]);
        memset(HttpDiagHandle,0x0,sizeof(HTTP_DIAG_INFO));
        g_http_diag_list_index++;
        break;
     }

    (void)OSSemPost(g_http_diag_sem);

    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "GetFreeHttpDiagSession",
                "HttpDiagHandle = [%p]",
                HttpDiagHandle));


    return HttpDiagHandle;

}



void GetCurrentDateAndTime(BYTE * datetime)
{
  NDS_TIME ndsTime = {0};
  struct tm ansiTime ;

  memset(&ansiTime,0x0,sizeof(struct tm));

  (void)GetUtcNdsCurrentTime(&ndsTime);
  (void)ConvertUtcTimeToLocalTime(&ndsTime); /* don't care if fail */

  (void)ConvertNdsTimeToAnsiTime(&ndsTime, &ansiTime); /* always returns OK */

  /* Now expand the ANSI time to the HTTP Date & Time string */
  (void)sprintf((char *)datetime,
                "%02d %s %04d %02d:%02d:%02d",
                ansiTime.tm_mday,
                f_httpDiagMonthNames[ansiTime.tm_mon],
                ansiTime.tm_year + 1900,
                ansiTime.tm_hour,
                ansiTime.tm_min,
                ansiTime.tm_sec);
}

BOOLEAN IsItAFailure(HTT_RESULT result)
{

    BOOLEAN status = FALSE;

    switch(result)
    {
        case HTT_RESPONSE_RECVD_WITH_PAYLOAD:
        case HTT_ACCEPTED_FOR_PROCESSING:
        case HTT_NEW_RESOURCE_CREATED:
        case HTT_RESOURCE_MOVED:
        case HTT_RESOURCE_REDIRECTED:
        case HTT_RESOURCE_NOT_MODIFIED:  /* valid only for GET method */
        case HTT_UNAUTHORISED_ACCESS:
        {
            status = FALSE;
        }
        break;

        case HTT_RESPONSE_RECVD_WITH_OUT_PAYLOAD:
        case HTT_BAD_REQUEST:
        case HTT_ACCESS_FORBIDDEN:
        case HTT_CONTENT_GONE:
        case HTT_CONTENT_NOT_FOUND:
        case HTT_SERVER_ERROR:
        case HTT_UNSPECIFIED_ERROR:
        case HTT_IP_NETWORK_DOWN:
        case HTT_SOCKET_CONNECTION_ERROR:
        case HTT_DATA_CORRUPTION:
        case BAD_REQUEST:
        case HTT_NO_INTERNAL_RESOURCE:
        case HTT_DNS_NAME_RESOLVE_ERROR:
        case HTT_REQUESTED_RANGE_NOT_SUPPORTED:
        case HTT_REQ_ABORTED_BY_CLIENT:
        default:
        {
            status = TRUE;
        }
        break;

    }

    return status;

}


/*******************************************************************************
 *
 *  Function Name : ReportDiagnosticParameter
 *  Description   : This function will set the VOD diagnostic parameters.
 *
 *
 *  Parameters    : Input : DIAGNOSTIC_TYPE diag_type
 *                          void *parameter
 *
 *  Changes       :
 *  Returns       : None.
 *
 ******************************************************************************/
void UpdateHttpDiagnosticInfo(HTTP_SESSION* HttpSession, HTT_RESULT result)
{
    HTTP_DIAG_HANDLE HttpDiagHandle = NULL;
    UBYTE error_flag;
    UBYTE *InputUrl;

    if(!IsItAFailure(result))
        return;


    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "UpdateHttpDiagnosticInfo",
                "result = [%d]",
                result));

    HttpDiagHandle = GetFreeHttpDiagSession();

    OSSemPend (g_http_diag_sem, OS_NO_TIMEOUT, &error_flag);

    if(NULL != HttpDiagHandle)
    {
        if (CMIMemoryLock(HttpSession->Request.URL_tag, (void**)&InputUrl) == OK)
        {
            memcpy(HttpDiagHandle->RequestUri,InputUrl,MAX_PATH_LEN-1);
            HttpDiagHandle->RequestUri[MAX_PATH_LEN-1] = '\0';
            CMIMemoryUnlock(HttpSession->Request.URL_tag);
        }

        HttpDiagHandle->StatusCode  = HttpSession->parsed_response.status_code;
        HttpDiagHandle->ContentSize = HttpSession->parsed_response.content.size;
        strcpy(HttpDiagHandle->Failure,HttpFailure[result]);
        GetCurrentDateAndTime(HttpDiagHandle->FailureTime);
        HttpDiagHandle->InUse   = TRUE;

    }

    (void)OSSemPost(g_http_diag_sem);
}


STATUS FetchHttpDiagnosticInfo(UBYTE * buf,USHORT buffer_size)
{
    UBYTE error_flag;
    HTTP_DIAG_HANDLE HttpDiagHandle = NULL;
    int i =0;
    ULONG length = 0;
    BYTE *buffer;

    buffer=(BYTE *)buf;

    UBYTE StartHeader[]="***************** Http Debug Starts ***********************\n";
    UBYTE   EndHeader[]="*****************  Http Debug Ends  ***********************\n";

    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                "FetchHttpDiagnosticInfo",
                "entry"));


    OSSemPend (g_http_diag_sem, OS_NO_TIMEOUT, &error_flag);

    memset(buffer,0x0,buffer_size);

    snprintf(buffer+length,buffer_size-length,"%s",StartHeader);
    length = strlen(buffer);


    while(i < MAX_HTTP_DIAG_INFO)
    {
        HttpDiagHandle = (HTTP_DIAG_HANDLE)&(g_http_diag_list[i]);

        if(HttpDiagHandle->InUse)
        {
            snprintf(buffer+length,buffer_size-length," Instance  = [%d]\n",i);
            length = strlen(buffer);

            snprintf(buffer+length,buffer_size-length," Request  = [%s]\n",HttpDiagHandle->RequestUri);
            length = strlen(buffer);

            snprintf(buffer+length,buffer_size-length," StatusCode = [%lu]\n",HttpDiagHandle->StatusCode);
            length = strlen(buffer);

            snprintf(buffer+length,buffer_size-length," ContentSize = [%llu]\n",HttpDiagHandle->ContentSize);
            length = strlen(buffer);

            snprintf(buffer+length,buffer_size-length," Failure = [%s]\n",HttpDiagHandle->Failure);
            length = strlen(buffer);

            snprintf(buffer+length,buffer_size-length," FailureTime = [%s]\n",HttpDiagHandle->FailureTime);
            length = strlen(buffer);

        }

        i++;

    }

    snprintf(buffer+length,buffer_size-length,"%s",EndHeader);
    length = strlen(buffer);

    (void)OSSemPost(g_http_diag_sem);

    HTTPC_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "FetchHttpDiagnosticInfo",
            "Final MSG %s",buffer));

    return OK;

}

#else

void InitHttpDiagSession(void){}

void UpdateHttpDiagnosticInfo(HTTP_SESSION* HttpSession, HTT_RESULT result){}

STATUS FetchHttpDiagnosticInfo(UBYTE * buffer,USHORT buffer_size){return NOT_OK;}

#endif



