#ifndef TNL_API_H_
#define TNL_API_H_

#include "system_common.h"
#include "stdbool.h"

#define TNL_API_ID (1) /*!< @brief File id for avcu_api.h for creating specific statuses */

/** Error status definitions for entire TNL components. Values are explicit and
in hexadecimal for easy reference when appear in DIAG traces. */
#ifndef TNL_COMP_ID
#define TNL_COMP_ID (100U)
#endif
#define TNL_ERR_STAT(val, severity) (SYSTEM_MAKE_COMPONENT_STATUS(TNL_COMP_ID, TNL_API_ID, (severity), (val))) /*!< @brief RMF return status values */

/** @brief TNL_API success return values. */

#define TNL_API_STATUS_OK                                          (SYSTEM_MAKE_COMPONENT_STATUS(TNL_COMP_ID, TNL_API_ID, SEVERITY_NONE,0))
/** @brief TNL_API failure return values. */
#define TNL_API_STATUS_FAILURE                                     TNL_ERR_STAT(0x2U, SEVERITY_SEVERE)

/* Construct decode file path given the index */
#define GET_SEG_DECODE_FILE_PATH(file_path, index)                                      \
            sprintf(file_path, "%s%04d%s",                                              \
                    gTnlWorkerInfo.decoded_iframe_storage_filename_prefix_with_path,    \
                    index,                                                              \
                    gTnlWorkerInfo.decoded_iframe_storage_filename_suffix);

#define GET_SEG_DECODE_FILE_PATH_WITH_PREFIX(file_path, index)                                      \
            sprintf(file_path, "file://%s%04d%s",                                              \
                    gTnlWorkerInfo.decoded_iframe_storage_filename_prefix_with_path,    \
                    index,                                                              \
                    gTnlWorkerInfo.decoded_iframe_storage_filename_suffix);

#define GET_SEG_DOWNLOAD_FILE_PATH(file_path, index)                                      \
            sprintf(file_path, "%s%d%s",                                              \
                    gTnlWorkerInfo.segment_filename_prefix_with_path,    \
                    index,                                                              \
                    gTnlWorkerInfo.segment_filename_suffix);

/* decoded files are in path /tmp/thumbnail/decoded/imgxxxx.ppm */
#define MAX_TNL_URL_LEN (128)

/** @brief Event types passed to session callback */
typedef enum TNL_EVENT_TYPE_Tag
{
    TNL_EVENT_TYPE_UNDEF                   = 0U,
    TNL_EVENT_TYPE_REQUEST_IFRAME_DETAILS,
    TNL_EVENT_TYPE_REQUEST_DECODE,
    TNL_EVENT_TYPE_REQUEST_POSITION_PARAM,
    TNL_EVENT_TYPE_LAST
} TNL_EVENT_TYPE;

/* Below structures can  be used to represent iframe segments and init URI for DASH playback.*/
/*
 * !!!Note: Any change in AVCU_IFRAME_SEGMENT_INIT_INFO structure needs change in TNL_SEGMENT_INIT_INFO
 * structure too. */
typedef struct TNL_SEGMENT_INIT_INFO_Tag
{
    uint32_t segmentListStartIndex; ///< Start index within ABR_IFRAME_SEGMENT_INFO list.
    uint32_t segmentListCount;      ///< Count from the start index.
    uint64_t duration;              ///< Duration of the period within the asset.
    unsigned char* uri;             ///< Init URI of that period.
    uint32_t uriLength;             ///< Init URI Length.
    uint64_t segmentId;             /* As of now, tnl is not using this variable from this structures. */
    bool is_downloaded;
} TNL_SEGMENT_INIT_INFO;

/* !!!Note: Any change in AVCU_IFRAME_SEGMENT_INFO structure needs change in TNL_SEGMENT_INFO
 * structure too. */
typedef struct TNL_SEGMENT_INFO_Tag
{
    uint64_t targetOffset;     ///< Time offset to which this Segment Id is mapped. Eg:  0 10          20         30
    uint64_t segmentId;        ///< The actual Segment ID.                          Eg:  2 3           4          5
    uint64_t timeUntilSegment; ///< Time until the start of this segment.           Eg:  0 12 => 18    18 => 24   30 => 36
    uint32_t initSegIndex;
} TNL_SEGMENT_INFO;

/* Below structure can  be used to represent iframe segment range and init URI for DASH playback.
 * !!!Note: Any change in AVCU_API_IFRAME_INFO structure needs change in this
 * structure too. */
typedef struct TNL_IFRAME_INFO_Tag
{
    TNL_SEGMENT_INFO *iframeSegmentList;//< Segment info array for the preferred seek interval.
    uint32_t iframeSegmentListCount;      //< Segment info array size.
    TNL_SEGMENT_INIT_INFO *iframeSegmentInitList;//< Init Segment List
    uint32_t iframeSegmentInitCount; //< Init Segment array size.
} TNL_IFRAME_INFO;

