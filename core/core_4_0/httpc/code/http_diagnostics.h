
#ifndef HTTP_DIAGNOSTICS_H
#define HTTP_DIAGNOSTICS_H


#ifndef MAX_HTTP_DIAG_INFO
#define MAX_HTTP_DIAG_INFO 6
#endif

/* CQ1725235: Astro wishlist URL for requesting HTTP object acquisition
 *            may not require to be greater than 5k. */
#ifdef MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH
#if MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH > (5 *1024)
#err_server_request_URL_length_should_not_exceed_5k_please
#endif
#define MAX_PATH_LEN                   (MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH)
#else
#define MAX_PATH_LEN                   (1024)
#endif

#define FAILURE_REASON_CODE_LENGTH 40
#define FAILURE_TIME_LENGTH 40


const BYTE *HttpFailure[FAILURE_REASON_CODE_LENGTH] =

{
    (BYTE *)  "HTT_RESPONSE_RECVD_WITH_PAYLOAD",
    (BYTE *)  "HTT_RESPONSE_RECVD_WITH_OUT_PAYLOAD",
    (BYTE *)  "HTT_ACCEPTED_FOR_PROCESSING",
    (BYTE *)  "HTT_NEW_RESOURCE_CREATED",
    (BYTE *)  "HTT_RESOURCE_MOVED",
    (BYTE *)  "HTT_RESOURCE_REDIRECTED",
    (BYTE *)  "HTT_RESOURCE_NOT_MODIFIED",
    (BYTE *)  "HTT_BAD_REQUEST",
    (BYTE *)  "HTT_ACCESS_FORBIDDEN",
    (BYTE *)  "HTT_CONTENT_GONE",
    (BYTE *)  "HTT_CONTENT_NOT_FOUND",
    (BYTE *)  "HTT_SERVER_ERROR",
    (BYTE *)  "HTT_UNSPECIFIED_ERROR",
    (BYTE *)  "HTT_IP_NETWORK_DOWN",
    (BYTE *)  "HTT_SOCKET_CONNECTION_ERROR",
    (BYTE *)  "HTT_DATA_CORRUPTION",
    (BYTE *)  "BAD_REQUEST",
    (BYTE *)  "HTT_NO_INTERNAL_RESOURCE",
    (BYTE *)  "HTT_UNAUTHORISED_ACCESS",
    (BYTE *)  "HTT_DNS_NAME_RESOLVE_ERROR",
    (BYTE *)  "HTT_REQUESTED_RANGE_NOT_SUPPORTED",
    (BYTE *)  "HTT_REQ_ABORTED_BY_CLIENT"
} ;


typedef struct _http_diag_info
{
    BYTE        RequestUri[MAX_PATH_LEN];
    BYTE        Failure[FAILURE_REASON_CODE_LENGTH];
    BYTE        FailureTime[FAILURE_TIME_LENGTH];
    ULONG       StatusCode;
    ULONG_ULONG ContentSize;
    BOOLEAN     InUse;

}HTTP_DIAG_INFO;


typedef HTTP_DIAG_INFO* HTTP_DIAG_HANDLE;


void InitHttpDiagSession(void);
HTTP_DIAG_HANDLE GetFreeHttpDiagSession(void);
void UpdateHttpDiagnosticInfo(HTTP_SESSION* HttpSession, HTT_RESULT result);
STATUS FetchHttpDiagnosticInfo(UBYTE * buffer,USHORT buffer_size);

void GetCurrentDateAndTime(BYTE * datetime);
BOOLEAN IsItAFailure(HTT_RESULT result);


#endif

