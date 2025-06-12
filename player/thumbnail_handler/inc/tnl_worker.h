#ifndef TNL_WORKER_H_
#define TNL_WORKER_H_

#include "systemitc_api.h"
#include "systemutil_thread.h"
#include "systemalarm.h"
#include "tnl_api.h"
#include "tnl_common.h"
#include "tnl_mem.h"
#include "tnl_downloader.h"

typedef struct __ITC_AssetInfoPayload
{
    TNL_ASSET_INFO assetInfo;
} ITC_AssetInfoPayload;

typedef struct __ITC_DownloadStatusPayload
{
    TNL_HTTP_REQUEST_DETAILS *reqDetails;
    TNL_ASYNC_RESULT response;
} ITC_DownloadStatusPayload;

typedef struct __ITC_DecodeRequestPayload
{
    uint32_t avcuSessionHandle;
    int32_t startSegment;
    int32_t segmentCount;
    int32_t frameLimit;
    int32_t delStartSegment;
    int32_t delSegmentCount;
} ITC_DecodeRequestPayload;

typedef struct __ITC_PositionChangePayload
{
    uint64_t position;
} ITC_PositionChangePayload;

typedef struct __ITC_UpdateActWindowPayload
{
    TNL_HTTP_REQUEST_DETAILS *reqDetails;
} ITC_UpdateActWindowPayload;

typedef union __ITC_Payload
{
    ITC_AssetInfoPayload assetinfo_payload;
    ITC_DownloadStatusPayload downloadstatus_payload;
    ITC_DecodeRequestPayload decode_request_payload;
    ITC_PositionChangePayload position_payload;
    ITC_UpdateActWindowPayload update_actWindow_payload;
} ITC_Payload;

typedef enum __ITC_MessageId
{
    ITC_MSG_ID_TNL_EXIT_THREAD,
    ITC_MSG_ID_TNL_ASSET_INFO,
    ITC_MSG_ID_TNL_DOWNLOAD_STATUS,
    ITC_MSG_ID_TNL_DECODE_AND_CLEANUP_REQUEST,
    ITC_MSG_ID_TNL_POSITION_CHANGE,
    ITC_MSG_ID_TNL_UPDATE_ACT_WINDOW,
    ITC_MSG_ID_TNL_LAST_MSG
} ITC_MessageId;

typedef struct __ThreadPrivateData
{
    SYSTEMITC_API_QUEUE * p_itc_queue;
} ThreadPrivateData;

SYSTEM_STATUS TNL_WORKER_Init(uint32_t sessionHandle, TNL_API_SessionCallback callback, uint32_t prefSeekInterval);
SYSTEM_STATUS TNL_WORKER_Term();
SYSTEM_STATUS TNL_WORKER_SendAssetInfo(TNL_ASSET_INFO* assetInfo);
SYSTEM_STATUS TNL_WORKER_SendDownloadStatus(TNL_HTTP_REQUEST_DETAILS *reqDetails, TNL_ASYNC_RESULT downloadStatus);
SYSTEM_STATUS TNL_WORKER_SendDecodeAndCleanupRequest(uint32_t avcuSessionHandle, TNL_DCANDCL_REQ *tnl_dcandcl_req, TNL_DECODE_RESP *tnl_decode_resp);
SYSTEM_STATUS TNL_WORKER_NotifyPositionChange(uint64_t position);
void TNL_WORKER_SetTerminationStatus(bool terminationStatus);

/* Below 2 functions used for TNL diagnostics only.
      1. TNL_WORKER_GetIframeInitCount
      2. TNL_WORKER_GetDiagnosticsInfo
 */
uint32_t TNL_WORKER_GetIframeInitCount(void);
SYSTEM_STATUS TNL_WORKER_GetDiagnosticsInfo(TNL_DIAGNOSTICS *tnl_diag_info);

#endif
