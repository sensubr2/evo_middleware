/*
 * Copyright (c) 2011: NDS Limited
 *
 * P R O P R I E T A R Y  &  C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with any
 * other associated intellectual property rights are vested in NDS Limited and
 * may not be used except in accordance with the terms of the licence that you
 * have entered into with NDS Limited. Use of this material without an express
 * licence from NDS Limited shall be an infringement of copyright and any other
 * intellectual property rights that may be incorporated with this material.
 *
 * $Id: $
 */
#ifndef __ABR__
#define __ABR__



/**
 * This file contains the details of the ABR API C interface.  The API consists
 * of a set of functions to create, destroy and modify an ABR session and a set
 * of callback functions which provide progress, data and error information to
 * the caller.
 */

#ifdef __GNUC__
#include <stdbool.h>
#include <stdint.h>
typedef uint8_t abr_uint8_t;
typedef uint16_t abr_uint16_t;
typedef uint32_t abr_uint32_t;
typedef uint64_t abr_uint64_t;
typedef int8_t abr_int8_t;
typedef int16_t abr_int16_t;
typedef int32_t abr_int32_t;
typedef int64_t abr_int64_t;
#else
typedef unsigned __int8 abr_uint8_t;
typedef unsigned __int16 abr_uint16_t;
typedef unsigned __int32 abr_uint32_t;
typedef unsigned __int64 abr_uint64_t;
typedef __int8 abr_int8_t;
typedef __int16 abr_int16_t;
typedef __int32 abr_int32_t;
typedef __int64 abr_int64_t;
#endif



// Defines - must be at global scope for MISRA

/** A constant representing an undefined PTS value. */
#define ABR_PTS_90_KHZ_UNDEFINED 0xFFFFFFFFFFFFFFFFULL

/** Used to determine whether bursting should be implemented. */
#define ABR_DISABLE_BURST -1

/** return values for preprocessing of a chunk. */
#define PREPROCESSING_NO_CALLBACK -2        /** For when no callback is set by the host app. */
#define PREPROCESSING_FAILED -1             /** For when there is a callback, but its preprocessing had failed. */
#define PREPROCESSING_NOT_DONE 0            /** For when there is a callback, but no preprocessing was done for whatever reason (such as clear content). */
#define PREPROCESSING_SUCCESSFUL 1          /** For when there is a callback, and preprocessing has been achieved successfully. */

/** Constant to use if a config parameter is not set */
#define ABR_CONFIG_PARAMETER_NOT_SET 0

/** This is now deprecated */
#define ABR_AFTER_CHANGE_TUNE_TIME_USE_LOWEST_BITRATE ABR_CONFIG_PARAMETER_NOT_SET

#define ABR_DROP_TO_LOWEST_BITRATE 0 /** Use the lowest bitrate on tune/seek if _afterChangeTuneTimeMs is ABR_CONFIG_PARAMETER_NOT_SET. */
#define ABR_CHOOSE_FIRST_BITRATE 1 /** Use the first bitrate on tune/seek if _afterChangeTuneTimeMs is ABR_CONFIG_PARAMETER_NOT_SET. */

/** A constant representing a not defined value for UtcInstant**/
#define UTC_INSTANT_INDEFINITE 0xFFFFFFFFFFFFFFFFULL

/** Constant for ABR_SUBCHANNEL_DETAIL to ignore the subchannel */
#define IGNORE_SUBCHANNEL 0
/** Constant for ABR_SUBCHANNEL_DETAIL to use the subchannel */
#define USE_SUBCHANNEL 1
/** Constant for ABR_SUBCHANNEL_DETAIL to show which subchannel is currently selected */
#define CURRENT_SUBCHANNEL 2

/** Value used to signal the pre-processing was successful */
#define ABR_PREPROCESS_RESULT_SUCCESS 0
#define ABR_PREPROCESS_RESULT_PENDING -1
#define ABR_PREPROCESS_RESULT_FAILED 1

/** Length of a URL in the ABR_SEGMENT_INFO buffer */
#define ABR_SEGMENT_INFO_URL_BUFFER_SIZE 2048

/** Constant for ABR_STREAM_DETAIL to ignore the stream */
#define IGNORE_STREAM 0
/** Constant for ABR_STREAM_DETAIL to use the stream */
#define USE_STREAM 1

/** Extract the NAL type from the first byte of the NAL */
#define ABR_GET_NAL_TYPE(nalTypeByte) ((nalTypeByte) & 0x1F)

/** Logging levels */
/** 8 bits priority | 16 bits reserved | 8 bits level **/
#define ABR_LOG_PRIORITY_DEFAULT    0 /** Used by default for all logs **/
#define ABR_LOG_PRIORITY_PRODUCTION 1 /** Used in production logs **/
#define ABR_LOG_ERROR 0
#define ABR_LOG_WARNING 1
#define ABR_LOG_MILESTONE 2
#define ABR_LOG_MESSAGE 3
#define ABR_LOG_TRACE 4

/** A constant for the live position in relation to the asset end point. */
#define ABR_SEEK_LIVE 0

/** AbrStop values */

/** Default behaviour, just stop delivery out of the library */
#define ABR_STOP_DELIVERY 0
/** Stop delivery from the library and all network communication */
#define ABR_STOP_RECEIPT 1
/** Discard contents of delivery buffer */
#define ABR_STOP_DISCARD_BUFFERED 2
/** Discard pointer file and other metadata (requires channel change to resume) */
#define ABR_STOP_DISCARD_METADATA 4
/** Use callback function to notify stop has completed rather than blocking */
#define ABR_STOP_ASYNCHRONOUS 8
/** Only start delivery once the next segment is at the initial tuning position */
#define ABR_STOP_RESYNC 16

/** Come to a full stop but keep metadata to allow a seek to resume */
#define ABR_STOP_MOSTLY (ABR_STOP_RECEIPT | ABR_STOP_DISCARD_BUFFERED)
/** Come to a full stop, discarding everything */
#define ABR_STOP_FULLY (ABR_STOP_RECEIPT | ABR_STOP_DISCARD_BUFFERED | ABR_STOP_DISCARD_METADATA)

/// Bit set to indicate that the ABR library must parse the PSI (in MPEG-2 TS content) when reporting available media
#define ABR_METADATA_PARSE_PSI 1
/// Bit set to indicate that the ID3 Header will be stripped
#define ABR_METADATA_PARSE_ID3_HEADER_STRIPPED 2

/// ABI changing define detection

#ifdef ABR_INTERNAL_DRM_HANDLING
// Internal DRM Handling involves ABR session tracking cipher block chaining and polarity
#define ABR_ABI1 IntDrm
#else
// External DRM Handling involves DRM agent tracking cipher block chaining and managing key selection
#define ABR_ABI1 ExtDrm
#endif

#ifdef ABR_USE_STREAM_FLAGS
// Extra parameter of data callbacks
#define ABR_ABI2 StrmFlg
#else
#define ABR_ABI2 NoFlg
#endif
#define ABR_ABI3 NoSS

/**
 * Defines a custom AbrCreateSession name to allow mismatches in these settings to be detected.
 * Add more ABR_ABI values for other incompatible changes.
 * Trying to link application and library with different settings must fail!
 * Multi-stage macro needed to expand values correctly.
 * Link failure will reference AbrCreateSession_AbiXXX, reporting the attempted settings.
 */
#define AbrCreateSessionAbi2(abi1, abi2, abi3) AbrCreateSession_Abi ## abi1 ## abi2 ## abi3
#define AbrCreateSessionAbi(abi1, abi2, abi3) AbrCreateSessionAbi2(abi1, abi2, abi3)
#define AbrCreateSession AbrCreateSessionAbi(ABR_ABI1, ABR_ABI2, ABR_ABI3)

/*Set of DRM System Ids being passed to host system*/
#define ABR_DRM_WIDEVINE_SYSTEM_ID    "Widevine"
#define ABR_DRM_PLAYREADY_SYSTEM_ID   "Playready"
#define ABR_DRM_VGDRM_SYSTEM_ID       "VGDRM"
#define ABR_DRM_MARLIN_SYSTEM_ID      "Marlin"
#define ABR_DRM_VERIMATRIX_SYSTEM_ID  "Verimatrix"
#define ABR_DRM_NAGRA_SYSTEM_ID       "Nagra"
#define ABR_DRM_IRDETO_SYSTEM_ID      "Irdeto"
#define ABR_DRM_CLEARKEY_SYSTEM_ID    "Clearkey"
#define ABR_DRM_FAIRPLAY_SYSTEM_ID    "Fairplay"
#define ABR_DRM_CHINADRM_SYSTEM_ID    "ChinaDrm"
#define ABR_DRM_UNKNOWN_SYSTEM_ID     "Unknown"

/** Used as key (passed in #_attrId) for conveying period ID passed as additional #ABR_DATE_RANGE_INSTANCE_PARAMS_INFO
 * while returning information in \c MPD/Period/EventStream/Event as #ABR_DATE_RANGE_INFO via the
 * #ABR_START_OF_ASSET_DOWNLOAD callback. This additional attribute is available used only DASH and will not be present in HLS.
 */
#define ABR_DATE_RANGE_INFO_ATTR_PERIOD_ID "__ABR_DRI_attr_PeriodID"

/**ABR_MK4CC macro can be used by the caller of ABR lib for generating unique FourCC code
 * ex: const uint32_t scheme_cenc = ABR_MK4CC('c', 'e', 'n', 'c');
 * if (_schemeType == scheme_cenc) ...
 */
#define ABR_MK4CC(a, b, c, d) (((a)*0x1000000) | ((b)*0x10000) | ((c)*0x100) | (d))

