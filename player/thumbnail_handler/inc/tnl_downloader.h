#ifndef TNL_DOWNLOADER_H_
#define TNL_DOWNLOADER_H_

#include "tnl_common.h"
#include "tnl_mem.h"
#include "tnl_config.h"

typedef struct _TNL_HTTP_REQUEST_DETAILS
{
    /** the request url */
    const char objectUrl[TNL_CONFIG_HTTP_MAX_URL_LENGTH];
    bool is_init_segment;
    uint32_t initSegmentIndex;
    uint32_t segmentNum;
    uint32_t lastSegmentNumToBeDownloaded;
    const char* file_name_prefix;
    uint32_t    retryCount;
} TNL_HTTP_REQUEST_DETAILS;

typedef struct _TNL_OD_SEGMENT_INFO
{
    bool isInitSegment;
    uint32_t initSegmentIndex;
    uint32_t segmentNum;
    char* url;
} TNL_OD_SEGMENT_INFO;

typedef struct _TNL_OD_REQUEST_INFO
{
    int32_t total_count;
    TNL_OD_SEGMENT_INFO *segment_list;
} TNL_OD_REQUEST_INFO;

typedef struct _TNL_HTTP_DOWNLOAD_STATUS
{
    uint32_t status;
} TNL_HTTP_DOWNLOAD_STATUS;

typedef enum e_TNL_HTTP_TRANSFER_STATE {
    TNL_HTTP_TRANSFER_UNDEF = 0,
    TNL_HTTP_TRANSFER_IN_PROGRESS,
    TNL_HTTP_TRANSFER_CANCELLED,
    TNL_HTTP_TRANSFER_LAST_VALUE
} TNL_HTTP_TRANSFER_STATE;

/** status return values for http requests */
typedef enum e_TNL_ASYNC_RESULT {
    TNL_ASYNC_RESULT_COMPLETE = 0,
    TNL_ASYNC_RESULT_CANCELLED = -1,
    TNL_ASYNC_RESULT_NETWORK_UNAVAILABLE = -2,
    TNL_ASYNC_RESULT_SERVER_UNREACHABLE = -3,
    TNL_ASYNC_RESULT_DNS_LOOKUP_FAILED = -4,
    TNL_ASYNC_RESULT_PROXY_UNREACHABLE = -5,
    TNL_ASYNC_RESULT_TIMEOUTED = -6,
    TNL_ASYNC_RESULT_GOT_NOTHING = -7
} TNL_ASYNC_RESULT;

SYSTEM_STATUS TNL_DOWNLOADER_Init();

SYSTEM_STATUS TNL_DOWNLOADER_Term();

SYSTEM_STATUS TNL_DOWNLOADER_Download(TNL_HTTP_REQUEST_DETAILS *requestDetails);

SYSTEM_STATUS TNL_DOWNLOADER_CancelDownload();

SYSTEM_STATUS TNL_DOWNLOADER_CancelDownloadSync();

SYSTEM_STATUS TNL_DOWNLOADER_WriteDummySegment(TNL_HTTP_REQUEST_DETAILS *reqDetails);

uint32_t TNL_DOWNLOADER_GetMaxParallelDownloadCount();

SYSTEM_STATUS TNL_DOWNLOADER_DownloadSync(TNL_OD_REQUEST_INFO *od_request_info);

TNL_HTTP_TRANSFER_STATE TNL_DOWNLOADER_GetDownloadStatus();

#endif