/** @brief A structure containing information about the iframes of the asset being played. */
typedef struct TNL_ASSET_INFO_Tag
{
    uint32_t                avcuSessionHandle;    /*!< @brief avcu session handle for the current playnack. */
    TNL_IFRAME_INFO        iframeInfo;            /*!< @brief iframe init urls for the current playnack. */
} TNL_ASSET_INFO;

typedef struct TNL_DCANDCL_REQ_Tag
{
    int32_t start_segment;
    int32_t segment_count;
    int32_t frame_limit;
    int32_t del_start_segment;
    int32_t del_segment_count;
} TNL_DCANDCL_REQ;

typedef struct TNL_DECODE_RESP_Tag
{
    uint32_t frame_indx;
    uint32_t frame_pos;
    uint8_t frame_url[MAX_TNL_URL_LEN];
} TNL_DECODE_RESP;

typedef struct _tnl_iframe_info_per_period_
{
    uint64_t period_duration;
    uint32_t segment_count;
}TNL_IFRAME_INFO_PER_PERIOD;

typedef struct _tnl_segment_window_
{
    int32_t start_index;
    int32_t end_index;
}TNL_SEGMENT_WINDOW;

typedef struct _tnl_last_decode_request_
{
    int32_t start_index;
    uint32_t segment_count;
}TNL_LAST_DECODE_REQUEST;

typedef struct _tnl_failed_segment_info_
{
    uint32_t  count;
    int32_t   *index_list;
}TNL_FAILED_SEGMENT_INFO;


/*** <Structure for TNL diagnostics params.> ***/
typedef struct _tnl_diagnostics_
{
    uint32_t                                    total_num_of_iframes;
    TNL_IFRAME_INFO_PER_PERIOD                  *iframe_info_per_period;
    TNL_SEGMENT_WINDOW                          desired_segment_window;
    TNL_SEGMENT_WINDOW                          actual_segment_window;
    TNL_SEGMENT_WINDOW                          decode_segment_window;
    TNL_LAST_DECODE_REQUEST                     last_decode_request_from_app;
#if 0 //TBD: Failed download and decode segment details will be implemented later.
    TNL_FAILED_SEGMENT_INFO                     dwnld_failed_segment_info;
    TNL_FAILED_SEGMENT_INFO                     decode_failed_segment_info;
#endif
}TNL_DIAGNOSTICS;

typedef SYSTEM_STATUS (* TNL_API_SessionCallback)(uint32_t sessionHandle,
                                                TNL_EVENT_TYPE eventType,
                                                const uint8_t *eventData
                                                );

SYSTEM_STATUS TNL_API_RegisterCallback(uint32_t avcuSessionHandle, TNL_API_SessionCallback callback);

/**  @brief Initialize the interface.
 *  @retval #TNL_API_STATUS_OK if completed successfully, other status value if an error occurred
 */
SYSTEM_STATUS   TNL_API_Init(void);


/**  @brief Terminate the interface.
 *  @retval #TNL_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS   TNL_API_Term(void);

/**  @brief Set the AVCU session handle to TNL handler and start TNL worker and http threads.
 *  @retval #TNL_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS TNL_API_SetAVCUSessionAndStart(uint32_t avcuSessionHandle, TNL_API_SessionCallback callback,uint32_t prefSeekInterval);

/**  @brief Reset the AVCU session handle in TNL handler and stop TNL worker and http threads.
 *  @retval #TNL_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS TNL_API_ResetAVCUSessionAndStop(uint32_t avcuSessionHandle);

/**  @brief Pass ABR Asset info to TNL handler for reading the iframe list and starting the iframe downloads.
 *  @retval #TNL_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS TNL_API_ABRAssetInfo(TNL_ASSET_INFO* assetInfo);

/**  @brief Notify position change to TNL handler
 *  @retval #TNL_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS TNL_API_NotifyPositionChange(uint32_t avcuSessionHandle, uint64_t position);

/**  @brief Request memory from TNL handler for storing the init segment url.
 *  @retval #pointer to the allocated memory.
 */
void *TNL_API_RequestMemory(size_t size);

/**  @brief Request for freeing the memory allocated from TNL handler for storing the init segment url.
 *  @retval #none.
 */
void TNL_API_FreeMemory(void *mem_ptr);

/**  @brief API to request for decode of Iframes from a start index to an end index. .
 *  @retval #TNL_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS TNL_API_DecodeAndCleanUp(uint32_t avcuSessionHandle, TNL_DCANDCL_REQ *tnl_dcandcl_req, TNL_DECODE_RESP *tnl_decode_resp);


/* Below 2 APIs used for only TNL Diagonstics.
    1. TNL_API_GetIframeInitCount
    2. TNL_API_GetDiagnosticsInfo
 */

/**  @brief API for getting total number of Iframe Init Segments.
 *  @retval #total_no_of_iframe_init segments either non-zero or zero based on no_of_total_iframes.
 */
uint32_t TNL_API_GetIframeInitCount(void);

/**  @brief API to read thumbnail trickmode diagnostics info.
 *  @retval #TNL_API_STATUS_OK if completed successfully, other status value if an error occurred.
 */
SYSTEM_STATUS TNL_API_GetDiagnosticsInfo(TNL_DIAGNOSTICS *tnl_diag_data);

#endif