#ifdef __cplusplus
extern "C" {
#endif

/** An opaque pointer which will hold details of an ABR session. */
typedef void* ABR_SESSION;

/** An opaque pointer which the user may populate with custom data for a session. */
typedef void* ABR_USER_DATA;

typedef abr_uint64_t ABR_PTS_90_KHZ;

enum ABR_STATUS {
    ABR_STATUS_NOT_A_PROBLEM = -1,
    ABR_STATUS_BANDWIDTH_TOO_LOW,
    ABR_STATUS_BANDWIDTH_OK,
    ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT,
    ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION,
    ABR_STATUS_POINTER_NOT_FOUND,
    ABR_STATUS_MALFORMED_URI,
    ABR_STATUS_BUFFER_IS_EMPTY,
    ABR_STATUS_BUFFER_HAS_DATA,
    ABR_STATUS_NO_SUITABLE_BITRATES_AVAILABLE,
    ABR_STATUS_CONTENT_NOT_DECRYPTED,
    ABR_STATUS_BANDWIDTH_STARVATION,
    ABR_STATUS_POINTER_FILE_CORRUPT,
    ABR_STATUS_DOWNLOAD_COMPLETE,
    ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_MANIFEST,
    ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT,
    ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_SEGMENT,
    ABR_STATUS_OBJECT_NOT_AVAILABLE,
    ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE,
    ABR_STATUS_PTR_PROXY_AUTHENTICATION_FAILED,
    ABR_STATUS_PTR_SERVER_AUTHENTICATION_FAILED,
    ABR_STATUS_OBJECT_PROXY_AUTHENTICATION_FAILED,
    ABR_STATUS_OBJECT_SERVER_AUTHENTICATION_FAILED,
    ABR_STATUS_DOWNLOAD_OBJECT_TIMEOUT,
    ABR_STATUS_EVENT_EXPIRED,
    ABR_STATUS_UNSUPPORTED_SEEK_OPERATION,
    ABR_STATUS_DOWNLOAD_FAILED_INSUFFICENT_MEMORY,
    ABR_STATUS_DOWNLOAD_BLOCKED_TOO_MUCH_DATA,
    ABR_STATUS_QUERY_URI_COMPLETE,
    ABR_STATUS_PLAYLIST_LAST_SEGMENT_PDT_REGRESSION,
    ABR_STATUS_PLAYLIST_LAST_SEGMENT_SEQUENCE_REGRESSION
};

// An enumeration of the type of the http api sync/async
typedef enum _ABR_HTTP_API_TYPE {
    // the call to the api will block the caller
    ABR_HTTP_SYNC_TYPE,
    // the call to the api will not block the caller, the result will be notifyed latter.
    ABR_HTTP_ASYNC_TYPE
} ABR_HTTP_API_TYPE;

// An enumeration of the type of sessions.
enum ABR_SESSION_TYPE {
    // Normal playback session, downloads are paced to the client.
    ABR_SESSION_TYPE_PLAYBACK,
    // Download session, downloads are NOW DEPRECATED
    ABR_SESSION_TYPE_DOWNLOAD,
    // Non real-time recording session
    ABR_SESSION_TYPE_NRTRECORDING
};

/// An enumeration of the delivery modes.
enum ABR_DELIVERY_MODE {
    // ABR will discard data for live assets, or wait for start calls in vod.
    ABR_DELIVERY_MODE_NOT_DELIVERING = 0,
    // Delivery is paused, waiting for resume or stop call.
    ABR_DELIVERY_MODE_PAUSED = 1,
    // Delivery is running.
    ABR_DELIVERY_MODE_DELIVERING = 2,
    // Same with ABR_DELIVERY_MODE_NOT_DELIVERING but also resync
    ABR_DELIVERY_MODE_NOT_DELIVERING_AND_RESYNC = 3,
    // Delivery mode value that is never used, to detect uninitialised or unset values
    ABR_DELIVERY_MODE_INVALID = 100
};

/// An enum for return values from AbrPersistFullManifest - For a now DEPRECATED callback
enum ABR_PERSIST_FULL_MANIFEST_RETURNS {
    ABR_PERSIST_FULL_MANIFEST_FAILED = 0,
    ABR_PERSIST_FULL_MANIFEST_SUCCESS = 1
};

/// An enum for return values from AbrPersistFullSegment - For a now DEPRECATED callback
enum ABR_PERSIST_FULL_SEGMENT_RETURNS {
    ABR_PERSIST_FULL_SEGMENT_FAILED = 0,
    ABR_PERSIST_FULL_SEGMENT_SUCCESS = 1
};


/// An enum for return values from AbrHandleProximityChange
enum ABR_HANDLE_PROXIMITY_CHANGE_RETURNS {
    ABR_HANDLE_PROXIMITY_CHANGE_STOP_PLAYBACK = 0,
    ABR_HANDLE_PROXIMITY_CHANGE_CONTINUE_PLAYBACK = 1
};

// An enumeration of the type of ABR protocol.
enum ABR_PROTOCOL_TYPE {
    ABR_PROTOCOL_TYPE_NDS,                  ///< Suggested value for use with ABR_SESSION_CONFIG::_protocolType
    ABR_PROTOCOL_TYPE_MS_SMOOTH_STREAMING,  ///< NOW DEPRECATED
    ABR_PROTOCOL_TYPE_UNSUPPORTED_TYPE1,    ///< was ABR_PROTOCOL_TYPE_ISOBMFF_FILE, do not use!
    ABR_PROTOCOL_TYPE_HLS,                  ///< HTTP Live Streaming
    ABR_PROTOCOL_TYPE_DASH,                 ///< MPEG DASH
    ABR_PROTOCOL_TYPE_MAX,                  ///< Sentinel value - Invalid.
};

enum ABR_ASSET_TYPE {
    /** The asset type is a live asset. */
    ABR_ASSET_TYPE_LIVE,
    /** The asset type is a VOD asset. */
    ABR_ASSET_TYPE_VOD,
    /** The asset has a fixed start point, but the duration is growing. */
    ABR_ASSET_TYPE_GROWING_VOD
};

enum ABR_STRATEGY_TYPE {
    /** Use the ABR Client's preferred strategy */
    ABR_STRATEGY_DEFAULT_ADAPTIVE,
    /** Use an adaptive algorithm that tries to support multiple clients on the same network segment (eg PANDA) */
    ABR_STRATEGY_COOPERATIVE,
    /** Use an adaptive algorithm that aggressively jumps to the highest bitrate possible */
    ABR_STRATEGY_SELFISH,
};

typedef struct _ABR_CIRCULAR_BUFFER_ENTRY {
    char            *p_buff;
    unsigned long   buff_length;
    char            *p_buff_aux;
    unsigned long   buff_aux_length;
    void            *user_data;
}ABR_CIRCULAR_BUFFER_ENTRY;

/**
 * A structure containing information about a single asset chunk.
 */
typedef struct _ABR_CHUNK_DATA {
    unsigned int _chunkId;
    unsigned int _chunkDurationMs;
} ABR_CHUNK_DATA;

/**
* A structure containing information relating to a subchannel.
*/
typedef struct _ABR_SUBCHANNEL_DETAIL {
    int _canBeSelected;
    unsigned long _bitrate;     ///< in kilobits per second
    int _horizontalRes;
    int _verticalRes;
    const char *_name;          ///< Will be NULL if not set
    abr_uint64_t _bitrateBps;     ///< in bits per second
} ABR_SUBCHANNEL_DETAIL;


/// An bitmask to indicate which part of an encrypted segment a sub-segment represents
typedef enum _ABR_ENCRYPTION_FLAGS {
    ABR_CLEAR_FLAGS_ENCRYPTED_SECTION = 0x00,
    ABR_FIRST_ENCRYPTED_SECTION = 0x01,     ///< This is part of a bitmask: when set, the data provided is the start of the segment.
    ABR_MIDDLE_ENCRYPTED_SECTION = 0x02,    ///< This is part of a bitmask: when set, the data provided is the middle of the segment.
    ABR_LAST_ENCRYPTED_SECTION = 0x04       ///< This is part of a bitmask: when set, the data provided is the end of the segment and may include padding (depending on encryption type).
} ABR_ENCRYPTION_FLAGS;

/** Type used to convey pre-processing failure information */
typedef int ABR_PREPROCESS_RESULT;

typedef enum _ABR_DRM_METADATA_FLAGS {
    ABR_DRM_METADATA_INVALID = 0, // not used, indicates uninitialised flag
    // hls
    ABR_DRM_METADATA_HLS_KEY = 1, // "#EXT-X-KEY:" tag string (nul-terminated)
    ABR_DRM_METADATA_HLS_LICENSE = 2, // a license from CSM  (nul-terminated)
    // dash
    ABR_DRM_METADATA_CENC_KEYID = 3, // a 16 byte array giving the keyId (NOT nul-terminated)
    ABR_DRM_METADATA_CENC_PSSH_BOX = 4, // a binary 'pssh' box structure (NOT nul-terminated)
    ABR_DRM_METADATA_CENC_ALGORITHM = 5, // Cenc algorithm option
    ABR_DRM_METADATA_CENC_SYSTEM_ID = 6 // DRM systems Id, value should one of ABR_DRM_ system ids.
} ABR_DRM_METADATA_FLAGS;

/**
 *A structure containing the initialisation vector, polarity & chunk flags
 */
typedef struct _ABR_PREPROCESS_INFO {
#ifdef ABR_INTERNAL_DRM_HANDLING
    /// odd = 1
    char ecmPolarity;
    /// the IV as found in the E2E metadata
    const unsigned char* initialisationVector;
    /// Length of the IV
    int initialisationVectorLength;
    /// _ABR_ENCRYPTION_FLAGS bitmask
    int sectionInfoFlag;
    /// If pre-processing hides the PTS, the host should populate this field with the first PTS in the segment, or ABR_PTS_90_KHZ_UNDEFINED if not available
    ABR_PTS_90_KHZ referencePts;
    /// The media stream ID
    int streamId;
    /// The key Id used to encrypt the content
    unsigned char* keyId;
    /// The key Id length in bytes
    int keyIdLength;
#else
    /// An array of DRM metadata blobs (NULL means not encrypted)
    /// The length of each entry is listed in the drmMetadataLengths array
    /// The type of each entry is listed in the drmMetadataTypes array
    /// - ABR_DRM_METADATA_HLS_KEY: entry is a string where the value is the #EXT-X-KEY tag, Nul-terminator will be present at drmMetadataEntries[i][drmMetadataLengths[i]]
    /// - ABR_DRM_METADATA_HLS_LICENSE: entry is a string where the value a license package provided by CSM through custom HTTP Header, this will be the last entry in the array
    /// - ABR_DRM_METADATA_CENC_KEYID: entry is a binary key ID, expected to be 16 bytes long, will be placed in the first entry, eg. drmMetadataEntries[0] - NOT nul-terminated
    /// - ABR_DRM_METADATA_CENC_PSSH_BOX: entry is the raw data for a 'pssh' box, use length from drmMetadataLengths or parse box header to determine length - NOT nul-terminated
    /// - ABR_DRM_METADATA_CENC_SYSTEM_ID: entry is a string, where the value is one of ABR_DRM_*_SYSTEM_ID, drmMetadataEntries[i][drmMetadataLengths[i]]
    char **drmMetadataEntries;
    /// The number of entries in the DRM metadata array (zero means not encrypted)
    int drmMetadataEntriesCount;
    /// Override of initialisation vector if specified outside DRM metadata blob (NULL implies no override)
    const unsigned char* initialisationVectorOverride;
    /// Length of IV (must be zero if no override provided)
    int initialisationVectorOverrideLength;
    /// _ABR_ENCRYPTION_FLAGS bitmask
    int sectionInfoFlag;
    /// If pre-processing hides the PTS, the host should populate this field with the first PTS in the segment, or ABR_PTS_90_KHZ_UNDEFINED if not available
    ABR_PTS_90_KHZ referencePts;
    /// The media stream ID
    int streamId;

    /// Lengths of the contents of drmMetadataEntries, same number of elements as drmMetadataEntries, NULL if drmMetadataEntries is NULL
    int *drmMetadataLengths;
    /// Flags that describe the contents of drmMetadataEntries, same number of elements as drmMetadataEntries, NULL if drmMetadataEntries is NULL
    /// Values will be one of the ABR_DRM_METADATA_FLAGS values
    int *drmMetadataTypes;
#endif

} ABR_PREPROCESS_INFO;

/**
 * A struct containing the custom private header from a download request
 */
typedef struct _ABR_FEEDBACK_HEADER {
    const char *header; ///<The name of the header string as requested by the client - this must be copied before the callback returns
    const char *value; ///<The value string retrieved for the given header - this must be copied before the callback returns
    struct _ABR_FEEDBACK_HEADER *nextHeader; ///<The next header string in the list of currently received headers (NULL if end of list)
} ABR_FEEDBACK_HEADER;

/**
 * A Struct containing the URI to an active stream
 */
typedef struct _ABR_FEEDBACK_URI {
     /** The unique id of the data stream that the uri points to as supplied in the ABR_STREAM_DETAIL structure.
       * This id will be zero for transport stream encapsulated data */
    abr_uint16_t streamID;
    const char *uri; ///<The URI string - this must be copied before the callback returns

    struct _ABR_FEEDBACK_URI *nextUriSource; ///<The next URI source in the list of currently selected streams (NULL if end of list)
    /** Pointer to the list of headers retrieved (as requested by the client) from the http response for this stream type
     * The order of the headers is not guaranteed.
     * This entry may be NULL if no headers were requested or the http response contained none of the requested headers.
     */
    ABR_FEEDBACK_HEADER *requestedPrivateHeaders;

} ABR_FEEDBACK_URI;

/**
 * Token ID for Flush API
 */
typedef int ABR_CHUNK_TOKEN;

/**
 * A structure containing information about a parameter/attribute associated with a date range instance.
 * For HLS, each date range attributes in the manifest is added as an entry.
 * For DASH, body of the message signalled with attrId set to below possible values
 *      => "msgData" for InbandEventStream 'emsg'.message_data or 'Event@messageData'.
 *      => "xmlData" for 'EventStream/Event' element content.
 *      => ABR_DATE_RANGE_INFO_ATTR_PERIOD_ID ("__ABR_DRI_attr_PeriodID") internal attribute. See ABR_DATE_RANGE_INFO_ATTR_PERIOD_ID doc for more info.
 */
typedef struct _ABR_DATE_RANGE_INSTANCE_PARAMS_INFO {
    /// For HLS, Name of date range parameter/attribute exactly as it appears in the manifest.
    /// For DASH, "msgData" or "xmlData".
    /// Can be not null-terminated.
    unsigned char *_attrId;
    unsigned long _attrIdLength;    ///< Length of available data from pointer _attrId.

    /// For HLS, Value of date range parameter/attribute.
    /// For DASH, body of the message.
    /// Can be not null-terminated.
    unsigned char *_attrValue;
    unsigned long _attrValueLength; ///< Length of available data from pointer _attrValueLength.
} ABR_DATE_RANGE_INSTANCE_PARAMS_INFO;

/**
 * A structure containing information about a date range (timed metadata) associated with a segment.
 */
typedef struct _ABR_DATE_RANGE_INFO {
    /// For HLS, value of 'CLASS' attribute.
    /// For DASH, value of 'scheme_id_uri' field.
    /// Can be not null-terminated.
    const unsigned char *_classId;
    unsigned long _classIdLength;                           ///< Length of available data from pointer _attrValueLength.

    /// For HLS, Should be set to null.
    /// For DASH, value of 'value' field.
    const unsigned char * _classIdValue;
    unsigned long  _classIdValueLength;                     ///< Length of ClassIdValue string

    /// Id of the timed metadata in the relevant class.
    /// For HLS, value of 'ID' attribute.
    /// For DASH, value of 'id' field (converted to string).
    /// Can be not null-terminated.
    const unsigned char *_id;
    unsigned long _idLength;                                ///< Length of available data from pointer _id.

    /// For HLS, Position within the segment where this date range starts. Value in milliseconds. If valid from the beginning of the segment then will be 0.
    /// For DASH, presentation_time of the Event in MPD Timeline (similar to ABR_CHUNK_INFO::_segmentPresentationTime) with milliseconds granularity.
    abr_uint64_t _startOffset;

    /// For HLS, Position within the segment where this date range ends. Value in milliseconds. If valid until the end of the segment then will be segment duration.
    /// For DASH, presentation_time+event_duration of the Event in MPD Timeline (similar to ABR_CHUNK_INFO::_segmentPresentationTime) with milliseconds granularity. UTC_INSTANT_INDEFINITE if event_duration is 0xFFFFFFFF (unknown).
    abr_uint64_t _endOffset;

    const ABR_DATE_RANGE_INSTANCE_PARAMS_INFO *_dateRangeParams; ///< Pointer to an array of parameters/attributes that are associated with this date range instance, or NULL if there are no date range parameters present.
    unsigned long _dateRangeParamsCount;                   ///< Number of parameters in the _dateRangeParams array
} ABR_DATE_RANGE_INFO;

/**
 * A structure containing information about a uri and its length.
 */
typedef struct _ABR_URI {
    const char* _uri;                                      ///< Start address of a URI string.
    unsigned long _uriLength;                              ///< URI length.
    unsigned long _segmentId;                              ///< Segment ID used to construct the URI based on the operation requested (currently used for fetching URLs of iframe-only segments).
} ABR_URI;

/**
 * @brief Structure binding a timepoint based on preferred interval and actual segment id and its start time.
 * When first available, the I-Frame segments in a stream are mapped
 * to time-points spaced as per the configuration #_thumbnailPreferredIntervalMs.
 * The actual segmentId of these I-Frame segments and the actual start
 * time of the segement are associated using the following structure
 * and a list of those are conveyed as member of #ABR_ASSET_INFO through the
 * #ABR_CALLBACKS::_startOfAssetDownload.
 */
typedef struct _ABR_IFRAME_SEGMENT_INFO {
    unsigned long _targetOffset;                           ///< Time offset to which this Segment Id is mapped.
    unsigned long _segmentId;                              ///< The actual Segment ID.
    unsigned long _timeUntilSegment;                       ///< Time until the start of this segment.
} ABR_IFRAME_SEGMENT_INFO;

/**
 * A structure containing information about mapped Iframe segment Id's start index, count and init URI.
 */
typedef struct _ABR_SEGMENT_INIT_INFO {
    unsigned long _startIndex; ///< Start index within ABR_IFRAME_SEGMENT_INFO list.
    unsigned long _count;      ///< Count from the start index. This points to the number of segments available in _iframeSegmentList from the _startIndex for the duration.
    unsigned long _duration;   ///< Duration of the period within the asset.
    ABR_URI _initUri;          ///< Init URI of that period.
} ABR_SEGMENT_INIT_INFO;

/**
 * A structure containing information about the asset being delivered.
 */
typedef struct _ABR_ASSET_INFO {
    enum ABR_ASSET_TYPE _assetType;
    unsigned int _assetDurationMs;
    unsigned int _trickModeAvailable;
    ABR_DATE_RANGE_INFO *_dateRangeInfo;
    unsigned long _dateRangeCount;
    /** List of associations of iframe segment ids and start times with time points spaced
     * #_thumbnailPreferredIntervalMs milliseconds apart. @see ABR_IFRAME_SEGMENT_INFO
     * An Example:
     * With _thumbnailPreferredIntervalMs = 6s and Total Asset Duration: 660s
     * _iframeSegmentCount = (Total Asset Duration) / _thumbnailPreferredIntervalMs = 110 Segments
     *                |<<<<<<<<<<<<<<<<<<<<<<< _iframeSegmentList flat array >>>>>>>>>>>>>>>>>>>>>>>>|
     *                |<=======================       0 - 110 Elements       =======================>|
     *                |<< Period 1 >>|<<<<<<<<<<<<< Period 2 >>>>>>>>>>>>>|<<<<<<<< Period 3 >>>>>>>>|
     * _startIndex => |       0      |                 11                 |            61            |
     * _count      => |      10      |                 60                 |            40            |
     * _duration   => |      60s     |                360s                |           240s           |
     */
    ABR_IFRAME_SEGMENT_INFO *_iframeSegmentList;
    unsigned long _iframeSegmentCount;             ///< Count of mapped Iframe segment Id's
    ABR_SEGMENT_INIT_INFO *_iframeSegmentInitList; ///< Array providing initial info of IFrame Segments
    unsigned long _iframeSegmentInitCount;         ///< Initial Iframe info count
} ABR_ASSET_INFO;

/**
 * A structure used to maintain a list of URI's.
 */
typedef struct _ABR_URI_LIST {
    ABR_URI *_uriList;           ///< A list of URI's
    unsigned long _uriListCount; ///< Size of the URI array.
    unsigned int _requestId;     ///< request ID useful in identifying async request's response.
} ABR_URI_LIST;

/**
 * An enumeration of URI request types
 */
typedef enum _ABR_URI_REQUEST_TYPE {
    ABR_URI_RANGE_REQUEST = 0,       ///< Used when a range of segment ids needs to be requested.
    ABR_URI_INDEX_LIST_REQUEST = 1   ///< Used when a specific list of segment Id'd needs to be requested.
} ABR_URI_REQUEST_TYPE;

/**
 * A structure used to maintain Iframe range request meta info
 */
typedef struct _ABR_RANGE_REQUEST_INFO {
    unsigned long _segmentStart;       ///< Segment start Id
    unsigned long _count;              ///< Count from Segment start Id
} ABR_RANGE_REQUEST_INFO;

/**
 * A structure used to maintain Iframe list request meta info
 */
typedef struct _ABR_LIST_REQUEST_INFO {
    unsigned long *_segmentList;       ///< List of segment's
    unsigned int _segmentListCount;    ///< Segment list count.
} ABR_LIST_REQUEST_INFO;

/**
 * A structure used to maintain URI request details like request type, request range.
 */
typedef struct _ABR_URI_REQUEST_INFO {
    ABR_URI_REQUEST_TYPE _requestType; ///< Type of request
    union {
        ABR_RANGE_REQUEST_INFO _segmentRangeRequest;  ///< Set when _requestType = #ABR_URI_INDEX_RANGE_REQUEST
        ABR_LIST_REQUEST_INFO _listRequest;           ///< Set when _requestType = #ABR_URI_INDEX_LIST_REQUEST
    } requestInfo;
    unsigned int _requestId;           ///< request ID useful in identifying async request's response.
} ABR_URI_REQUEST_INFO;

/**
* Enumeration of stream types
*/
typedef enum _ABR_STREAM_TYPE{
    ABR_STREAM_AUDIO = 0,
    ABR_STREAM_VIDEO = 1,
    ABR_STREAM_SUBTITLE = 2,
    ABR_STREAM_TYPE_MAX
} ABR_STREAM_TYPE;

/**
 * A structure containing information about a segment retrieved from a remote server.
 * For alternative audio streams or bulk localised content the _info structure is the only section likely to be valid.
 * _firstPTS should be the same as _info.referencePts
 */
typedef struct _ABR_CHUNK_INFO {
    unsigned char *_pat;        ///< Pointer to start of PAT packet found in video stream, or NULL if not found or Alternative audio stream
    unsigned long _patLength;   ///< Length of available data from pointer _pat
    unsigned char *_pmt;        ///< Pointer to start of PMT packet found in video stream, or NULL if not found or Alternative audio stream
    unsigned long _pmtLength;   ///< Length of available data from pointer _pmt
    unsigned char **_ecms;      ///< Pointer to array of pointers to ECM packets found in video stream, or NULL if not found or Alternative audio stream
    unsigned long *_ecmLengths; ///< Array of lengths for corresponding _ecms[] entries, or NULL
    unsigned long _ecmCount;    ///< Number of ECM packets in _ecms array
    char _psiChangedFlag;       ///< Flag set to 1 if PAT or PMT has changed, 0 if both PAT and PMT are unchanged
    ABR_PTS_90_KHZ _firstPTS;   ///< PTS of first video packet found in the video stream, if _info.referencePts is set to a valid value then use that

    /**
     * Given the most recently attained seek position before this chunk and the segment durations seen since:
     * - For VOD, if the last seek request was relative to the start point (ABR_POSITION_START_POINT) this is the chunk position from start.
     * - For live or other positioning modes this is an incrementing value
     */
    unsigned long _msFromStart;

    ABR_PREPROCESS_INFO _info;           ///< Info needed to process this chunk downstream, values can be passed from chunk preprocessing callback
    ABR_CHUNK_TOKEN _token;              ///< A token to identify chunks in flush API. May be unique if FlushPartialMedia capability is specified, otherwise same as stream id

    ABR_DATE_RANGE_INFO *_dateRangeInfo; ///< Pointer to an array of Timed Metadata (HLS Date Range or DASH Event) information that is associated with this segment, or NULL if there is no date range information present
    unsigned long _dateRangeCount;       ///< Number of elements in the _dateRangeInfo array

    /**
     * Program date time of this segment - count of milliseconds since 1/1/1970 (posix timestamp). 0 implies that the value was not populated.
     * In the case of HLS, this will be the value from #EXT-X-PROGRAM-DATE-TIME tag.
     * In other cases this could be a mapping of UTC time to the first frame in the segment.
     */
    abr_uint64_t _programDateTime;

    unsigned long _segmentDuration;      ///< Duration of this segment.
    unsigned long _bitrate;              ///< Chunk bitrate (DASH: video and audio chunks, HLS: video chunks only). Value is taken from the playlist.
    abr_uint64_t _segmentStartTime;      ///< MPD timestamp for this segment (eg $Time$ value converted to milliseconds (via Timescale)) (not the same as _programDateTime as zero-value is up to packager, may change at period boundaries)
    ABR_STREAM_TYPE _streamType;         ///< Source stream type for this segment
    int _horizontalRes;                  ///< Horizontal resolution of segment
    int _verticalRes;                    ///< Vertical resolution of segment
    /**
     * Id of the period to whch a given DASH segment belongs to
     * Copy data pointed by this from within ABR_START_OF_CHUNK callback.
     * Dont't assume that this character array to be null terminated.
     * Better to use strncpy using the length of the string specified and copy within
     * context of callback.
     */
    unsigned char *periodId;
    unsigned int periodIdLength;         ///< Length of Dash period Id.

    /**
     * Currently applicable for only DASH content. This value is calculated
     * by adding period start time to (_segmentStartTime - presentationTimeOffset)/timescale.
     * The value is provided in milliseconds granularity. For live MPD, value of
     * MPD@availabilityStartTime would be added to aforementioned calculation.
     */
    abr_uint64_t _segmentPresentationTime;

    unsigned long _segmentIndex; ///< Internal index of Chunk being delivered.
} ABR_CHUNK_INFO;

/** Structure used to convey internal 'segment' range via the feed
 *  #ABR_FEEDBACK_DETAIL structure.
 **/
typedef struct _ABR_SEGMENT_RANGE {
    bool _valid;          ///< Will be false if structure is not intended segment range for a stream
    unsigned long _start; ///< Start index of the segment range.
    unsigned long _end;   ///< End index of the segment range.
} ABR_SEGMENT_RANGE;

/** Structure used to convey stats of 'playlist' via the feed
 *  #ABR_FEEDBACK_DETAIL structure.
 **/
typedef struct _ABR_PLAYLIST_STATS {
    enum ABR_PROTOCOL_TYPE  _protocol;                  ///< Only applicable to HLS and DASH protocol
    enum ABR_ASSET_TYPE     _assetType;                 ///< Assest type Live or VOD
    unsigned long           _downloadElapsedTime;       ///< Time taken in Playlist file download
    union {
        struct Dash {
            abr_uint64_t    _publishTime;               /// publishTime attribute from MPD file.
        } _dash;
    }_attrib;                                           ///< Union for DASH or HLS playlist specific attribute
} ABR_PLAYLIST_STATS;

/**
 * A Struct containing the feedback values required.
 */
typedef struct _ABR_FEEDBACK_DETAIL {
    unsigned long _bufferLevelBytes;                ///< Buffer level in bytes.
    unsigned long _bufferDuration;                  ///< Buffer duration in milliseconds.
    unsigned long _bufferFullnessPercentage;        /// <How full the circular ABR buffer is as a percentage
    unsigned long _observedBitrate;                 ///< Currently observed bitrate, subject to averaging.
    unsigned long _lowestBitrate;                   ///< Lowest observed bitrate since the previous report.
    unsigned long _highestBitrate;                  ///< Highest observed bitrate since the previous report.
    unsigned long _downloadedChunkNo;               ///< The number of last downloaded chunk. Only usable with NDS ABR.
    unsigned long _decoderChunkNo;                  ///< The number of the chunk currently being delivered out of the library. Only usable with NDS ABR.
    unsigned long _downloadedChunkSize;             ///< Size of the last downloaded chunk in bytes.
    unsigned long _decoderChunkSize;                ///< Size of the chunk being delivered out of the library.
    unsigned long _downloadedChunkBitrate;          ///< The content rate of the last downloaded chunk, according to playlist.
    unsigned long _decoderChunkBitrate;             ///< Rate of the chunk being delivered out of the library.
    unsigned long _downloadedChunkObservedBitrate;  ///< Content rate averaged for the downloaded chunk, calculated using the PCR. Only usable with NDS ABR.
    unsigned long _decoderChunkObservedBitrate;     ///< Content rate averaged for the chunk that is being delivered out of the library, calculated using the PCR. Only usable with NDS ABR.
    unsigned long _initialBufferingAmountMs;        ///< The amount of data acquired before allowing playback to start.
    unsigned long _acquiredByteCount;               ///< The number of bytes acquired since the last tune/random access attempt.
    int _attainedPlaybackSpeed;                     ///< Attained playback speed (can be different from requested).
    /** Pointer to the list of active URIs (this may include subtitles, alternative audio streams etc)
      * The first entry shall always be the URI of the active subchannel but the order of the others is not guaranteed.
      * This entry may be NULL whilst the client is tuning / positioning */
    ABR_FEEDBACK_URI *_activePlaylistUriList;

    /** V/A/S stream start and end segment number available in downloaded manifest for the active 'stream selection'.
     * If a certain stream is not selected or unavailable the ABR_SEGMENT_RANGE::_valid will be set to false.
    */
    ABR_SEGMENT_RANGE _segmentRanges[ABR_STREAM_TYPE_MAX];
    unsigned long _downloadElapsedTime[ABR_STREAM_TYPE_MAX]; ///< Time taken in Video/Audio/Subtitle segment download
    ABR_PLAYLIST_STATS _playlistStats;              ///< Playlist related data like assetType,publishTime,donwloadTime etc for DASH or HLS protocol
}ABR_FEEDBACK_DETAIL;

/**
 * An enumeration of actions the application can tell the ABR library to
 * perform upon failure to retrieve indexing information.
 */
enum RETRIEVAL_ERROR_ACTION {
  /** Don't retry the download, stop receive and wait for further action (seek/asset change). */
  ABR_DONT_RETRY,
  /** Retry the download after a interval. */
  ABR_RETRY,
  /** Callback has not been set by the host. */
  ABR_RETRIEVAL_ERROR_CALLBACK_UNSET
};

/**
 * A typedef to indicate to the client a segment type for local storage
 */
typedef enum _ABR_PERSIST_SEGMENT_TYPE {
    ABR_PERSIST_SEGMENT_COMPLETE,
    ABR_PERSIST_SEGMENT_MULTIPART_FIRST,
    ABR_PERSIST_SEGMENT_MULTIPART,
    ABR_PERSIST_SEGMENT_MULTIPART_LAST
} ABR_PERSIST_SEGMENT_TYPE;



/* enum used to control the ABR media selection */
typedef enum _ABR_MEDIA_SELECTION_FLAGS {
    ABR_MEDIA_SELECTION_DEFAULT = 0x1, /* Bit set when media is the default selection */
    ABR_MEDIA_SELECTION_AUTOSELECT = 0x2,/* Bit set when media can be selected without user intervention.*/
    ABR_MEDIA_SELECTION_FORCE = 0x4, /* Bit set when media must be selected to complete presentation.*/

   /* Media Selection Flags specific to Dash Protocol */

   // Role
   ABR_MEDIA_SELECTION_DASH_CAPTION = 0x100,
   ABR_MEDIA_SELECTION_DASH_SUBTITLE = 0x200,
   ABR_MEDIA_SELECTION_DASH_MAIN = 0x400,
   ABR_MEDIA_SELECTION_DASH_SUPPLEMENTARY = 0x800,
   ABR_MEDIA_SELECTION_DASH_DUB = 0x1000 ,
   ABR_MEDIA_SELECTION_DASH_ALTERNATE = 0x2000,
   ABR_MEDIA_SELECTION_DASH_COMMENTARY = 0x4000,

   // Accessibility
   ABR_MEDIA_SELECTION_DASH_HARD_OF_HEARING = 0x8000

}  ABR_MEDIA_SELECTION_FLAGS;
/**
 * A structure containing segment information passed between
 * the library and the host application during download
 */
typedef struct _ABR_SEGMENT_INFO {
    /// Buffer that contains the URL to the segment
    char _segmentURL[ABR_SEGMENT_INFO_URL_BUFFER_SIZE];
    /// An integer representing the sequence number ofthis segment in the MPD
    unsigned int _segmentIndex;
    /// The type of the segment to be persisted
    ABR_PERSIST_SEGMENT_TYPE _segmentType;
}ABR_SEGMENT_INFO;

/**
 * A structure containing download progress information
 * the library and the host application during download
 */
typedef struct _ABR_DOWNLOAD_PROGRESS {
    /// The total number of objects to be downloaded
    unsigned int _totalObjectsCount;
    /// The number of objects aquired locally so far
    unsigned int _acquiredObjectsCount;
    /// The total duration of the asset (in ms)
    unsigned int _totalDurationMs;
    /// The duration of the asset acquired locally so far (in ms)
    unsigned int _acquiredDurationMs;
    /// The average rate of acquisition of content in this session (ms of content per second)
    unsigned int _acquisitionRate;
} ABR_DOWNLOAD_PROGRESS;

/**
 * A bitmask to provide extra status information
 */
typedef enum _ABR_STREAM_INFO_FLAGS {
    ABR_STREAM_INFO_CLEAR_FLAGS               = 0x00, ///< This is used to clear the stream information bitmask.
    ABR_STREAM_INFO_AT_START_OF_CHUNK         = 0x01, ///< This is part of a bitmask: when set, the data provided is at the start of a chunk.
    ABR_STREAM_INFO_AT_END_OF_CHUNK           = 0x02, ///< This is part of a bitmask: when set, the data provided is at the end of a chunk.
    ABR_STREAM_INFO_FIRST_AFTER_DISCONTINUITY = 0x04, ///< This is part of a bitmask: when set, the data provided is the first after discontinuity tag.
    ABR_STREAM_INFO_INTERNAL_DISCONTINUITY    = 0x08, ///< This is part of a bitmask: when set, the data provided is the first after a flush, seek, or burst triggered by underflow.
    ABR_STREAM_INFO_MORE_DATA_TO_COME         = 0x10, ///< this is part of bitmask: when set, data provided is not comlpete chunk and more data expected.
    ABR_STREAM_INFO_LAST_OF_A_PERIOD          = 0x20  ///< This is part of bitmask; when set, the associated chunk is the last of its kind of a 'DASH' period.
} ABR_STREAM_INFO_FLAGS;


/**
* A structure containing information relating to an audio/video Transport Stream.
*/
typedef struct _ABR_STREAM_DETAIL{
    int _isSelected;            // Flag indicating whether the stream is selected.
    abr_uint16_t _id;           // Unique identifier of the stream.
    ABR_STREAM_TYPE _type;
    abr_uint32_t _audioCodec;   // Contains audio tag value for audio stream types. 0 otherwise.
    char _videoCodec[4];        // Contains FourCC value for video stream types (not NULL terminated). NULL otherwise.
    char _lang[4] ;             // language of the stream in ISO 639-3 format, null terminated. If too small, byte 0 will be null terminated and _extendedLang will be used.

    int _selectionProperties;   ///A bitmask representing the selection properties as advertised in the ABR metadata, should used ABR_MEDIA_SELECTION_FLAGS (@see abr_selection_bits).

    const char *_parentGroup;   ///An identifier indicating to which group the media belongs. Typically, only one type from each group should ever be selected but this is the responsibility of the host to enforce. This member shall be NULL if no group is specified.
    const char *_friendlyName;  //The friendly name of the media type (NULL if not specified in playlists)
    const char *_extendedLang;  // Pointer to a string containg the language name if it cannot fit into _lang (more than 3 chars).
    const char *_fullCodecName; // Pointer to a sting containing the full codec name that can be found in the media playlist.
} ABR_STREAM_DETAIL;

/**
 * HLS Segment download details
 */
typedef struct _ABR_DOWNLOADED_SEGMENT_STATUS {
    /**
     * Segment URL.
     * If the url is longer than ABR_SEGMENT_INFO_URL_BUFFER_SIZE-1, it will be cropped.
     * Guaranteed to be null-terminated.
     */
    char                   _segmentURL[ABR_SEGMENT_INFO_URL_BUFFER_SIZE];

    /**
     * Uri of the variant bit rate manifest to which segment belongs.
     * If the uri is longer than ABR_SEGMENT_INFO_URL_BUFFER_SIZE-1, it will be cropped.
     * Guaranteed to be null-terminated.
     */
    char                   _manifestUri[ABR_SEGMENT_INFO_URL_BUFFER_SIZE];

    ABR_STREAM_TYPE        _streamType;                                    // Whether video or audio or subtitle
    unsigned int           _sequenceNumber;                                // EXT-X-MEDIA_SEQUENCE number
    unsigned long          _segmentDuration;                               // Duration of this segment

    /**
     * Program date time of this segment - count of milliseconds since 1/1/1970 (posix timestamp). 0 implies that the value was not populated.
     * In the case of HLS, this will be the value from #EXT-X-PROGRAM-DATE-TIME tag.
     * In other cases this could be a mapping of UTC time to the first frame in the segment.
     */
    abr_uint64_t           _programDateTime;

    int                    _statusCode;                                    // HTTP status code for download
    unsigned int           _countOfRetriesSoFar;                           // Number of retries made for this given segment so far
    abr_uint64_t           _startByteOffset;                               // In case of byte ranges
    abr_uint64_t           _segmentSize;                                   // Size of downloaded segment
    ABR_DATE_RANGE_INFO *  _dateRangeInfo;                                 // Pointer to an array of date range information that is associated with this segment, or NULL if there is no date range information present
    unsigned long          _dateRangeCount;                                // Number of elements in the _dateRangeInfo array
    unsigned long          _bitrate;                                       // Chunk bitrate (DASH: video and audio chunks, HLS: video chunks only). Value is taken from the playlist.
    int                    _mediaSegment;                                  // Always 1 in HLS. In DASH, this will be 1 for media segments and 0 for init segments.
} ABR_DOWNLOADED_SEGMENT_STATUS;


typedef enum _ABR_DOCUMENT_TYPE {
    ABR_DOCUMENT_TYPE_MASTER,
    ABR_DOCUMENT_TYPE_MEDIA

} ABR_DOCUMENT_TYPE;

// Struct containing extra details about a manifest/playlist download, if the extended indexing error callback is used.
typedef struct _ABR_DOWNLOAD_INDEXING_STATUS {
    ABR_DOCUMENT_TYPE      _documentType;                                  // Whether this is a master or media document
    char                   _manifestUri[ABR_SEGMENT_INFO_URL_BUFFER_SIZE];

    ABR_STREAM_TYPE        _streamType;                                    // Whether video or audio or subtitle
    int                    _statusCode;                                    // HTTP status code for download
    int                    _httpClientResponse;                            // Response from the http client
    unsigned int           _countOfRetriesSoFar;                           // Number of retries made for this given segment so far
    abr_uint64_t           _lastDownloadedSegmentPDT;                      // Program date time of the last downloaded segment
    abr_uint64_t           _currentPlaylistPDTRangeStart;                  // Program date time of the first segment in the playlist
    abr_uint64_t           _currentPlaylistPDTRangeEnd;                    // Program date time of the last segment in the playlist
    unsigned int           _lastSequenceNumberStart;                       // Sequence number of the first segment in the last playlist
    unsigned int           _lastSequenceNumberEnd;                         // Sequence number of the last segment in the last playlist
    unsigned int           _currentSequenceNumberStart;                    // Sequence number of the first segment in the current playlist
} ABR_DOWNLOADED_INDEXING_STATUS;

/** @brief list of options settable in ABR_PERIOD_TRANSITION_INFO#_periodHandling */
typedef enum _ABR_PERIOD_TRANSITION_OPTION {
    /** Part of bit field that make up the instruction on how to handle the period id provided.
     * This value instructs ABR-C to continue streaming in the current mode and speed. This cannot
     * be combined with any other option.
     */
    ABR_PERIOD_TRANSITION_CONTINUE = 0x0,

    /** Part of bit field that make up the instruction on how to handle the period id provided.
     * This option makes ABR skip download of the period being referred to in #ABR_HANDLE_PERIOD_TRANSITION
     */
    ABR_PERIOD_TRANSITION_SKIP = 0x1,
} ABR_PERIOD_TRANSITION_OPTION;

/** @brief Object for accepting period handling choice from host.
 * The period ID is conveyed via the fields #_periodId
 * and #_periodIdLength and the choice is returned by the host via #
 */
typedef struct _ABR_PERIOD_TRANSITION_INFO
{
    /** The ID of previous DASH period indicated in the following (along with its length)
     * is the period which was being played out (without being skipped) before the transition */
    unsigned char *_previousNonSkippedPeriodId;
    unsigned int _previousNonSkippedPeriodIdLength; /**< Length of string in #_previousNonSkippedPeriodId */

    unsigned char *_periodId;     /**< Id of DASH period being transitioned to. */
    unsigned int _periodIdLength; /**< Length of period id string in #_periodId */

    /** The stream type being processed for which this call is being made. Currently only value #ABR_STREAM_VIDEO
     * will be seen as the related callback is invoked only during trick-mode.*/
    ABR_STREAM_TYPE _streamType;

    /** Set by host. Bit field of values in #ABR_PERIOD_TRANSITION_OPTION bit provided in.
     * If it has conflicting or unrecognized options set, ABR-C would behave as if #ABR_PERIOD_TRANSITION_CONTINUE (0)
     * was set.
     */
    int _periodHandling;
} ABR_PERIOD_TRANSITION_INFO;

/**
 * A download callback to indicate that a change has been made to the local DASH MPD
 * and that the host app should replace it's local copy with this one
 * @param session  The associated ABR session.
 * @param data string representation of the DASH MPD document
 * @param dataLength the length of data
 * @param manifestUrl The original URL of the manifest
 * @return a value indicating success
 */
typedef enum ABR_PERSIST_FULL_MANIFEST_RETURNS (*ABR_PERSIST_FULL_MANIFEST)(ABR_SESSION session,
                                                                            const char *data,
                                                                            const int dataLength,
                                                                            const char *manifestUrl);

/**
 * A download callback to establish the locality of an asset
 * @param session  The associated ABR session.
 * @param url The url whos locality is in doubt
 * @param[out] localThreshold Populated with the host apps local threshold value
 * @return A value indicating the locality of the url (localThreshold or lower indicates local)
 */
typedef int (*ABR_CHECK_URL_PROXIMITY)(ABR_SESSION session, const char *url, int *localThreshold);

/**
 * Download callback to store a DASH MPD document locally
 * @param[in] session handle to the current abr session
 * @param[in] data The actual segment to be stored locally
 * @param[in] dataLength The length of data
 * @param[in] chunkInfo A structure containing information about a chunk retrieved from a remote server
 * @param[in,out] segmentInfo A structure containing info about the segment. On return it contains info about the stored segment
 * @param[in] downloadProgress A structure containing information about the progression of the download
 * @return A flag indicating success
 */
typedef enum ABR_PERSIST_FULL_SEGMENT_RETURNS (*ABR_PERSIST_FULL_SEGMENT)(ABR_SESSION session, const unsigned char *data, const unsigned long dataLength, const ABR_CHUNK_INFO *chunkInfo, ABR_SEGMENT_INFO *segmentInfo, ABR_DOWNLOAD_PROGRESS *downloadProgress);

/**
 * Download callback to notify the host app when the segment proximity has changed
 * @param[in] session handle to the current abr session
 * @param[in] oldProximity The previous proximity value
 * @param[in] newProximity The current proximity value
 * @return A value indicating whether playback should continue (non zero for continue)
 */
typedef enum ABR_HANDLE_PROXIMITY_CHANGE_RETURNS (*ABR_HANDLE_PROXIMITY_CHANGE)(ABR_SESSION session, const int oldProximity, const int newProximity);

/**
 * A callback made when an asset content download is about to start.  This
 * callback provides details about the asset, such as the asset type and duration.
 * @param session The associated ABR session.
 * @param assetInfo ABR_ASSET_INFO structure containing details of this asset.
 */
typedef void (*ABR_START_OF_ASSET_DOWNLOAD)(ABR_SESSION session, const ABR_ASSET_INFO *assetInfo);

/**
 * A callback made when an asset download has completed.
 * @param session The associated ABR session.
 */
typedef void (*ABR_END_OF_ASSET_DOWNLOAD)(ABR_SESSION session);

/**
 * A callback indicating that content is ready to be delivered to the client.
 * @param session The associated ABR session.
 */
typedef void (*ABR_START_OF_CONTENT)(ABR_SESSION session);

/**
 * A callback indicating that content has completed delivery to the client.
 * @param session The associated ABR session.
 */
typedef void (*ABR_END_OF_CONTENT)(ABR_SESSION session);

/**
 * A callback indicating the start of a chunk. The chunk content delivery will
 * typically follow this callback.
 * @param session The associated ABR session.
 * @param chunkInfo Information about the chunk that will be delivered next.
 */
typedef void (*ABR_START_OF_CHUNK)(ABR_SESSION session, const ABR_CHUNK_INFO *const chunkInfo);

/**
 * A callback indicating the end of a chunk has completed delivery.
 * @param session The associated ABR session.
 */
typedef void (*ABR_END_OF_CHUNK)(ABR_SESSION session);

#ifdef ABR_USE_STREAM_FLAGS
/**
 * A callback delivering the chunk data.
 * @param session The associated ABR session.
 * @param data A buffer containing the data being delivered.
 * @param dataLength The number of bytes in the buffer 'data'.
 * @param streamFlags A bitmask providing information about this chunk within the stream.
 */
typedef void (*ABR_HANDLE_DATA)(ABR_SESSION session, const char* const data, const unsigned long dataLength, const unsigned int streamFlags);
#else
/**
 * A callback delivering the chunk data.
 * @param session The associated ABR session.
 * @param data A buffer containing the data being delivered.
 * @param dataLength The number of bytes in the buffer 'data'.
 */
typedef void (*ABR_HANDLE_DATA)(ABR_SESSION session, const char* const data, const unsigned long dataLength);
#endif

enum ABR_RENDER_TYPE {
    /** Step the decoder. */
    ABR_RENDER_TYPE_STEP,
    /** Set the decoder to playback mode. */
    ABR_RENDER_TYPE_PLAY,
    /** Stop the decoder. */
    ABR_RENDER_TYPE_STOP
};

/**
 * Provide a callback to control data rendering.
 *
 * This callback will be made from the delivery thread during
 * trick mode playback and will be used to indicate to the client when the decoder should be stepped
 * in order to display the next I-frame for the selected trick mode speed.
 * In this case the callback will be raised with ABR_RENDER_TYPE_STEP and the client will step the
 * decoder once, and return once the frame has been rendered.
 * @param[in] session The session for which the decoder should be stepped.
 * @param[in] the type of render being requested.
*/
typedef void (*ABR_RENDER_DATA)(ABR_SESSION session, const enum ABR_RENDER_TYPE renderType);


enum SelectionState {
    ABR_SELECTION_STATE_PRE_FLIGHT,
    ABR_SELECTION_STATE_TRANSITION, // Note this state will be seen in logs, but as far as the callback is concerned, this is part of BUFFER FILL
    ABR_SELECTION_STATE_BUFFER_FILL,
    ABR_SELECTION_STATE_LOOKAHEAD
};

/**
 * Notification that will be raised as we transition from one state to another
 * @param[in] session, the session the state change belongs to
 * @param[in] oldState The previous state of the bandwidth policy
 * @param[in] newState The new state of the bandwidth policy
 */
typedef void (*ABR_SELECTION_STATE_CHANGE_NOTIFICATION)(ABR_SESSION session, enum SelectionState oldState, enum SelectionState newState);


/**
 * A callback to handle log messages from the library.
 * Callback can be called from multiple threads, must be thread-safe.
 * @param file The file raising the log message.
 * @param line The line number the log message was raised on.
 * @param logLevel The log level (one of the ABR_LOG_* log level macros).
 * @param logEntry Log text.
 */
typedef void (*ABR_LOGGER)(const char *file, const int line, const int logLevel, const char *logEntry);

/**
 * A callback to handle log messages from the library.
 * Callback can be called from multiple threads, must be thread-safe.
 * @param session The associated ABR session.
 * @param threadName A descriptive name for the thread this message came from, or an empty string.
 * @param file The file raising the log message.
 * @param line The line number the log message was raised on.
 * @param logLevel The log level (one of the ABR_LOG_* log level macros).
 * @param logEntry Log text.
 */
typedef void(*ABR_LOGGER_EX)(ABR_SESSION session, const char *threadName, const char *file, const int line, const int logLevel, const char *logEntry);

/**
 * A callback indicating an ABR session has changed state.
 * @param session The associated ABR session.
 * @param statusCode The status code being raised (one of ABR_STATUS_* macros).
 */
typedef void (*ABR_STATUS_CATCHER)(ABR_SESSION session, const enum ABR_STATUS statusCode);
/**
 * An application may implement this function to be informed of the current ABR
 * statistics.  When implemented, the callback will be made periodically per
 * session.
 * @param session The associated ABR session.
 * @param feedback contains all stream statistics - URI strings must be copied before returning from this callback
 */
typedef void (*ABR_EXPOSE_STATS)(ABR_SESSION session, const ABR_FEEDBACK_DETAIL  *const feedback);

/**
 * Signals that data is ready.
 * @param session The associated ABR session.
 * @param chunkInfo Information about the first chunk in the stream being delivered.
 * @param followingFlush Flag to indicate if the streaming ready follows a flush (channel change/seek).
 */
typedef void (*ABR_STREAMING_READY)(ABR_SESSION, const ABR_CHUNK_INFO * const chunkInfo, const int followingFlush, const int followingEcmPsiChange);

/**
 * Signals an upcoming ECM change.
 * @param session The associated ABR session.
 * @param chunkInfo Information about the first chunk in the stream being delivered.
 * @param followingFlush Indicates if the streaming ready follows a flush (channel change/seek).
 */
typedef void (*ABR_DELAY_START)(ABR_SESSION,  const ABR_CHUNK_INFO * const chunkInfo);

/**
 * Signals that the playback point is approaching the expiration point in the
 * review buffer.
 * @param session The associated ABR session.
 * @param expiringInMs The number of milliseconds left in the review buffer.
 */
typedef void (*ABR_REVIEW_BUFFER_EXPIRING)(ABR_SESSION, const unsigned long expiringInMs);

/**
 * Signals that streaming ready notification has not yet been raised because
 * chunk loss has occurred at the beginning of a tune or immediately after a
 * seek.
 * @param session The associated ABR session.
 */
typedef void (*ABR_INITIAL_CONTENT_UNAVAILABLE)(ABR_SESSION);

/**
 * Signals to the application that a request to change the delivery mode has
 * taken effect.
 * @param session The associated ABR session.
 * @param oldDeliveryMode The previous delivery mode.
 * @param newDeliveryMode The new delivery mode.
 */
typedef void (*ABR_DELIVERY_MODE_CHANGE_COMPLETE_NOTIFICATION)(ABR_SESSION, const enum ABR_DELIVERY_MODE oldDeliveryMode, const enum ABR_DELIVERY_MODE newDeliveryMode);

/**
 * Signals to the application that a flush op has completed
 * @param session The associated ABR session.
 */
typedef void (*ABR_FLUSH_COMPLETE_NOTIFICATION)(ABR_SESSION);

/**
 * the callback to filter the subchannels. Filtering criteria is held in the host app.
 * @param session The associated ABR session.
 * @param subchannels An array of  subchannel detail structures.
 * @param noOfSubchans The number of subchannel detail structures in the array.
 * @param chunkDurationMs The approximate duration of a chunk.
 */
typedef void (*ABR_REFRESH_SUBCHANNELS)(ABR_SESSION, ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs);

/**
 * Get the PTS of the last displayed video frame.
 * @param session The associated ABR session.
 * @return The PTS value of the last displayed video frame.
 */
typedef ABR_PTS_90_KHZ (*ABR_LAST_DISPLAYED_VIDEO_PTS)(ABR_SESSION);

/**
 * If the indexing information assocated with a chunk download has a decryption key change associated with it,
 * then ABR will raise a callback to notify the application that it must retrieve the URI before
 * decrypting the next decryption operation.
 *
 * @param uri The URI of the decryption key.
 */
typedef void (*ABR_HANDLE_KEY_URI_CHANGE)(ABR_SESSION, const char *const uri);

/**
 * Process the contents of the chunk once it is completely downloaded and ready for internal processing.
 * @param session The associated ABR session.
 * @param chunk The current chunk that may required pre-processessing.
 * @param preProcessInfo A structure containing all the required information to allow the host app to do the required pre-processing.
 * Note: The ABR_PREPROCESS_INFO structure will equal NULL if there is no plaintext fragment.
 */
typedef int (*ABR_PREPROCESS_CHUNK)(ABR_SESSION,
                                    ABR_CIRCULAR_BUFFER_ENTRY *const chunk,
                                    const ABR_PREPROCESS_INFO *const preProcessInfo);

/**
 * Asynchronously process a smaller section of a chunk.
 *
 * Once a call has been made with a given preProcessInfo->streamId value, there will be no more calls with the same value until
 * AbrNotifyPreProcessingComplete() is called with the same preProcessInfo->streamId value.
 * Multiple calls will be made with different streamId values to process audio and video data in parallel in multi-stream scenarios (HLSv4+ or DASH)
 *
 * The following information MUST be stored and used for the corresponding AbrNotifyPreProcessingComplete() call in the ABR_PREPROCESS_INFO structure:
 *  1. streamId - this used to link the ABR_ASYNC_PREPROCESS_CHUNK and AbrNotifyPreProcessingComplete() calls and must be passed back to ABR
 *  2. referencePts - the initial value should be returned to ABR, if the preprocessor can extract a PTS value for this content during
 *     localisation then it can replace the passed in value
 *  3. initialisationVector / initialisationVectorOverride - if bulk localisation is used then the new IV after localisation can be passed to ABR
 *     - when the data is delivered it will include this new IV information in the start of chunk callback
 *
 * For the start of every chunk ABR_FIRST_ENCRYPTED_SECTION shall be
 * set within preProcessInfo->sectionInfoFlag. In this scenario, the IV specified shall be the one found in the incoming stream / metadata.
 * In the case that the host is decrypting, the contents of the structure shall remain unchanged.
 *
 * For the last call for the chunk (i.e. where the cipher chain ends), ABR_LAST_ENCRYPTED_SECTION shall be set within preProcessInfo->sectionInfoFlag
 * and the host will be required to remove any padding used in the stream by updating the dataLength parameter.
 *
 * ABR_INTERNAL_DRM_HANDLING only - Apart from the first section, ABR will populate preProcessInfo->initialisationVector with the previous
 * encrypted bytes (of size equal to preProcessInfo->initialisationVectorLength) and use the same ecmPolarity. Where the library provides
 * non-contiguous data, it shall be responsible for providing the correct encrypted bytes as part of the IV.
 *
 * Whilst source, intermediate and destination buffers can be independently set, they may all be the same in the case of in-place processing.
 *
 * @param[in] session               The associated ABR session.
 * @param[in] preProcessInfo        Information required to allow preprocessing.
 * @param[in] sourceData            The incoming data for preprocessing.
 * @param[in] intermediateBuffer    The intermediate buffer used by the host for holding data during preprocessing
 *                                  (if the host platform requires it).
 * @param[in] destinationBuffer     The output buffer for preprocessed data.
 * @param[in] dataLength            The caller specifies the number of bytes in sourceData.
 * @param[out] result               Host application may set this value where pre-processing is not successful.
 *                                  This is ignored where the return value is PREPROCESSING_SUCCESSFUL.
 *
 * @return One of PREPROCESSSING_FAILED, PREPROCESSING_NOT_DONE, PREPROCESSING_SUCCESSFUL.
 *         In the latter case, the preprocessing request has been issued but hasn't yet completed.
 *         The host will call AbrNotifyPreProcessingComplete() once it has completed.
 */
typedef int (*ABR_ASYNC_PREPROCESS_CHUNK)(ABR_SESSION session,
                                          const ABR_PREPROCESS_INFO *const preProcessInfo,
                                          const unsigned char *const sourceData,
                                          unsigned char *const intermediateBuffer,
                                          unsigned char *const destinationBuffer,
                                          const unsigned long dataLength,
                                          ABR_PREPROCESS_RESULT *const result);

typedef enum _ABR_LICENSE_ACQUISITION_STATUS {
    ABR_LICENSE_ACQUISITION_NOT_NEEDED = 0,     // No need to wait for AbrNotifyLicenseAcquisitionComplete, carry on with playback
    ABR_LICENSE_ACQUISITION_WAIT = 1,           // Wait for AbrNotifyLicenseAcquisitionComplete, no preprocess calls until it is received
 } ABR_LICENSE_ACQUISITION_STATUS;

/**
 * Callback to notify the client of encryption metadata available within the manifest during tuning.
 * If license acquisition can be performed asynchronously, return ABR_LICENSE_ACQUISITION_WAIT
 * And use AbrNotifyLicenseAcquisitionComplete to allow ABRLib to continue.
 * @note DASH MPDs can include multiple keyId values, this will be represented by multiple ABR_DRM_METADATA_CENC_KEYID entries instead of the normal single entry
 *
 * @param session The associated ABR session.
 * @param preProcessInfo An array of preprocessing structures, only streamId and the drmMetadataEntries parts will be used
 * @param numberOfPreProcessInfo The number of preProcessInfo structures in the array.
 * @return value indicating if AbrNotifyLicenseAcquisitionComplete will be called later
 */
typedef ABR_LICENSE_ACQUISITION_STATUS (*ABR_LICENSE_ACQUISITION)(ABR_SESSION session, const ABR_PREPROCESS_INFO *const preProcessInfo, int numberOfPreProcessInfo);

typedef enum _ABR_LICENSE_ACQUISITION_RESULT {
    ABR_LICENSE_ACQUISITION_SUCCESSFUL = 0,     // Got a license, carry on with playback
    ABR_LICENSE_ACQUISITION_FAILED = 1,         // Stop playback, wait for new channel change or session destruction
} ABR_LICENSE_ACQUISITION_RESULT;

/**
 * Notification that a previous ABR_LICENSE_ACQUISITION callback has finished and playback can proceed
 * @param session The associated ABR session.
 * @param result The result of the callback, should playback stop or continue
 */
void AbrNotifyLicenseAcquisitionComplete(const ABR_SESSION session, const ABR_LICENSE_ACQUISITION_RESULT result);

/**
 * Callback to notify the client of the streams available in the session.
 * The client will perform filtering of the available streams in @p streams to
 * indicate the selected streams - within this callback and on return the ABRLib will use
 * the selections within @p streams to determine which streams are to be delivered.
 *
 * @param session The associated ABR session.
 * @param streams An array of stream detail structures. Can be NULL.
 * @param noOfStreams The number of stream detail structures in the array.
 */
typedef void (*ABR_REFRESH_STREAMS)(ABR_SESSION, ABR_STREAM_DETAIL *streams, const int noOfStreams);


/**
 * Receive notification of an error retrieving the pointer file and indicate
 * the action the ABR library should take in response.
 * @param session  The associated ABR session.
 * @param abrStatus A status code indicating the error that has occurred.
 * @return The action that ABR should take in response to the error.
 */
typedef enum RETRIEVAL_ERROR_ACTION (*ABR_RETRIEVAL_ERROR)(ABR_SESSION session, const enum ABR_STATUS abrStatus);


/**
 * Receive notification of an error retrieving the pointer file and indicate
 * the action the ABR library should take in response.
 *
 * @param session  The associated ABR session.
 * @param abrStatus A status code indicating the error that has occurred.
 * @param downloadStatusInfo Segment download details.
 * @return The action that ABR should take in response to the error.
 */
typedef enum RETRIEVAL_ERROR_ACTION (*ABR_RETRIEVAL_ERROR_EX)(ABR_SESSION session, const enum ABR_STATUS abrStatus, const ABR_DOWNLOADED_SEGMENT_STATUS *downloadStatusInfo);


typedef enum RETRIEVAL_ERROR_ACTION (*ABR_INDEXING_RETRIEVAL_ERROR_EX)(ABR_SESSION session, const enum ABR_STATUS abrStatus, const ABR_DOWNLOADED_INDEXING_STATUS *downloadStatusInfo);


/**
 * Portion of TS packet payload.
 */
typedef struct _ABR_TS_PACKET_PAYLOAD_PORTION {
    const unsigned char *_data; /** <address of start of data */
    unsigned long _dataLength; /** <amount of data in portion */
} ABR_TS_PACKET_PAYLOAD_PORTION;


/**
* Struct used to describe an encrypted sample
*/
typedef struct _ABR_CENC {
    /**
    * If _flags & 1 is non-zero then sub-samples are chained together implying that all encrypted bytes
    * must effectively be concatenated into contiguous memory prior to decryption (the implementation may
    * not do this but the result must be equivalent). If flags & 1 is zero then sub-samples are not chained
    * together and the IV specified shall be applied at the start of each sub-sample.
    */
    unsigned char _flags;
    /// The key Id used to encrypt the content
    unsigned char _keyId[16];
    //_schemeType used to define encryption scheme
    uint32_t _schemeType;
    /// For pattern-based schemes, _encryptedBlockCount and _skipBlockCount will be non-zero and the decryptor will apply
    /// that pattern to the bytes of media covered by _encryptedByteCount entries. For example, a 1 in 10 scheme would
    /// set _encryptedBlockCount to 1 and _skipBlockCount to 9.
    unsigned char _encryptedBlockCount;
    unsigned char _skipBlockCount;
    /// Length of initialization vector
    unsigned char _ivSize;
    /// Initialization vector
    unsigned char *_iv;
    /// Size of subsample array
    unsigned short _subsampleCount;
    struct SubSample {
        unsigned short _clearByteCount;   /// Number of non encrypted bytes in the sample
        unsigned int _encryptedByteCount; /// Number of encrypted bytes in the sample
    } *subsamples;
} ABR_CENC;

typedef struct _ABR_NAL_LENGTH {
    unsigned int _nalLength; /**< The length of a NAL. This matches the sum of clear and encrypted bytes in an ABR_CENC::SubSample */
    unsigned char _nalType; /**< The type of each NAL in _data of ABR_PES */
} ABR_NAL_LENGTH;

typedef struct _ABR_PES {
    ABR_PTS_90_KHZ _pts; /**< Display time of the associated ES */
    const ABR_TS_PACKET_PAYLOAD_PORTION *_data; /**< Portions of TS that constitute the PES */
    unsigned long _dataCount; /**< Number of portions */
    abr_uint16_t _id; /**< Identifier of stream that data relates to. */
    unsigned long _cencCount; /**< Number of CENC structures to follow. */
    ABR_CENC* _cenc; /**< Used to describe sample */
    unsigned long _nalLengthCount; /**< Number of NalLength structures to follow. */
    ABR_NAL_LENGTH* _nalLengths; /**< Used to describe nal lengths and their type. */
    ABR_STREAM_TYPE _streamType; /**< Stream type as defined by #ABR_STREAM_TYPE */
} ABR_PES;

/**
 * With the inclusion of Smooth and IsoBmff content stream capability, the usage
 * of ABR_TS_PACKET_PAYLOAD_PORTION throughout the ABR Client code isn't
 * restricted any longer to TS packets. For this reason, the internal
 * declaration of ABR_TS_PACKET_PAYLOAD_PORTION has been deprecated in favor of
 * the more generic term "ABR_DATA_PARTICLE". For backwards compatibility the
 * original struct definition will remain in place, but future uses should
 * utilize the new nomenclature wherever possible.
 */
typedef ABR_TS_PACKET_PAYLOAD_PORTION ABR_DATA_PARTICLE;

/**
 * Provide a callback on every complete PES encapsulated access unit.
 */
#ifdef ABR_USE_STREAM_FLAGS
typedef void (*ABR_HANDLE_PES)(ABR_SESSION, const ABR_PES *const pes, const unsigned int streamFlags);
#else
typedef void (*ABR_HANDLE_PES)(ABR_SESSION, const ABR_PES *const pes);
#endif

/** @{ Demultiplexing options */

/**
 * Provide a callback to handle a tick from the ABR library.
 */
typedef void (*ABR_HANDLE_DEMUX_TICK)(ABR_SESSION, const ABR_PTS_90_KHZ tick);

/**
 * NAL
 * The portions of the TS making up the NAL begin with the byte immediately following the
 * four bytes of the startcode / type.
 */
typedef struct ABR_H264_NAL_ {
    unsigned char _nalTypeByte; /** <The first byte of the NAL */
    const ABR_TS_PACKET_PAYLOAD_PORTION *_data; /** <Portions of TS that constitute the NAL */
    unsigned long _dataCount; /** <Number of portions */
} ABR_H264_NAL;

/**
 * Provide a callback on every video frame as an array of NALs.
 */
typedef void (*ABR_HANDLE_H264_PICTURE)(ABR_SESSION, const ABR_PES *const pes, const ABR_H264_NAL *const nals, const unsigned long nalCount);

typedef struct ABR_AUDIO_SPECIFIC_CONFIG_ {
    unsigned char *bytes;/** < at least: type, sampling frequency and channel configuration */
    unsigned char byteLength;/** <number of bytes in config */
} ABR_AUDIO_SPECIFIC_CONFIG;

/**
 * Signal that data is ready.
 * This is the equivalent of ABR_STREAMING_READY when using the software demultiplexer.
 * For H264, the parameter set NALs are specified as arguments.
 * NAL-7 is sequence parameter set.
 * NAL-8 is picture parameter set.
 * For audio, the audio specific configuration is specified.
 */
typedef void (*ABR_HANDLE_DEMUX_READY)(ABR_SESSION, const ABR_H264_NAL *const nals, const unsigned long nalCount, const ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig);

typedef void (*ABR_UTC_NOTIFICATION)(ABR_SESSION session, const int notificationHandle, const abr_uint64_t notificationTime, ABR_USER_DATA opaqueData);

typedef struct _ABR_CHUNK_TOKEN_ENTRY {
    ABR_CHUNK_TOKEN value;
    enum { Flushed, CantFlush, NotValid } flushResult;
} ABR_CHUNK_TOKEN_ENTRY;

/**
 * Request to flush all data from the delivery pipeline and decoder.
 * Used to reset on stream changes, seeks, language selection changes, etc.
 * Zero tokens means flush everything, if tokens are not unique then flushing just that content type (audio, etc)
 * Otherwise only the tokens listed should be flushed, failure to flush can be reported back through the flushResult for each token
 */
typedef void (*ABR_FLUSH_CHUNK_TOKENS)(ABR_SESSION session, ABR_CHUNK_TOKEN_ENTRY *tokens, const int tokenCount);

enum ABR_SEEK_BOUNDARY_CLIPPING {
    /** The seek request was not clipped to an asset boundary. */
    ABR_SEEK_NOT_CLIPPED,
    /** The seek request was clipped to the start of the asset. */
    ABR_SEEK_CLIPPED_START,
    /** The seek request was clipped to the end of the asset. */
    ABR_SEEK_CLIPPED_END,
    /** Seek was not completed before the timeout expired. */
    ABR_SEEK_TIMEOUT,
    /** Seek failed. */
    ABR_SEEK_FAILED
};

/**
 * Return boundary clipping and last seek position to the host
 * @param boundaryClipping indicates if the seek request was clipped to an asset boundary
 * @param lastSeekPosition the last position client seeked
 */
typedef void (*ABR_SEEK_COMPLETE)(ABR_SESSION session, const enum ABR_SEEK_BOUNDARY_CLIPPING boundaryClipping, const int lastSeekPosition);

/**
 * Callback made when the next segment to be downloaded pertains to a new period. Instructions
 * on any change in handling can be provided by the host in the #_periodHandling member of
 * the parameter #periodTransitionInfo.
 *
 * Currently this callback is made only during trick-mode.
 *
 * @param [in] session Handle identifying the session this callback is being made for.
 * @param [in, out] Object of type #ABR_PERIOD_TRANSITION_INFO whose fields #_periodId and #_periodIdLength together identifies
 *  the period the callback is being made for and field #_periodHandling set by the host mark the action to be taken by ABR client.
 */
typedef void (*ABR_HANDLE_PERIOD_TRANSITION)(ABR_SESSION session, ABR_PERIOD_TRANSITION_INFO *periodTransitionInfo);

/**
 * Callback made to notify list of URI's requested as part of AbrGetIFrameDetails API invocation.
 * @param [in] session Handle identifying the session this callback is being made for.
 * @param [out] uriList list of URI's
  */
typedef void (*ABR_SEGMENT_URI_DETAILS)(ABR_SESSION session, const ABR_URI_LIST* uriList);

/**
 * Set the function for the ABR library to use for logging.
 * Should be called before any sessions are created
 * @note Avoid mixing calls to AbrSetLogger and AbrSetLoggerEx
 * @param logger Callback function for logging, must be thread-safe
 * @param maxLineLength Maximum line length before log lines are truncated, set to zero for default behaviour, (unsigned int)-1 for no truncation
 * Max line length controls how critically important log messages are split to avoid being truncated, this is only used to show session configuration
 */
void AbrSetLoggerEx(ABR_LOGGER_EX logger, unsigned int maxLineLength);

/**
 * Set the function for the ABR library to use for logging.
 * Should be called before any sessions are created
 * @note Avoid mixing calls to AbrSetLogger and AbrSetLoggerEx
 * @param logger Callback function for logging, must be thread-safe
 */
void AbrSetLogger(ABR_LOGGER logger);

/**
 * Extracts the log level from the generic given level
 * Given level includes: 8 bits priority | 16 bits reserved | 8 bits level
 * @param level is the generic log level that includes priority
 */
abr_uint8_t AbrLoggerExtractLogLevel(const int level);

/**
 * Extracts the priority from the generic given level
 * Given level includes: 8 bits priority | 16 bits reserved | 8 bits level
 * @param level is the generic log level that includes priority
 */
abr_uint8_t AbrLoggerExtractPriority(const int level);

/**
 * there are two types of HTTP available API, sync and async, in the first one the caller thread will be block
 * in the call. For the second time, the call will return inmediatetly and the result will be notified later.
 * @param httpClientType Sets the type of client used for new sessions
 * @note Default client type is currently ABR_HTTP_SYNC_TYPE, but this will change when the async code is considered stable
 */
void AbrSetHttpApiType(ABR_HTTP_API_TYPE httpClientType);
/**
 * @returns the type of Http Api that will be used for new sessions
 */
ABR_HTTP_API_TYPE AbrGetHttpApiType(void);

typedef struct abr_callbacks_t {
    ABR_START_OF_CONTENT          _startOfContent;
    ABR_END_OF_CONTENT            _endOfContent;
    ABR_START_OF_CHUNK            _startOfChunk;
    ABR_END_OF_CHUNK              _endOfChunk;
    ABR_HANDLE_DATA               _handleData;
    ABR_RENDER_DATA               _renderData;
    ABR_STATUS_CATCHER            _statusCatcher;
    ABR_UTC_NOTIFICATION          _handleUTCNotification; // This callback is deprecated and will not be used. Should be null.
    /**
     * Function for capturing statistics from the ABR library.
     */
    ABR_EXPOSE_STATS              _handleStatistics;
    /**
     * Function for handling data ahead of its usage.
     */
    ABR_STREAMING_READY           _handleStreamingReady;
    /**
     * Function for filtering the list of available subchannels.
     */
    ABR_REFRESH_SUBCHANNELS       _refreshSubchannels;
    /**
     * Allows the library to request the PTS of the last displayed video frame.
     * If specified, the library shall not use pacing and shall estimate the buffer size
     * based on the data it passes downstream immediately and the value returned from this
     * function.
     */
    ABR_LAST_DISPLAYED_VIDEO_PTS  _getLastDisplayPts;
    /**
     * Function for handling expiration of the review buffer.  Notification will
     * be sent twice.  The first notification will be sent at the configured
     * notification period.  The second notification will be sent when the review
     * buffer expiry period is 0.
     */
    ABR_REVIEW_BUFFER_EXPIRING _handleReviewBufferExpiring;
    /**
     * Function for notifying the host application that the initial content in
     * the delivery buffer is missing chunk content.
     */
    ABR_INITIAL_CONTENT_UNAVAILABLE _handleInitialContentUnavailable;

    /**
     * Function for notifying the host application that a delivery mode change
     * request has taken effect.
     */
    ABR_DELIVERY_MODE_CHANGE_COMPLETE_NOTIFICATION _handleDeliveryModeChangeCompleteNotification;

    /**
     * Function for notifying the host application that a flush has completed
     */
    ABR_FLUSH_COMPLETE_NOTIFICATION _handleFlushCompleteNotification;

    /**
     * Function for notifying the host application that an error occurred
     * retrieving indexing information from the client.  The client can control
     * the action that ABR should take in response via the return code.  If the
     * callback is unimplemented, then ABR will not retry and await a channel
     * change or seek.
     */
    ABR_RETRIEVAL_ERROR _handleIndexingRetrievalError;

    /**
     * Function for notifying the host application that an error occurred
     * retrieving chunk data from the client.  The callback is only made in
     * scenarios where the failure would cause playback to stop.  For instance,
     * in VOD download after the minimum bitrate fails to download.  The client
     * can control the action that ABR should take in response via the return
     * code.  If the callback is unimplemented then ABR will not retry and will
     * await a channel change or seek.
     */
    ABR_RETRIEVAL_ERROR _handleContentRetrievalError;

    /**
     * Called whenever the library needs to establish the locality of an asset or segment
     */
    ABR_CHECK_URL_PROXIMITY _checkUrlProximity;
    /**
     * Called whenever the proximity of an asset being played has changed
     */
    ABR_HANDLE_PROXIMITY_CHANGE   _handleProximityChange;

    /**
     * Function for filtering the list of available streams, where there may be
     * multiple streams of a given type (e.g. multiple Audio).
     */
    ABR_REFRESH_STREAMS _refreshStreams;

    struct Demux {
        /**
         *
         */
        ABR_HANDLE_DEMUX_READY        _handleReady;
        /**
         * Specifying this callback enables the library's software demultiplexer.
         * This callback will be called wherever the library would have generated a callback
         * when pacing TS. It is hence equivalent to paced output.
         * The timestamp is equivalent to PCR in TS delivery.
         */
        ABR_HANDLE_DEMUX_TICK         _handleTick;
        /**
         * Specifying this callback allows the host application to receive the demultiplexed audio (without TS).
         * This callback is ignored if _handleDemuxTick is not specified.
         * The host application must use the data specified in the callback during the scope of the callback
         * or copy the data. The library may release the memory at any time once the callback returns.
         * Even if the demux is enabled, the host application does not have to provide this callback.
         * The first found audio PID shall be latched for the duration of a playback session.
         * @todo Provide callback for advanced handling of multiple audio.
         */
        ABR_HANDLE_PES                _handleAudioPes;
        /**
         * Specifying this callback allows the host application to receive the demultiplexed H264 video (without TS) grouped
         * into NAL features.
         * This callback is ignored if _handleDemuxTick is not specified.
         * The host application must use the data specified in the callback during the scope of the callback
         * or copy the data. The library may release the memory at any time once the callback returns.
         * Even if the demux is enabled, the host application does not have to provide this callback.
         */
        ABR_HANDLE_H264_PICTURE       _handleH264Video;
        /**
         * This callback is mutually exclusive from the two above.  It indicates that the client desires output in the form of PES.
         */
        ABR_HANDLE_PES                _handleAllPes;
    } _demux;

    struct Network {
        ABR_START_OF_ASSET_DOWNLOAD   _startOfAssetDownload;
        /* Called when the module has finished downloading an asset.  The
         * last chunk has been received over http, this is likely to be
         * before the last TS chunk has been delivered to the client.
         * */
        ABR_END_OF_ASSET_DOWNLOAD     _endOfAssetDownload;
        /**
         * Called from the preprocessing thread (allowing more content to download on receiver thread)
         * Allows host application to modify content ahead of use in ABR library.
         */
        ABR_PREPROCESS_CHUNK          _preProcessChunk;
        /**
         * Called during chunk transfer to allow the host to modify content ahead of use within the library.
         */
        ABR_ASYNC_PREPROCESS_CHUNK    _preProcessAsync;
        /**
         * Called from the preprocessing thread when the application is required to request a new decryption key
         * for descambling the content which shall follow it.
         */
        ABR_HANDLE_KEY_URI_CHANGE     _handleKeyUriChange;
        /**
         * Called whenever a change in the asset's duration is detected or its type changes from "growing VOD" to "VOD".
         */
        ABR_START_OF_ASSET_DOWNLOAD   _handleAssetDetailChange;
    } _network;
    // Download is NOW DEPRECATED
    struct Download {
        /**
         * Called whenever the library needs to update the local copy of the DASH MPD
         * to indicate what is available for offline playback. As the call is made from the delivery thread,
         * this function shall simply block until the manifest is written to disk.
         */
        ABR_PERSIST_FULL_MANIFEST   _persistFullManifest;
        /**
         * Called whenever the library needs to store an asset segment locally
         * this function shall simply block until the segment is written to disk.
         */
        ABR_PERSIST_FULL_SEGMENT   _persistFullSegment;
    } _download;

    /**
     * Allows the library to provide chunk information ahead of the chunk change when using paced output.
     */
    ABR_DELAY_START           _handleDelayStart;

    /**
     * Allows the library to request some, most or all chunks are flushed
     */
    ABR_FLUSH_CHUNK_TOKENS _flushChunkTokens;

    /**
     * Triggered on initial tune, if there is license metadata in the manifest/playlist
     * DRM system can suspend tuning while license is acquired, notify ABR that tuning can
     * proceed with AbrNotifyLicenseAcquisitionComplete
     */
    ABR_LICENSE_ACQUISITION _licenseAcquisition;

    /**
     * Triggered if seek is complete
     */
    ABR_SEEK_COMPLETE _seekComplete;

    /**
     * To be registered in place of _handleContentRetrievalError for additional info for segment downloads
     * It reports additional segment download details.
     * The client MUST NOT attempt to register both the extended and existing
     * Content Retrieval Error callbacks at the same time.
     * DOWNLOAD_STATUS_INFO pointer will become invalid after the callback returns.
     */
    ABR_RETRIEVAL_ERROR_EX _handleContentRetrievalErrorEx;

    /**
     * To be registered in place of _handleIndexingRetrievalError for additional info for playlist/manifest downloads
     * It reports additional playlist download details.
     * The client MUST NOT attempt to register both the extended and existing
     * Index Retrieval Error callbacks at the same time.
     * PLAYLIST_STATUS_INFO pointer will become invalid after the callback returns.
     */
    ABR_INDEXING_RETRIEVAL_ERROR_EX _handleIndexingRetrievalErrorEx;

    /**
     * Callback to notify the app of transition between the bitrate selection states.
     */
    ABR_SELECTION_STATE_CHANGE_NOTIFICATION _stateChangeNotification;

    /**
     * Callback to prompt the host and accept the choice of DASH period transition handling. Introduced
     * originally for optionally skipping advertisements in assets with ads appearing as different periods.
     */
    ABR_HANDLE_PERIOD_TRANSITION _handlePeriodTransition;

    /**
     * Callback to provide information about Segement URI's requested as part of AbrGetIFrameDetails API invocation.
     */
    ABR_SEGMENT_URI_DETAILS _handleSegmentUriDetails;
} ABR_CALLBACKS;

typedef struct _ABR_SELECTION_CRITERIA {
    // We should not start at a lower representation than this bits per second value.
    // TBD whether this is replaced with first in playlist when not set. GarethBowen to provide sky's input
    int _lowerBoundBps;
    // We should not start displaying video until we have buffered this amount of content
    int _minContentBufferedMs;
    // We should aim to achieve the above amount of content within this timeframe
    int _targetDeadlineMs;
} ABR_SELECTION_CRITERIA;

typedef enum _ABR_DASH_TRICKMODE_TYPE {
    ABR_DASH_TRICKMODE_WITH_REGULAR_SEGMENTS = 1,     // Will extract IFrames from video segment stream for trick mode
    ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS = 2   // Will have a dedicated IFrame segment stream for trick mode
} ABR_DASH_TRICKMODE_TYPE;


/**
 * Area for larger set of quirks to be specified. These can/are used when there are project specific quirks
 * for which a common logic cannot be arrived at.
 */
typedef struct _ABR_CONFIG_QUIRKS {
    /* Depending on the downstream processing, selection of an audio segment with its start time ahead of video
     * might result in problems. This field helps decide on when go ahead with the segment following the one with
     * which covers the start of the selected video segment.*/

    /** Threshold expressed as percentage of the timespan */
    unsigned long _quirkDashInitialAudioSelectionSnapThresholdPct;

    /** Threshold expressed in milliseconds to the segment to snap to this takes priority over the percentage value */
    unsigned long _quirkDashInitialAudioSelectionSnapThresholdMs;

    /**
     * If the buffer level after next scheduled reload will be less than maximum of
     * (_bufLowThresholdInSegDurPercent % of segment Duration) and _bufLowThresholdInMs ,
     * then quicker out of turn reload will be triggered.
     */
    unsigned long _dashMpdOotReloadBufLowThresholdInSegDurPercent;
    unsigned long _dashMpdOotReloadBufLowThresholdInMs;
} ABR_CONFIG_QUIRKS;

/**
 * A struct for the ABR session configuration options.
 */
typedef struct abr_session_config_t {
    /** The type of ABR protocol to use e.g. NDS or MS Smooth Streaming etc.
     * Passing NDS ,HLS and DASH will have same effect
     **/
    enum ABR_PROTOCOL_TYPE _protocolType;
    /**
     * Indicates if this session is being used for playback or download.
     */
    enum ABR_SESSION_TYPE _sessionType;
    /**
     * The maximum number of bytes that may be used by the library for holding the TS.
     * Zero is not a sensible value for use with HLS/DASH VOD. In this scenario we will estimate
     * the smallest sensible value and use that.
     */
    unsigned long _maximumMemoryPoolSize;
    /**
     * The initial user data.
     */
    ABR_USER_DATA _userData;
    /**
     * DEPRECATED: Use _Selection options to define a target video deadline for each tune/seek/underflow scenario
     */
    long _afterChangeTuneTimeMs;
    /**
     * The amount of burst to provide above the PCR-PTS gap.
     */
    short _ptsBurstAdaptationMs;
    /**
     * The time in milliseconds ahead of the chunk change to provide
     * information.
     */
    unsigned long _delayStartMs;
    /**
     * The number of milliseconds before the review buffer expiration to send a
     * notification.
     */
    unsigned long _reviewBufferExpirationNoticeMs;
    /**
     * When non-zero, support live/review buffer distinction in ABR,
     * disregarding actual position in stream for live.
     */
    unsigned char _enableVirtualLivePoint;
    /**
     * When non-zero, this is the maximum size in bytes that will be delivered
     * in one handleData callback.
     */
    unsigned long _maxDeliveryPerHandleData;
    /**
     * The amount of guard to insert to allow for clock drift in live streams
     * in milliseconds.  A value of zero will provide a default 6 second guard
     * period.
     */
    unsigned long _livePointGuardMs;
    /**
     * The amount of time for network unavailability to backoff between content
     * requests in milliseconds.  A value of zero will provide a default 500ms
     * back off interval.
     */
    unsigned long _networkUnavailableBackoffMs;

    struct Decrypt {
        /**
         * The maximum amount of data (in bytes) that can be transferred in One DMA block.
         * If this is 0xffffffff then the maximum size of a DMA block is unlimited
         */
        unsigned long _blockSizeMax;

        /**
         * The minimum amount of data (in bytes) that can be transferred in one DMA block
         */
        unsigned long _blockSizeMin;

        /**
         * The block size step (in bytes) for the DMA block.
         *  The block size used shall be a multiple of this step
         */
        unsigned long _blockSizeStep;

        /**
         * The alignment (in bytes) of the src and dst buffers for the decryption
         */
        short _blockAddressAlignment;

        /**
         * The decryption destination buffer, only valid if decryptInPlace = zero
         */
        char *_destBuff;

        /**
         * The decryption destination buffer length (in bytes)
         */
        unsigned long _destBuffLength;

        /**
         * Decryption in place supported (zero not supported)
         */
        short _inPlace;

        /**
         * VGV license identifier with an ABR session
         */
        unsigned char * _drm_license_id;

        /**
         * VGV license identifier length
         */
        unsigned long _drm_license_id_len;

        /**
         * buffer to use for DRM decryption
         */
        unsigned char * _drm_decrypt_buffer;

        /**
         * length of buffer used for DRM decryption
         */
        unsigned long _drm_decrypt_buffer_len;

        /**
         * The number of bytes of _drm_decrypt_video_buffer_len that should be used for video decryption.
         * and must be less than _drm_decrypt_buffer_len.
         * If not specified or length is zero, then will default to _drm_decrypt_buffer_len / 2
         */
        unsigned long _drm_decrypt_video_buffer_len;

    } _decrypt;

    /**
     * Buffer to use for memory allocations required for the session.
     * If NULL, allocations will be made with the standard platform malloc implementation.
     */
    char* _systemBuffer;

    /**
     * The system buffer length in bytes.
     */
    unsigned long _systemBufferLength;

    /**
     * Selects adaptive strategy.
     */
    enum ABR_STRATEGY_TYPE _strategyType;

    /**
     * The maximum number of consecutive redirections allowed.
     * A value of zero will provide a default value of 10.
     */
    unsigned long _maxConsecutiveRedirections;

    /**
     * Bitmask for metadata options.
     * Bit 1: If it isn't set, only the master playlist is to be downloaded (not supported yet)
     * Bit 2: If it is set, the ID3 header is stripped.
     */
    unsigned int _metadataParsingControl;

    /**
     * The default segment duration to use when the true duration is not yet known
     */
    unsigned long _defaultSegmentDurationMs;

    /**
     * The maximum number of bytes that may be used by the library for holding audio data [Async].
     * Using a negative value will mean the value of _maximumMemoryPoolSize will be used.
     * Using Zero will disable support for Audio streams.
     */
    long _maximumAudioMemoryPoolSize;
    /**
     * The maximum number of bytes that may be used by the library for holding subtitle data [Async].
     * Using a negative value will mean the value of _maximumMemoryPoolSize will be used.
     * Using Zero will disable support for Subtitle streams.
     */
    long _maximumSubtitleMemoryPoolSize;

    /**
     * DEPRECATED: Use _Selection._TransitionPoints._maxBufferMs
     */
    unsigned long _cappedBufferLevelMs;

     /**
     * Alters the behaviour of ABR Client with the _flushChunkTokens callback
     *
     *   "FlushAllMedia" implies that partial flushing is not available
     *    If the flush callback is provided, the ABR client can only flush the entire downstream pipeline and must not use tokens
     *    for partial flushing (the resultant behavior is undefined). This is equivalent to existing functionality.If the flush callback
     *    is not provided, there is no flush capability at all and the ABR client functionality is best-effort only.This is a regression
     *    of functionality compared to the existing implementation and should be avoided.
     *
     *   "FlushPerMedia" implies that the host can flush individual media pipelines so the ABR client can specify tokens but the token value
     *    will be the stream ID of the media and the host shall completely flush that media
     *
     *   "FlushPartialMedia" implies that the host can partially flush any media pipeline and can specify any combination of tokens
     */
    enum FlushCapability { FlushAllMedia, FlushPerMedia, FlushPartialMedia } _flushCapabilities;

    /**
     * Set Limit to deliiver iframes while trickmodes
     * Using zero will default to 2 frames per second
     */
    unsigned long _cappedIframeToDeliver;

    /**
     * A number of milliseconds that must elapse between statistics reports sent as a result of observed bitrate
     * change. Such a report will reset the delay until the next regularly scheduled report.
     *
     * Using zero will disable reports triggered as a result of observed bitrate change.
     */
    unsigned int _onChangeStatsReportPeriod;

    /**
     * Maximum allowed number of bytes for playlist/manifest downloads.
     * Downloads that exceed this size will fail, and playback will break.
     *
     * Using zero will set the limit to 50MB.
     * Set to (unsigned long(-1)) for unlimited size.
     */
    unsigned long _maximumDownloadManifestSize;

    /**
     * List of additional private headers that should be read from the http response
     * and returned to the user in the ABR_FEEDBACK_URI list of the ABR_FEEDBACK_DETAILS.
     * The ABR library will copy the strings from the config structure when the function
     * @AbrCreateSession is called. The caller should ensure that the memory allocated
     * for the string array is available until such time as that function is called.
     */
    char** _additionalPrivateHeaders;

    /**
     * The number of additional private headers
     * Set this to zero if no additional private headers are requested
     */
    unsigned int _numberOfAdditionalPrivateHeaders;

    /**
     * The minimum number of milliseconds between bitrate measument updates. Longer values
     * will result in a "smoothed" view of the available bandwidth, at the expense of being
     * able to respond quickly to changes in available bandwidth.
     * Defaults to 500ms.
     */
    int _minimumGapBetweenRateUpdatesMs;

    /**
     * The number of consecutive bitrate measurements that are significantly below the average
     * bitrate that will cause the average bitrate to be cleared.
     * Larger values will cause the client to handle sudden temporary drops in throughput more
     * smoothly, at the expense of not being able to respond so quickly to prolonged drops in
     * available bandwidth.
     * Defaults to 1.
     */
    unsigned int _numConsecutiveLowBitratesToClearAvgBitrate;

    /**
     * Behaviour to use on tuning/seeking if _afterChangeTuneTimeMs is ABR_CONFIG_PARAMETER_NOT_SET.
     * Possible values: ABR_DROP_TO_LOWEST_BITRATE or ABR_CHOOSE_FIRST_BITRATE.
     */
    short _behaviourWithoutObservedThroughput;

    struct Selection {
        // the selection criteria when we are tuning
        ABR_SELECTION_CRITERIA _tune;

        // the selection criteria when we are seeking
        ABR_SELECTION_CRITERIA _seek;

        // the selection criteria when we have underflowed
        ABR_SELECTION_CRITERIA _underflow;

        struct TransitionPoints {
            // the buffer size in milliseconds when we should transition from buffer fill to lookahead state
            int _fillToLookaheadMs;

            // the buffer size in milliseconds when we should transition from lookahead, back down to buffer fill state
            int _lookaheadToFillMs;

            // the buffer size in milliseconds we should try not to exceed
            int _maxBufferMs;

        } _transitionPoints;
    } _selection;

    /**
      * This variable would hold a derived value. If _preProcessAsync is passed
      * as a valid function pointer, this variable would be set to true.
      */
    bool _didHostPassPreprocessAsyncCbfn;

    /**
      * This variable is applicable to DASH only, if this variable is set to
      * #ABR_DASH_TRICKMODE_WITH_IFRAMEONLY_SEGMENTS and if ABR Client finds that DASH MPD has I-frame only adaptation
      * set (i.e. one annotated with an with \c EssentialProperty or \c SupplementalProperty with \c schemeIdUri set to
      * \c http://dashif.org/guidelines/trickmode), it would use I frames from adaptation set, instead of byte range
      * requests for trick mode.  default value of this variable is #ABR_DASH_TRICKMODE_WITH_REGULAR_SEGMENTS.
      */
    ABR_DASH_TRICKMODE_TYPE _abrDashTrickModeType;

    /**
      * Using this variable, host can indicate that for a DASH live session, if relevant conditions are met,
      * ABR Client should start downloading from latest segment (ignoring value of \c MPD\@suggestedPresentationDelay
      * if present) available in manifest. Host should set this variable to 1 to indicate that ABR Client should tune
      * to latest segment if possible. If this variable is set to 0, ABR Client would be driven by \c MPD\@suggestedPresentationDelay
      * to determine which segment to start download. This variable's value is only applicable for DASH Live.
      * Default value of this variable is 0.
      *
      * @see #_suggestedPresentationDelayInMs
      */
    int _allowStartDownloadFromLatestSegmentInManifest;

    /**
     * For DASH live sessions, this variable provides a lower bound for prefered presentation delay (gap between live
     * and play position). i.e. the higher one among this configuration value and the attribute \c
     * MPD\@suggestedPresentationDelay is used. This does not have effect if config value
     * #_allowStartDownloadFromLatestSegmentInManifest indicates that the \c MPD\@suggestedPresentationDelay has to be
     * ignored. Default value is 0 which effectively makes ABR use the suggested presentation delay signalled in MPD.
     */
    int _suggestedPresentationDelayInMs;

    /**
     * Let the host pass a hint about the type of asset that it plans to consume in the session.
     * The valid values and their meanings are described in #ABR_ASSET_TYPE.
     *
     * Currently its utilised by ABR-C only in DASH based assets and specifically to decide
     * on whether to offset #_segmentPresentationTime (in #ABR_CHUNK_INFO) by milliseconds
     * since epoch till \c MPD\@availabilityStartTime. It does this only in case this field
     * is set to #ABR_ASSET_TYPE_LIVE *and* \c MPD\@type is "dynamic" and not when the hint
     * indicates #ABR_ASSET_TYPE_VOD or #ABR_ASSET_TYPE_GROWING_VOD or when \c MPD\@type is
     * "static"
     */
    enum ABR_ASSET_TYPE _assetTypeHint;

    /**
     * For HLS only This variable can be set by host to indicate what percentage of payload size is permissible to be downloaded before
     * being cancelled with respect to the maximum buffer size. By default value will be set to zero wherein this check will not be done.
     * If set to a value between 1 - 100 then if the payload size greater than the calulated threshold value then the request will be cancelled.
     * Upon cancellation an immediate downshift in variant selection is also prescribed.
     */
    unsigned int _payloadThresholdPercentage;

    /**
     * For Live DASH sessions, this variable provides a higher bound for prefered presentation delay (gap between live
     * and play position). The higher value between _suggestedPresentationDelayInMs and the attribute \c
     * MPD\@suggestedPresentationDelay is used which is in turn restricted to a maximum delay set in this configuration.
     */
    int _maximumPresentationDelayInMs;

#ifdef BROKEN_VHM_DYNAMIC_MANIFESTS
    /**
     * For Live DASH sessions, this variable provides to reload the manifest file in #ABR_ASSET_TYPE_LIVE. The value _manifestUpdateIntervalFallback and the attribute \c
     * MPD\@minimumUpdatePeriod is used in absence of this property in MPD file.
     */
    unsigned int _manifestUpdateIntervalFallback;
#endif

    /**
     * For HLS only This variable can be set by the host to indicate if retunes should be disabled
     * 1. Just after a playlist reload if the next segment is before the live point.
     * 2. If the current position has fallen off the back or front of the playlist.
     * By default this value will be set to false.
     */
    bool _disableRetune;

    /**
    * For DASH sessions, this cinfiguration can be used by the host to provide an interval
    * value in seconds. This interval is utilised in mapping Iframe segment Id's to the
    * corresponding thumbnail time which ia a multiple of this configuration. By default
    * the value is set zero and if no updated value is provided during Session creation
    * then no Iframe info will be shared as part of _startOfAssetDownload callback
    * invocation.
    */
    unsigned int _thumbnailPreferredIntervalMs;

    /**
     * For Dash Demux sessions.
     * Prevents batching of multiple audio frames into audio segments.
     * Set false by default to allow batching.
     */
    bool _singleAudioFrameSegments;

    /**
     * Set of configuration values which might not make sense as a general value usable for all types of clients.
     * often project specific. The individual bits are documented in #ABR_CONFIG_QUIRKS
     */
    ABR_CONFIG_QUIRKS _quirks;

} ABR_SESSION_CONFIG;

/**
 * Create an ABR session.
 *
 * The function pointers specified shall be associated with the newly created session.
 * The delay start behaviour is controlled through a combination of delayStartMs and the _handleDelayStart callback.
 * If the callback is provided, the library shall use it to provide chunk information ahead of the chunk changing as specified
 * by delayStartMs. If the callback is not provided (set to 0), the library shall simply insert the ECMs in the stream ahead of
 * the chunk change by the same amount of time. Specifying a value of zero as delayStartMs disables the capability. Delay start
 * behaviour is only available when using paced output (i.e. _getLastDisplayPts callback shall be 0).
 *
 * Always use AbrCreateSession(ABR_CALLBACKS, ABR_SESSION_CONFIG), specific variants are provided to detect ABI incompatibilities at link time
 * If you get linker errors referring to these AbrCreateSession_AbiXXX functions you should stop and verify that the same preprocessor defines
 * are being used for both the ABR library and the hosting application.
 *
 * @param callbacks List of callbacks to use
 * @param config Per-session configuration
 * @returns ABR session or NULL if no session could be created (bad config or missing callbacks)
 */
 ABR_SESSION AbrCreateSession(ABR_CALLBACKS callbacks, ABR_SESSION_CONFIG config);

/**
 * Destroy an ABR session.
 * If the session is running, it shall be stopped. This function shall only return once the
 * entire session is destroyed and no callbacks can occur after this returns.
 */
void AbrDestroySession(ABR_SESSION session);

/**
 * Associate some opaque user data with an ABR Session.  This can be
 * retrieved using AbrGetUserData
 * @param session the ABR session to associate it with
 * @param data the user data
 */
void AbrSetUserData(ABR_SESSION session, ABR_USER_DATA data);

/**
 * Retrieve the user data associated with the session
 * @param session the ABR session to associate it with
 * @return the user data
 */
ABR_USER_DATA AbrGetUserData(ABR_SESSION session);

enum ABR_POSITION_TYPE {
    /**
     * Sentinal value.
     * DO NOT USE
     */
    ABR_POSITION_INVALID = -1,

    /**
     * The seek request or position query is relative to the start of the asset.
     *  - For live, the start point is considered the point of first tuning and
     *    the seek request can be a negative or positive value.
     *  - For VOD, the start point is considered the start of the asset and the
     *    seek request can only be a positive value.
     *  - The start point used can be overriden in HLS content by using an
     *    EXT-X-START:TIME-OFFSET tag in the playlist.
     */
    ABR_POSITION_START_POINT = 0,

    /**
     * The seek request or position query is relative to the end of the current
     * asset or live point. Seek values for both VOD and live must always be a
     * zero or negative value.
     */
    ABR_POSITION_END_POINT,

    /**
     * The seek request or position query is relative to the current position in
     * the stream.  This allows jump forward or backward from the current position.
     */
    ABR_POSITION_RELATIVE,

    /**
     * The seek request or position query is relative to the start of the review buffer.
     *  - For live, the review buffer start point is the chunk of the review buffer
     *    available on the CDN as indicated in the pointer file.
     *  - For VOD, the review buffer start point is considered the start of the
     *    asset.
     * For both asset types the seek request can only be a positive value.
     */
    ABR_POSITION_REVIEW_BUFFER_START,

    /**
     * The seek request or position query is relative to the start of the current
     * asset.  This allows restarting of the current asset when joining a channel.
     * After the first call, seeks with the API should use ABR_POSITION_RELATIVE,
     * to prevent a seek jumping to the next asset if the current one expires.
     */
    ABR_POSITION_RESTART,

    /**
     * Position query is relative to start of unix epoch ("1970-01-01T00:00.00:00Z"). This is
     * intended for querying the playback position for live sessions. In practice the position
     * value returned is w.r.t start point (#ABR_POSITION_START_POINT) but offset by the epoch
     * time intended by the manifest for content at that point. Seek request with this option
     * would cause AbrSeekToDate to be attempted.
     */
    ABR_POSITION_EPOCH,
};

/**
 * Set the URI from which to pull content.
 *
 * If @param uri doesn't explicitly specify a filename from which to download it is assumed that
 * live or restart consumption is required. The client shall select the correct pointer file
 * based on @param seekPosition. If set to ABR_SEEK_LIVE, the client shall operate in live mode.
 * If set to any other value, the client shall operate in restart mode and the value shall be
 * the target time offset from the start of the restart event. The client shall approximate
 * this time. If it determines that the time is ahead of the current live position, it shall
 * silently switch to live viewing mode.
 *
 * If @param uri does specify a filename from which to download it is assumed that VOD consumption
 * is required. @param seekPosition shall specify the time offset from the start of the asset. The
 * client shall check the downloaded file's mode: if it determines that it belongs to live/restart
 * it shall automatically switch to that mode (as above).
 *
 * Calling this function takes immediate effect. It can be considered a channel-change.
 */
int AbrSetSourceURI(const ABR_SESSION session, const char* const uri, const int seekPosition, const enum ABR_POSITION_TYPE positionMode);

/**
 * Set the URI from which to pull content once the current content is exhausted.
 *
 * @see AbrSetSourceURI() for behaviour.
 *
 * This function can be called once an end of content callback has been triggered. This function
 * can be called directly from that callback. If the application does not supply an ABR_END_OF_CONTENT
 * callback, it shall not use this function.
 *
 * Calling this function allows the host application to queue the next asset once the download of the
 * current content is complete (N.B. it probably will still be playing).
 *
 * Calling this function prior to the callback will result in an error (TBD).
 */
int AbrSetNextSourceURI(const ABR_SESSION session, const char* const uri, const int seekPosition, const enum ABR_POSITION_TYPE positionMode);

/**
 * Begin the transfer of content.
 */
void AbrStart(const ABR_SESSION session);

/**
 * Stop the transfer of content according to the mode specified.
 * A call to this function always stops the output of the library to the app.
 * If the receiver is not stopped, a callback will fire next time data is available.
 * If ABR_STOP_RECEIPT is set then the receiver shall stop transferring across the network.
 * If ABR_STOP_DISCARD_BUFFERED is set then all of the remaining buffer in the deliverer shall be discarded.
 * If ABR_STOP_ASYNCHRONOUS is set and the callback function is provided then this function will return immediately
 * If ABR_STOP_RESYNC is set, start delivery will only start once the next segment is at the initial tuning position
 * and the callback shall be invoked when stop completes. Otherwise, this function will block until all operations
 * have completed. If asynchronous stop is used and the host makes a call to another API without waiting
 * for the callback function to be invoked, the behaviour is undefined.
 *
 * @param[in] stopMode Bit-combination of the defines prefixed with ABR_STOP_
 */
void AbrStop(const ABR_SESSION session, const int stopMode);

/**
 * Pause playback of an asset.  If the playback is currently paused this
 * call has no effect.
 */
void AbrPause(const ABR_SESSION session);

/**
 * Resume playback of a paused asset.  If the playback is not currently paused
 * this call has no effect.
 */
void AbrResume(const ABR_SESSION session);

/**
 * Seek within the asset.  Seek requests outside of the achievable range will
 * be clipped at the boundary points.
 * The @param session indicates the session we're seeking in.
 * The @param seekPosition is interpreted as a millisecond offset.
 * The @param positionMode should be of the ABR_POSITION_* constants to define
 * how the seek position should be interpreted.
 */
void AbrSeek(const ABR_SESSION session, const abr_int64_t seekPosition, const enum ABR_POSITION_TYPE positionMode);

/**
 * Returns the current playback position relative to the position mode.
 * The @param session indicates the session we're querying the position of.
 * The @param positionMode specifies the ABR position the result is relative to.
 */
abr_int64_t AbrGetCurrentPosition(const ABR_SESSION session, const enum ABR_POSITION_TYPE positionMode);

/**
 * Returns the last attained seek position (rather than the requested seek position).
 * The returned result is relative to the ABR_POSITION_TYPE used in the last seek.
 * This function shall block until any pending seek request has completed.
 * The @param session indicates the session we're querying the last seek position of.
 * @param[out] boundaryClipping If not null, the value will be set to indicate
 *                              if the seek request was clipped to an asset boundary.
 */
int AbrGetLastSeekPosition(const ABR_SESSION session, enum ABR_SEEK_BOUNDARY_CLIPPING *const boundaryClipping);

/**
 * Returns the last attained seek position (rather than the requested seek position).
 * The returned result is relative to the ABR_POSITION_TYPE used in the last seek.
 * This function shall block until any pending seek request has completed or timeLimit is reached.
 * @param session indicates the session we're querying the last seek position of.
 * @param[out] boundaryClipping If not null, the value will be set to indicate
 *                              if the seek request was clipped to an asset boundary.
 * @param timeLimit is a timeout after which the function will unblock and return.
 *        If timeout expires, boundaryClipping will be set to ABR_SEEK_TIMEOUT.
 */
int AbrGetLastSeekPositionWithTimeout(const ABR_SESSION session, enum ABR_SEEK_BOUNDARY_CLIPPING *const boundaryClipping, const int timeLimit);

/**
 * Request to provide a list of URI's of Iframe segments. The request can be in
 * the form of a list of segment indices or can be a range request. This is an
 * asynchronous API whose response will be delivered via _handleSegmentUriDetails
 * callback. This API is currently functional only for DASH content and not for
 * HLS content.
 * @param[in] session indicates the session we're querying the last seek position of.
 * @param[in] uriRequestInfo either a range request or a list of segment indices.
 * @return Returns false if either #session or #uriRequestInfo is NULL.
 */
bool AbrGetIFrameDetails(const ABR_SESSION session, ABR_URI_REQUEST_INFO* uriRequestInfo);

/**
 * Signals that the subchannel options list should be refreshed.
 * The @param session The session we're asking for subchannel refresh.
 */
void AbrTriggerSubchannelRefresh(const ABR_SESSION session);

/**
 * Signals that the stream options list should be refreshed.
 * @param session The session we are asking for stream refresh.
 */
void AbrTriggerStreamRefresh(const ABR_SESSION session);

/**
 * DEPRECATED: CALLING HAS NO EFFECT. Previous behaviour documented below
 * Set a new target tune time.
 * @param[in] session the session we wish to alter.
 * @param[in] the new target tune time. Cannot be negative.
 */
void AbrSetTuneTime(const ABR_SESSION session, const int newTuneTime);
/**
 * Signal ABR when to begin elapsed playback counter
 * @param[in] session the session we wish to alter.
 */
void AbrHandleDecoderStart(const ABR_SESSION session);

/**
 * Notify ABR that the decoder clock has underflowed.
 * @param[in] session the associated ABR session.
 */
void AbrHandleDecoderUnderflow(const ABR_SESSION session);

/**
 * Called by the host once a request to asynchronously pre-process a chunk is complete.
 *
 * The following entries in the preProcessingResultInfo structure must be filled in:
 *  1. streamId - required to recognise which ABR_ASYNC_PREPROCESS_CHUNK call this notification completes - always required, even if preprocessing failed!
 *  2. referencePts - the initial value should be returned to ABR, if the preprocessor can extract a PTS value for this content during
 *     localisation then it can replace the passed in value
 *  3. initialisationVector / initialisationVectorOverride - if bulk localisation is used then the new IV after localisation can be passed to ABR
 *     - when the data is delivered it will include this new IV information in the start of chunk callback
 *
 * @param[in] session the associated ABR session.
 * @param[in] result ABR_PREPROCESS_RESULT_SUCCESS indicates pre-processing completed OK, any other value
 *                   indicates some kind of failure.
 * @param[in] preProcessingResultInfo The resultant pre-processing metadata for persistence.
 *                                    The caller is responsible for the lifetime of all members in the struct.
 *                                    The ABR library will copy any data it requires beyond the scope of this function call.
 * @param[in] resultantDataLength The number of bytes from the pre-processing (may be less, cannot be more).
 *                                Can be used to remove padding from the end of the last part of a segent.
 */
void AbrNotifyPreProcessingComplete(const ABR_SESSION session,
                                    const ABR_PREPROCESS_RESULT result,
                                    const ABR_PREPROCESS_INFO *const preProcessingResultInfo,
                                    const unsigned long resultantDataLength);

/// A bitmask of trick mode types
enum ABR_TRICK_MODE_TYPE {
    /** Trick mode not requested. */
    ABR_TRICK_MODE_TYPE_NONE = 0x00,
    /** Trick mode requested is non-realtime smooth playback */
    ABR_TRICK_MODE_TYPE_SMOOTH = 0x01,
    /** Trick mode requested is non-realtime I-frame playback */
    ABR_TRICK_MODE_TYPE_IFRAME = 0x02
};

enum ABR_SET_TRICK_SPEED_RESULT {
    /** The trick mode request was successful */
    ABR_SET_TRICK_SPEED_OK,
    /** The trick mode request parameters are not supported for the current content */
    ABR_SET_TRICK_SPEED_UNSUPPORTED_CONFIGURATION
};

/**
 * Prepare for new trick mode operation.
 * When calling this, current playback should have been stopped.
 *
 * Once streaming ready is called, the application should call AbrStart and
 * trickmode playback will begin.
 * The last displayed PTS will be used to match the most recently displayed frame
 * with the first displayed frame of the playback.
 *
 * Speed and direction are controllable using this call where:
 *       0 is paused
 *     500 is x0.5 forward playback
 *    1000 is x1 forward playback
 *    2000 is x2 forward playback
 *   16000 is x16 forward playback
 *   -1000 is x0.5 backward playback
 *   -2000 is x2 backward playback  etc.
 *
 * To switch playback speed and direction, the application must move back to stopped
 * before playback can begin.
 * Trick-mode output is presented to the application via normal video
 * presentation methods (handle data/handle H264* callbacks).
 *
 * @param session The session to prepare trick mode for
 * @param trickModeType The type of trickmode to do (smooth/i-frame)
 * @param trickModeSpeedDirection The playback speed, as described above
 * @return An enumeration indicating if the trick mode request was successful
 */
enum ABR_SET_TRICK_SPEED_RESULT AbrSetTrickSpeed(const ABR_SESSION session, const enum ABR_TRICK_MODE_TYPE trickModeType, const int trickModeSpeedDirection);

/// An enum for return values from AbrSerialiseSession
enum ABR_SERIALISE_SESSION_RETURNS {
     ABR_SERIALISE_SESSION_SUCCESS  = 0,
     ABR_SERIALISE_SESSION_INSUFFICIENT_SPACE = 1,
     ABR_SERIALISE_SESSION_FAILED = 2,
     ABR_SERIALISE_SESSION_INCORRECT_SESSION_TYPE = 3
};

/// An enum for session types used in AbrSerialiseSession and AbrRestoreSession
enum ABR_SERIALISE_SESSION_TYPE {
     ABR_SERIALISE_SESSION_TYPE_HLS  = 0,
     ABR_SERIALISE_SESSION_TYPE_HSS = 1
};


/**
 * Serialise the current state (observed transfer speeds etc.) of the session to allow it to be restored later.
 * @param[in] session The session to serialise.
 * @param[in] buffer Pointer to the buffer to serialise the session into.
 * @param[in,out] bufferLength Length of the buffer pointed to by buffer. On return it will specify the number of bytes that the library would or did provide.
 * @return ABR_SERIALISE_SESSION_SUCCESS in case of success.
 * @return ABR_SERIALISE_SESSION_INSUFFICIENT_SPACE if the supplied buffer is not large enough to hold the serialised data. In this case bufferLength will indicate the number of bytes required.
 * @return ABR_SERIALISE_SESSION_FAILED in any other failure case (e.g. invalid session or buffer pointer).
*/
enum ABR_SERIALISE_SESSION_RETURNS AbrSerialiseSession(const ABR_SESSION session, char * buffer, int * bufferLength);

/**
 * Restore the state (observed transfer speeds etc.) of a previous session to allow the current session to use that state in making bitrate selections etc.
 * @param[in] session The session to restore the state to.
 * @param[in] buffer Pointer to the buffer to restore the session from.
 * @param[in] bufferLength Length of the buffer pointed to by buffer.
 * @return ABR_SERIALISE_SESSION_SUCCESS in case of success.
 * @return ABR_SERIALISE_SESSION_FAILED in any failure case (e.g. invalid session or buffer pointer).
*/
enum ABR_SERIALISE_SESSION_RETURNS AbrRestoreSession(const ABR_SESSION session, const char * buffer, const int * bufferLength);


/** Set the absolute time bounds that any subsequent seek operations etc. will operate within.
 *
 * Bounds shall be set prior to calling AbrSetSourceURI() and only when the session is stopped.
 * The end point may refer to a time in the future (restart) but the start must be within the review buffer.
 * A magic value shall be defined for "indefinite time" and this value can be passed for the end point to indicate that the end is unbounded.
 * Setting both start and end to this value will clear the bounds.
 * If the bounds are valid when set but the review buffer advances such that part of the bounds are not guaranteed to exist, the client will
 * raise a status notification (as soon as it practically can detect the condition) indicating that the event has expired.
 * Similarly, an attempt to set bounds in advance of the review buffer will fail through the same mechanism but only once the depth of that
 * review buffer is known (this is not the case at the time of calling this function).
 * With bounds set, the client will satisfy existing VOD interactions so that the host believes it is interacting within a typical VOD session
 * (e.g. it shall provide ABR_ASSET_INFO). Existing seek APIs (not using UTC) will operate with respect to the bounds specified.
 * The bounds are cleared by a call to AbrSetSeekBounds() or any call to AbrStop() that requires a subsequent call to AbrSetSourceURI() (e.g. channel change).
 *
 * @param[in] session  The session to set the bounds on.
 * @param[in] start The start time beyond which seeking cannot occur.
 * @param[in] end The end time beyond which seeking cannot occur.
 * @pre The session must be in the stopped state.
 */
void AbrSetSeekBounds(ABR_SESSION session, const abr_uint64_t start, const abr_uint64_t end);


/** Seek to an absolute time.
 *
 * Seek requests will be clipped to the extent of the review buffer or the bounds (if specified).
 * If seek time is set to indefinite value, the seek will not be done.
 * @param[in] session  The session to perform the seek on.
 * @param[in] seekTime The time to seek to, milliseconds since epoch ("1970-01-01T00:00.00:00Z").
 * @sa #AbrSeek
 */
void AbrSeekToDate(ABR_SESSION session, const abr_uint64_t seekTime);


/**
 * Receive asset's information through refreshSubchannels and refreshStreams callbacks
 * @param session The associated ABR session.
 * @param uri specify a filename from which to download.
 * @param seekPosition shall specify the time offset from the start of the asset.
 * @param positionMode should be of the ABR_POSITION_* constants to define.
 * @return 0 for success, 1 for failure.
 */
int AbrQuerySourceUri (const ABR_SESSION session, const char* const uri, const int seekPosition, const enum ABR_POSITION_TYPE positionMode);

/**
 * Notification that one or more chunk tokens have been expired, so that ABR doesn't need to flush them
 * This is needed if PTS values are unavailable, as ABR can't use the _getLastDisplayPts callback to see that a chunk has been displayed
 * @param session The associated ABR session.
 * @param tokens array of token entries, these should have the flushResult set to NotValid
 * @param tokenCount the size of the tokens array
 */
void AbrNotifyFlushChunkTokensExpired(ABR_SESSION session, ABR_CHUNK_TOKEN_ENTRY *tokens, const int tokenCount);

#ifdef __cplusplus
}
#endif

#endif
