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
#ifndef __ABR_LEGACY_H__
#define __ABR_LEGACY_H__

/**
 * This file contains the details of the ABR API C interface.  The API consists
 * of a set of functions to create, destroy and modify an ABR session and a set
 * of callback functions which provide progress, data and error information to
 * the caller.
 */

#ifdef __GNUC__
#include <stdint.h>
typedef uint8_t abr_uint8_t;
typedef uint16_t abr_uint16_t;
typedef uint32_t abr_uint32_t;
typedef uint64_t abr_uint64_t;
#else
typedef unsigned __int8 abr_uint8_t;
typedef unsigned __int16 abr_uint16_t;
typedef unsigned __int32 abr_uint32_t;
typedef unsigned __int64 abr_uint64_t;
#endif

// Defines - must be at global scope for MISRA

/** A constant representing an undefined PTS value. */
#define DEPRECATED_ABR_PTS_90_KHZ_UNDEFINED 0xFFFFFFFFFFFFFFFFULL

/** Used to determine whether bursting should be implemented. */
#define DEPRECATED_ABR_DISABLE_BURST -1

/** return values for preprocessing of a chunk. */
#define DEPRECATED_PREPROCESSING_NO_CALLBACK -2        /** For when no callback is set by the host app. */
#define DEPRECATED_PREPROCESSING_FAILED -1             /** For when there is a callback, but its preprocessing had failed. */
#define DEPRECATED_PREPROCESSING_NOT_DONE 0            /** For when there is a callback, but no preprocessing was done for whatever reason (such as clear content). */
#define DEPRECATED_PREPROCESSING_SUCCESSFUL 1          /** For when there is a callback, and preprocessing has been achieved successfully. */

/** Use the previous bitrate on channel change. */
#define DEPRECATED_ABR_AFTER_CHANGE_TUNE_TIME_USE_PREVIOUS_BITRATE -1
/** Use the lowest bitrate on channel change. */
#define DEPRECATED_ABR_AFTER_CHANGE_TUNE_TIME_USE_LOWEST_BITRATE 0

/** A constant representing a not defined value for UtcInstant**/
#define DEPRECATED_UTC_INSTANT_INDEFINITE 0xFFFFFFFFFFFFFFFFULL

/** Constant for ABR_SUBCHANNEL_DETAIL to ignore the subchannel */
#define DEPRECATED_IGNORE_SUBCHANNEL 0
/** Constant for ABR_SUBCHANNEL_DETAIL to use the subchannel */
#define DEPRECATED_USE_SUBCHANNEL 1

/** Value used to signal the pre-processing was successful */
#define DEPRECATED_ABR_PREPROCESS_RESULT_SUCCESS 0
#define DEPRECATED_ABR_PREPROCESS_RESULT_PENDING -1
#define DEPRECATED_ABR_PREPROCESS_RESULT_FAILED 1

/** Length of a URL in the ABR_SEGMENT_INFO buffer */
#define DEPRECATED_ABR_SEGMENT_INFO_URL_BUFFER_SIZE 2048

/** Constant for ABR_STREAM_DETAIL to ignore the stream */
#define DEPRECATED_IGNORE_STREAM 0
/** Constant for ABR_STREAM_DETAIL to use the stream */
#define DEPRECATED_USE_STREAM 1

/** Extract the NAL type from the first byte of the NAL */
#define DEPRECATED_ABR_GET_NAL_TYPE(nalTypeByte) ((nalTypeByte) & 0x1F)

/** Logging levels */
#define DEPRECATED_ABR_LOG_ERROR 0
#define DEPRECATED_ABR_LOG_WARNING 1
#define DEPRECATED_ABR_LOG_MILESTONE 2
#define DEPRECATED_ABR_LOG_MESSAGE 3
#define DEPRECATED_ABR_LOG_TRACE 4

/** A constant for the live position in relation to the asset end point. */
#define DEPRECATED_ABR_SEEK_LIVE 0

/** AbrStop values */

/** Default behaviour, just stop delivery out of the library */
#define DEPRECATED_ABR_STOP_DELIVERY 0
/** Stop delivery from the library and all network communication */
#define DEPRECATED_ABR_STOP_RECEIPT 1
/** Discard contents of delivery buffer */
#define DEPRECATED_ABR_STOP_DISCARD_BUFFERED 2
/** Discard pointer file and other metadata (requires channel change to resume) */
#define DEPRECATED_ABR_STOP_DISCARD_METADATA 4
/** Use callback function to notify stop has completed rather than blocking */
#define DEPRECATED_ABR_STOP_ASYNCHRONOUS 8

/** Come to a full stop but keep metadata to allow a seek to resume */
#define DEPRECATED_ABR_STOP_MOSTLY (DEPRECATED_ABR_STOP_RECEIPT | DEPRECATED_ABR_STOP_DISCARD_BUFFERED)
/** Come to a full stop, discarding everything */
#define DEPRECATED_ABR_STOP_FULLY (DEPRECATED_ABR_STOP_RECEIPT | DEPRECATED_ABR_STOP_DISCARD_BUFFERED | DEPRECATED_ABR_STOP_DISCARD_METADATA)

/// Bit set to indicate that the ABR library must parse the PSI (in MPEG-2 TS content) when reporting available media
#define DEPRECATED_ABR_METADATA_PARSE_PSI 1
/// Bit set to indicate that the ID3 Header will be stripped
#define DEPRECATED_ABR_METADATA_PARSE_ID3_HEADER_STRIPPED 2

#ifdef __cplusplus
extern "C" {
#endif

/** An opaque pointer which will hold details of an ABR session. */
typedef void* DEPRECATED_ABR_SESSION;

/** An opaque pointer which the user may populate with custom data for a session. */
typedef void* DEPRECATED_ABR_USER_DATA;

typedef abr_uint64_t DEPRECATED_ABR_PTS_90_KHZ;

enum DEPRECATED_ABR_STATUS {
    DEPRECATED_ABR_STATUS_NOT_A_PROBLEM = -1,
    DEPRECATED_ABR_STATUS_BANDWIDTH_TOO_LOW,
    DEPRECATED_ABR_STATUS_BANDWIDTH_OK,
    DEPRECATED_ABR_STATUS_POINTER_DOWNLOAD_TIMEOUT,
    DEPRECATED_ABR_STATUS_POINTER_DOWNLOAD_NO_CONNECTION,
    DEPRECATED_ABR_STATUS_POINTER_NOT_FOUND,
    DEPRECATED_ABR_STATUS_MALFORMED_URI,
    DEPRECATED_ABR_STATUS_BUFFER_IS_EMPTY,
    DEPRECATED_ABR_STATUS_BUFFER_HAS_DATA,
    DEPRECATED_ABR_STATUS_NO_SUITABLE_BITRATES_AVAILABLE,
    DEPRECATED_ABR_STATUS_CONTENT_NOT_DECRYPTED,
    DEPRECATED_ABR_STATUS_BANDWIDTH_STARVATION,
    DEPRECATED_ABR_STATUS_POINTER_FILE_CORRUPT,
    DEPRECATED_ABR_STATUS_DOWNLOAD_COMPLETE,
    DEPRECATED_ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_MANIFEST,
    DEPRECATED_ABR_STATUS_DOWNLOAD_MANIFEST_FILE_CORRUPT,
    DEPRECATED_ABR_STATUS_DOWNLOAD_UNABLE_TO_PERSIST_SEGMENT,
    DEPRECATED_ABR_STATUS_OBJECT_NOT_AVAILABLE,
    DEPRECATED_ABR_STATUS_DOWNLOAD_NETWORK_UNAVAILABLE,
    DEPRECATED_ABR_STATUS_PTR_PROXY_AUTHENTICATION_FAILED,
    DEPRECATED_ABR_STATUS_PTR_SERVER_AUTHENTICATION_FAILED,
    DEPRECATED_ABR_STATUS_OBJECT_PROXY_AUTHENTICATION_FAILED,
    DEPRECATED_ABR_STATUS_OBJECT_SERVER_AUTHENTICATION_FAILED,
    DEPRECATED_ABR_STATUS_DOWNLOAD_OBJECT_TIMEOUT,
    DEPRECATED_ABR_STATUS_EVENT_EXPIRED,
    DEPRECATED_ABR_STATUS_UNSUPPORTED_SEEK_OPERATION,
    DEPRECATED_ABR_STATUS_DOWNLOAD_FAILED_INSUFFICENT_MEMORY,
    DEPRECATED_ABR_STATUS_DOWNLOAD_BLOCKED_TOO_MUCH_DATA,
#ifdef HOME_NETWORK_MS_SMOOTH_STREAMING
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_HEARTBEAT,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_TUNING,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_PLAYING,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_PAUSED,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_MEDIA_ENDED,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_DETUNED,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_TUNER_CLOSED,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_STREAMING,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_RENDERING,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_UNDERRUN,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_REBUFFER,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_START_END_TIME,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_DRM_STATE_CHANGED,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_BITRATE_CHANGED,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_DECODER_ERROR,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_CHUNK_CONNECT_HTTP_INVALID,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_NEXT_CHUNK_HTTP_INVALID,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_CHUNK_HDR_HTTP_INVALID,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_CHUNK_HDR_ERROR,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_AT_WINDOW_EDGE,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_END_OF_LIVE,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_OUTSIDE_WINDOW_EDGE,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_SEGMENT_MANIFEST_ERROR,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_DRM_INIT_ERROR,

    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_UNKNOWN,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_TUNER_ALLOCATION_FAILURE,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_TUNER_SHARED_RECEIVERS,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_MANIFEST_PARSE_FAILED,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_MANIFEST_VERSION_UNSUPPORTED,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_MANIFEST_INVALID,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_MANIFEST_HTTP_INVALID_RESULT,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_ALREADY_CLOSED,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_READ_ERROR,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_OPEN_FAILED,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_CONNECT_FAILED,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_SEND_FAILED,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_SOCKET_RECV_FAILED,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_PARSE_RESPONSE_FAILED,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_INVALID_RESULT,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_TOO_MANY_REDIRECT,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_REDIRECT_FAILED,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_REDIRECT_NOT_ALLOWED,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_HTTP_CREATE_FAILED,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_CHUNK_CONNECT_HTTP_INVALID_RESULT,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_CHUNK_NEXT_HTTP_INVALID_RESULT,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_CHUNK_HDR_PARSE_FAILED,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_CHUNK_INVALID_DATA,
    DEPRECATED_ABR_STATUS_SMOOTHSTREAM_STATE_ERROR_DRM_INIT_FAILED
#endif
};

// An enumeration of the type of sessions.
enum DEPRECATED_ABR_SESSION_TYPE {
    // Normal playback session, downloads are paced to the client.
    DEPRECATED_ABR_SESSION_TYPE_PLAYBACK,
    // Download session, downloads are delivered to the client via TS.
    DEPRECATED_ABR_SESSION_TYPE_DOWNLOAD,
};

/// An enumeration of the delivery modes.
enum DEPRECATED_ABR_DELIVERY_MODE {
    // ABR will discard data for live assets, or wait for start calls in vod.
    DEPRECATED_ABR_DELIVERY_MODE_NOT_DELIVERING,
    // Delivery is paused, waiting for resume or stop call.
    DEPRECATED_ABR_DELIVERY_MODE_PAUSED,
    // Delivery is running.
    DEPRECATED_ABR_DELIVERY_MODE_DELIVERING
};

/// An enum for return values from AbrPersistFullManifest
enum DEPRECATED_ABR_PERSIST_FULL_MANIFEST_RETURNS {
    DEPRECATED_ABR_PERSIST_FULL_MANIFEST_FAILED = 0,
    DEPRECATED_ABR_PERSIST_FULL_MANIFEST_SUCCESS = 1
};

/// An enum for return values from AbrPersistFullSegment
enum DEPRECATED_ABR_PERSIST_FULL_SEGMENT_RETURNS {
    DEPRECATED_ABR_PERSIST_FULL_SEGMENT_FAILED = 0,
    DEPRECATED_ABR_PERSIST_FULL_SEGMENT_SUCCESS = 1
};

/// An enum for return values from AbrHandleProximityChange
enum DEPRECATED_ABR_HANDLE_PROXIMITY_CHANGE_RETURNS {
    DEPRECATED_ABR_HANDLE_PROXIMITY_CHANGE_STOP_PLAYBACK = 0,
    DEPRECATED_ABR_HANDLE_PROXIMITY_CHANGE_CONTINUE_PLAYBACK = 1
};

// An enumeration of the type of ABR protocol.
enum DEPRECATED_ABR_PROTOCOL_TYPE {
    DEPRECATED_ABR_PROTOCOL_TYPE_NDS,
    DEPRECATED_ABR_PROTOCOL_TYPE_MS_SMOOTH_STREAMING,
    DEPRECATED_ABR_PROTOCOL_TYPE_ISOBMFF_FILE,
};

enum DEPRECATED_ABR_ASSET_TYPE {
    /** The asset type is a live asset. */
    DEPRECATED_ABR_ASSET_TYPE_LIVE,
    /** The asset type is a VOD asset. */
    DEPRECATED_ABR_ASSET_TYPE_VOD,
    /** The asset has a fixed start point, but the duration is growing. */
    DEPRECATED_ABR_ASSET_TYPE_GROWING_VOD
};

/**
 * A structure containing information about the asset being delivered.
 */
typedef struct _DEPRECATED_ABR_ASSET_INFO {
    enum DEPRECATED_ABR_ASSET_TYPE _assetType;
    unsigned int _assetDurationMs;
    unsigned int _trickModeAvailable;
} DEPRECATED_ABR_ASSET_INFO;

typedef struct _DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY {
    char            *p_buff;
    unsigned long   buff_length;
    char            *p_buff_aux;
    unsigned long   buff_aux_length;
    void            *user_data;
}DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY;

/**
 * A structure containing information about a single asset chunk.
 */
typedef struct _DEPRECATED_ABR_CHUNK_DATA {
    unsigned int _chunkId;
    unsigned int _chunkDurationMs;
} DEPRECATED_ABR_CHUNK_DATA;

/**
* A structure containing information relating to a subchannel.
*/
typedef struct _DEPRECATED_ABR_SUBCHANNEL_DETAIL {
    int _canBeSelected;
    unsigned long _bitrate;     ///< in kilobits per second
    int _horizontalRes;
    int _verticalRes;
    const char *_name;          ///< Will be NULL if not set
} DEPRECATED_ABR_SUBCHANNEL_DETAIL;


/// An bitmask to indicate which part of an encrypted segment a sub-segment represents
typedef enum _DEPRECATED_ABR_ENCRYPTION_FLAGS {
    DEPRECATED_ABR_CLEAR_FLAGS_ENCRYPTED_SECTION = 0x00,
    DEPRECATED_ABR_FIRST_ENCRYPTED_SECTION = 0x01,     ///< This is part of a bitmask: when set, the data provided is the start of the segment.
    DEPRECATED_ABR_MIDDLE_ENCRYPTED_SECTION = 0x02,    ///< This is part of a bitmask: when set, the data provided is the middle of the segment.
    DEPRECATED_ABR_LAST_ENCRYPTED_SECTION = 0x04       ///< This is part of a bitmask: when set, the data provided is the end of the segment and may include padding (depending on encryption type).
} DEPRECATED_ABR_ENCRYPTION_FLAGS;

/** Type used to convey pre-processing failure information */
typedef int DEPRECATED_ABR_PREPROCESS_RESULT;

/**
 *A structure containing the initialisation vector, polarity & chunk flags
 */
typedef struct _DEPRECATED_ABR_PREPROCESS_INFO {
    /// odd = 1
    char ecmPolarity;
    /// the IV as found in the E2E metadata
    const unsigned char* initialisationVector;
    /// Length of the IV
    int initialisationVectorLength;
    /// _ABR_ENCRYPTION_FLAGS bitmask
    int sectionInfoFlag;
    /// If pre-processing hides the PTS, the host should populate this field with the first PTS in the segment, or ABR_PTS_90_KHZ_UNDEFINED if not available
    DEPRECATED_ABR_PTS_90_KHZ referencePts;
    /// The media stream ID
    int streamId;
    /// The key Id used to encrypt the content
    unsigned char* keyId;
    /// The key Id length in bytes
    int keyIdLength;
} DEPRECATED_ABR_PREPROCESS_INFO;


/**
 * A Struct containing the URI to an active stream
 */
typedef struct _DEPRECATED_ABR_FEEDBACK_URI {
     /** The unique id of the data stream that the uri points to as supplied in the ABR_STREAM_DETAIL structure.
       * This id will be zero for transport stream encapsulated data */
    abr_uint16_t streamID; 
    const char *uri; ///<The URI string - this must be copied before the callback returns
    struct _ABR_FEEDBACK_URI *nextUriSource; ///<The next URI source in the list of currently selected streams (NULL if end of list)
} DEPRECATED_ABR_FEEDBACK_URI;

/**
 * A structure containing information about a segment retrieved from a remote server.
 * For alternative audio streams or bulk localised content the _info structure is the only section likely to be valid.
 * _firstPTS should be the same as _info.referencePts
 */
typedef struct _DEPRECATED_ABR_CHUNK_INFO {
    unsigned char *_pat;        ///< Pointer to start of PAT packet found in video stream, or NULL if not found or Alternative audio stream
    unsigned long _patLength;   ///< Length of available data from pointer _pat
    unsigned char *_pmt;        ///< Pointer to start of PMT packet found in video stream, or NULL if not found or Alternative audio stream
    unsigned long _pmtLength;   ///< Length of available data from pointer _pmt
    unsigned char **_ecms;      ///< Pointer to array of pointers to ECM packets found in video stream, or NULL if not found or Alternative audio stream
    unsigned long *_ecmLengths; ///< Array of lengths for corresponding _ecms[] entries, or NULL
    unsigned long _ecmCount;    ///< Number of ECM packets in _ecms array
    char _psiChangedFlag;       ///< Flag set to 1 if PAT or PMT has changed, 0 if both PAT and PMT are unchanged
    DEPRECATED_ABR_PTS_90_KHZ _firstPTS;   ///< PTS of first video packet found in the video stream, if _info.referencePts is set to a valid value then use that
    /**
     * Given the most recently attained seek position before this chunk and the segment durations seen since:
     * - For VOD, if the last seek request was relative to the start point (ABR_POSITION_START_POINT) this is the chunk position from start.
     * - For live or other positioning modes this is an incrementing value
     */
    unsigned long _msFromStart;
    DEPRECATED_ABR_PREPROCESS_INFO _info;  ///< Info needed to process this chunk downstream, values can be passed from chunk preprocessing callback 
} DEPRECATED_ABR_CHUNK_INFO;

/**
 * A Struct containing the feedback values required.
 */
typedef struct _DEPRECATED_ABR_FEEDBACK_DETAIL {
    unsigned long _bufferLevelBytes;                ///< Buffer level in bytes.
    unsigned long _bufferDuration;                  ///< Buffer duration in milliseconds.
    unsigned long _bufferFullnessPercentage;        /// <How full the circular ABR buffer is as a percentage
    unsigned long _observedBitrate;                 ///< Currently observed bitrate, subject to averaging.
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
    /** Pointer to the list of active URIs (this may include subtitles, alternative audio streams etc)
      * The first entry shall always be the URI of the active subchannel but the order of the others is not guaranteed.
      * This entry may be NULL whilst the client is tuning / positioning */
    DEPRECATED_ABR_FEEDBACK_URI *_activePlaylistUriList;
}DEPRECATED_ABR_FEEDBACK_DETAIL;


/**
 * An enumeration of actions the application can tell the ABR library to
 * perform upon failure to retrieve indexing information.
 */
enum DEPRECATED_RETRIEVAL_ERROR_ACTION {
  /** Don't retry the download, stop receive and wait for further action (seek/asset change). */
  DEPRECATED_ABR_DONT_RETRY,
  /** Retry the download after a interval. */
  DEPRECATED_ABR_RETRY
};

/**
 * A typedef to indicate to the client a segment type for local storage
 */
typedef enum _DEPRECATED_ABR_PERSIST_SEGMENT_TYPE {
    DEPRECATED_ABR_PERSIST_SEGMENT_COMPLETE,
    DEPRECATED_ABR_PERSIST_SEGMENT_MULTIPART_FIRST,
    DEPRECATED_ABR_PERSIST_SEGMENT_MULTIPART,
    DEPRECATED_ABR_PERSIST_SEGMENT_MULTIPART_LAST
} DEPRECATED_ABR_PERSIST_SEGMENT_TYPE;



/* enum used to control the ABR media selection */
typedef enum _DEPRECATED_ABR_MEDIA_SELECTION_FLAGS {
    DEPRECATED_ABR_MEDIA_SELECTION_DEFAULT = 0x1, /* Bit set when media is the default selection */
    DEPRECATED_ABR_MEDIA_SELECTION_AUTOSELECT = 0x2,/* Bit set when media can be selected without user intervention.*/
    DEPRECATED_ABR_MEDIA_SELECTION_FORCE = 0x4 /* Bit set when media must be selected to complete presentation.*/

}  DEPRECATED_ABR_MEDIA_SELECTION_FLAGS;
/**
 * A structure containing segment information passed between
 * the library and the host application during download
 */
typedef struct _DEPRECATED_ABR_SEGMENT_INFO {
    /// Buffer that contains the URL to the segment
    char _segmentURL[DEPRECATED_ABR_SEGMENT_INFO_URL_BUFFER_SIZE];
    /// An integer representing the sequence number ofthis segment in the MPD
    unsigned int _segmentIndex;
    /// The type of the segment to be persisted
    DEPRECATED_ABR_PERSIST_SEGMENT_TYPE _segmentType;
}DEPRECATED_ABR_SEGMENT_INFO;

/**
 * A structure containing download progress information
 * the library and the host application during download
 */
typedef struct _DEPRECATED_ABR_DOWNLOAD_PROGRESS {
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
} DEPRECATED_ABR_DOWNLOAD_PROGRESS;

/**
 * A download callback to indicate that a change has been made to the local DASH MPD  
 * and that the host app should replace it's local copy with this one
 * @param session  The associated ABR session.
 * @param data string representation of the DASH MPD document
 * @param dataLength the length of data
 * @param manifestUrl The original URL of the manifest
 * @return a value indicating success
 */
typedef enum DEPRECATED_ABR_PERSIST_FULL_MANIFEST_RETURNS (*DEPRECATED_ABR_PERSIST_FULL_MANIFEST)(DEPRECATED_ABR_SESSION session, 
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
typedef int (*DEPRECATED_ABR_CHECK_URL_PROXIMITY)(DEPRECATED_ABR_SESSION session, const char *url, int *localThreshold);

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
typedef enum DEPRECATED_ABR_PERSIST_FULL_SEGMENT_RETURNS (*DEPRECATED_ABR_PERSIST_FULL_SEGMENT)(DEPRECATED_ABR_SESSION session, const unsigned char *data, const unsigned long dataLength, const DEPRECATED_ABR_CHUNK_INFO *chunkInfo, DEPRECATED_ABR_SEGMENT_INFO *segmentInfo, DEPRECATED_ABR_DOWNLOAD_PROGRESS *downloadProgress);

/**
 * Download callback to notify the host app when the segment proximity has changed
 * @param[in] session handle to the current abr session
 * @param[in] oldProximity The previous proximity value
 * @param[in] newProximity The current proximity value
 * @return A value indicating whether playback should continue (non zero for continue)
 */ 
typedef enum DEPRECATED_ABR_HANDLE_PROXIMITY_CHANGE_RETURNS (*DEPRECATED_ABR_HANDLE_PROXIMITY_CHANGE)(DEPRECATED_ABR_SESSION session, const int oldProximity, const int newProximity);

/**
* Enumeration of stream types
*/
typedef enum _DEPRECATED_ABR_STREAM_TYPE{
    DEPRECATED_ABR_STREAM_AUDIO = 0,
    DEPRECATED_ABR_STREAM_VIDEO = 1,
    DEPRECATED_ABR_STREAM_SUBTITLE = 2
} DEPRECATED_ABR_STREAM_TYPE;

/**
* A structure containing information relating to an audio/video Transport Stream.
*/
/**
*
* For SSPK Projects the following Video/Audio values are used
* (from MS Smooth Streaming Client Porting Kit documentation - also includes
*  some SSPK CodecPrivateData info. See MS SSPK document for more detail).
*
* Video FourCC values
*   Value           Description
*   H264            H264
*                   CodecPrivateData contains a hex-coded string representation
*                   of the following byte sequence, specified in ABNF format
*                   1. %x00 %x00 %x00 %x01 SPSField %x00 %x00 %x00 %x01 SPSField
*                   2. SPSField contains the Sequence Parameter Set (SPS).
*                   3. PPSField contains the Slice Parameter Set (PPS).
*
*   WVC1            MS VC1 implementation.
*                   CodecPrivateData contains a hex-coded string representation
*                   of a VIDEOINFOHEADER structure.
*   AACL            AAC-Low Resolution
*                   CodecPrivateData is empty
*   WMAP            MS WMAP
*                   If the AudioTag field equals 65534
*                    - CodecPrivateData contains a WAVEFORMATEX structure
*                    - otherwise, CodecPrivateData is empty.
*
* Audio Tag codes
*   Value           Description
*   0x0001          PCM
*   0x0055          MP3
*   0x00FF          AAC-Low Resolution
*   0x0161          MS WMA, v7/8/9 Standard and v9.x/10 Professional
*   0xFFFE          Vendor Extensible format.
*                   If specified, the CodecPrivateData field should contains a
*                   hex-encoded version of the WAVE_FORMAT_EXTENSIBLE structure [WFEX]
*
**/
typedef struct _DEPRECATED_ABR_STREAM_DETAIL{
    int _isSelected;            // Flag indicating whether the stream is selected.
    abr_uint16_t _id;           // Unique identifier of the stream.
    DEPRECATED_ABR_STREAM_TYPE _type;
    abr_uint32_t _audioCodec;   // Contains audio tag value for audio stream types. 0 otherwise.
    char _videoCodec[4];        // Contains FourCC value for video stream types (not NULL terminated). NULL otherwise.
    char _lang[4] ;             // language of the stream in ISO 639-3 format, null terminated. If too small, byte 0 will be null terminated and _extendedLang will be used.

    int _selectionProperties;   ///A bitmask representing the selection properties as advertised in the ABR metadata, should used ABR_MEDIA_SELECTION_FLAGS (@see abr_selection_bits).

    const char *_parentGroup;   ///An identifier indicating to which group the media belongs. Typically, only one type from each group should ever be selected but this is the responsibility of the host to enforce. This member shall be NULL if no group is specified.
    const char *_friendlyName;	//The friendly name of the media type (NULL if not specified in playlists)
    const char *_extendedLang;  // Pointer to a string containg the language name if it cannot fit into _lang (more than 3 chars).
    const char *_fullCodecName; // Pointer to a sting containing the full codec name that can be found in the media playlist.
} DEPRECATED_ABR_STREAM_DETAIL;

/**
 * A callback made when an asset content download is about to start.  This
 * callback provides details about the asset, such as the asset type and duration.
 * @param session The associated ABR session.
 * @param assetInfo ABR_ASSET_INFO structure containing details of this asset.
 */
typedef void (*DEPRECATED_ABR_START_OF_ASSET_DOWNLOAD)(DEPRECATED_ABR_SESSION session, const DEPRECATED_ABR_ASSET_INFO *assetInfo);

/**
 * A callback made when an asset download has completed.
 * @param session The associated ABR session.
 */
typedef void (*DEPRECATED_ABR_END_OF_ASSET_DOWNLOAD)(DEPRECATED_ABR_SESSION session);

/**
 * A callback indicating that content is ready to be delivered to the client.
 * @param session The associated ABR session.
 */
typedef void (*DEPRECATED_ABR_START_OF_CONTENT)(DEPRECATED_ABR_SESSION session);

/**
 * A callback indicating that content has completed delivery to the client.
 * @param session The associated ABR session.
 */
typedef void (*DEPRECATED_ABR_END_OF_CONTENT)(DEPRECATED_ABR_SESSION session);

/**
 * A callback indicating the start of a chunk. The chunk content delivery will
 * typically follow this callback.
 * @param session The associated ABR session.
 * @param chunkInfo Information about the chunk that will be delivered next.
 */
typedef void (*DEPRECATED_ABR_START_OF_CHUNK)(DEPRECATED_ABR_SESSION session, const DEPRECATED_ABR_CHUNK_INFO *const chunkInfo);

/**
 * A callback indicating the end of a chunk has completed delivery.
 * @param session The associated ABR session.
 */
typedef void (*DEPRECATED_ABR_END_OF_CHUNK)(DEPRECATED_ABR_SESSION session);

/**
 * A callback delivering the chunk data.
 * @param session The associated ABR session.
 * @param data A buffer containing the data being delivered.
 * @param dataLength The number of bytes in the buffer 'data'.
 */
typedef void (*DEPRECATED_ABR_HANDLE_DATA)(DEPRECATED_ABR_SESSION session, const char* const data, const unsigned long dataLength);

enum DEPRECATED_ABR_RENDER_TYPE {
    /** Step the decoder. */
    DEPRECATED_ABR_RENDER_TYPE_STEP,
    /** Set the decoder to playback mode. */
    DEPRECATED_ABR_RENDER_TYPE_PLAY,
    /** Stop the decoder. */
    DEPRECATED_ABR_RENDER_TYPE_STOP
};

/**
 * Provide a callback to control data rendering.
 *
 * This callback will be made for a DEPRECATED_ABR_PROTOCOL_TYPE_MS_SMOOTH_STREAMING
 * session to indicate when the SSPK signals a change to the decoder state.
 * This callback will also be made in trick mode playback and will be used to
 * indicate to the client when the decoder should be stepped in order to
 * display the next I-frame for the selected trick mode speed.
 * - The client will step the decoder once in response to the ABR_RENDER_DATA callback.
 * - The callback shall return once the frame has been rendered.
 *
 * @param[in] session The session for which the decoder should be stepped.
*/
typedef void (*DEPRECATED_ABR_RENDER_DATA)(DEPRECATED_ABR_SESSION session, const enum DEPRECATED_ABR_RENDER_TYPE renderType);

/**
 * A callback to handle log messages from the library.
 * Callback can be called from multiple threads, must be thread-safe.
 * @param session The associated ABR session.
 * @param file The file raising the log message.
 * @param line The line number the log message was raised on.
 * @param logLevel The log level (one of the ABR_LOG_* log level macros).
 * @param logEntry Log text.
 */
typedef void (*DEPRECATED_ABR_LOGGER)(const char *file, const int line, const int logLevel, const char *logEntry);

/**
 * A callback indicating an ABR session has changed state.
 * @param session The associated ABR session.
 * @param statusCode The status code being raised (one of DEPRECATED_ABR_STATUS_* macros).
 */
typedef void (*DEPRECATED_ABR_STATUS_CATCHER)(DEPRECATED_ABR_SESSION session, const enum DEPRECATED_ABR_STATUS statusCode);
/**
 * An application may implement this function to be informed of the current ABR
 * statistics.  When implemented, the callback will be made periodically per
 * session.
 * @param session The associated ABR session.
 * @param feedback contains all stream statistics - URI strings must be copied before returning from this callback
 */
typedef void (*DEPRECATED_ABR_EXPOSE_STATS)(DEPRECATED_ABR_SESSION session, const DEPRECATED_ABR_FEEDBACK_DETAIL  *const feedback);

/**
 * Signals that data is ready.
 * @param session The associated ABR session.
 * @param chunkInfo Information about the first chunk in the stream being delivered.
 * @param followingFlush Flag to indicate if the streaming ready follows a flush (channel change/seek).
 */
typedef void (*DEPRECATED_ABR_STREAMING_READY)(DEPRECATED_ABR_SESSION, const DEPRECATED_ABR_CHUNK_INFO * const chunkInfo, const int followingFlush, const int followingEcmPsiChange);

/**
 * Signals an upcoming ECM change.
 * @param session The associated ABR session.
 * @param chunkInfo Information about the first chunk in the stream being delivered.
 * @param followingFlush Indicates if the streaming ready follows a flush (channel change/seek).
 */
typedef void (*DEPRECATED_ABR_DELAY_START)(DEPRECATED_ABR_SESSION,  const DEPRECATED_ABR_CHUNK_INFO * const chunkInfo);

/**
 * Signals that the playback point is approaching the expiration point in the
 * review buffer.
 * @param session The associated ABR session.
 * @param expiringInMs The number of milliseconds left in the review buffer.
 */
typedef void (*DEPRECATED_ABR_REVIEW_BUFFER_EXPIRING)(DEPRECATED_ABR_SESSION, const unsigned long expiringInMs);

/**
 * Signals that streaming ready notification has not yet been raised because
 * chunk loss has occurred at the beginning of a tune or immediately after a
 * seek.
 * @param session The associated ABR session.
 */
typedef void (*DEPRECATED_ABR_INITIAL_CONTENT_UNAVAILABLE)(DEPRECATED_ABR_SESSION);

/**
 * Signals to the application that a request to change the delivery mode has
 * taken effect.
 * @param session The associated ABR session.
 * @param oldDeliveryMode The previous delivery mode.
 * @param newDeliveryMode The new delivery mode.
 */
typedef void (*DEPRECATED_ABR_DELIVERY_MODE_CHANGE_COMPLETE_NOTIFICATION)(DEPRECATED_ABR_SESSION, const enum DEPRECATED_ABR_DELIVERY_MODE oldDeliveryMode, const enum DEPRECATED_ABR_DELIVERY_MODE newDeliveryMode);

/**
 * Signals to the application that a flush op has completed
 * @param session The associated ABR session.
 */
typedef void (*DEPRECATED_ABR_FLUSH_COMPLETE_NOTIFICATION)(DEPRECATED_ABR_SESSION);

/**
 * the callback to filter the subchannels. Filtering criteria is held in the host app.
 * @param session The associated ABR session.
 * @param subchannels An array of  subchannel detail structures.
 * @param noOfSubchans The number of subchannel detail structures in the array.
 * @param chunkDurationMs The approximate duration of a chunk.
 */
typedef void (*DEPRECATED_ABR_REFRESH_SUBCHANNELS)(DEPRECATED_ABR_SESSION, DEPRECATED_ABR_SUBCHANNEL_DETAIL *subchannels, const int noOfSubchans, const unsigned long chunkDurationMs);

/**
 * Get the PTS of the last displayed video frame.
 * @param session The associated ABR session.
 * @return The PTS value of the last displayed video frame.
 */
typedef DEPRECATED_ABR_PTS_90_KHZ (*DEPRECATED_ABR_LAST_DISPLAYED_VIDEO_PTS)(DEPRECATED_ABR_SESSION);

/**
 * If the indexing information assocated with a chunk download has a decryption key change associated with it,
 * then ABR will raise a callback to notify the application that it must retrieve the URI before
 * decrypting the next decryption operation.
 *
 * @param uri The URI of the decryption key.
 */
typedef void (*DEPRECATED_ABR_HANDLE_KEY_URI_CHANGE)(DEPRECATED_ABR_SESSION, const char *const uri);

/**
 * Process the contents of the chunk once it is completely downloaded and ready for internal processing.
 * @param session The associated ABR session.
 * @param chunk The current chunk that may required pre-processessing.
 * @param preProcessInfo A structure containing all the required information to allow the host app to do the required pre-processing.
 * Note: The ABR_PREPROCESS_INFO structure will equal NULL if there is no plaintext fragment.
 */
typedef int (*DEPRECATED_ABR_PREPROCESS_CHUNK)(DEPRECATED_ABR_SESSION,
                                    DEPRECATED_ABR_CIRCULAR_BUFFER_ENTRY *const chunk,
                                    const DEPRECATED_ABR_PREPROCESS_INFO *const preProcessInfo);

/**
 * Asynchronously process a smaller section of a chunk.
 *
 * For the start of every chunk ABR_FIRST_ENCRYPTED_SECTION shall be
 * set within preProcessInfo->sectionInfoFlag. In this scenario, the IV specified shall be the one found in the incoming stream / metadata.
 * In the case that the host is decrypting, the contents of the structure shall remain unchanged.
 *
 * For the last call for the chunk (i.e. where the cipher chain ends), ABR_LAST_ENCRYPTED_SECTION shall be set within preProcessInfo->sectionInfoFlag
 * and the host will be required to remove any padding used in the stream by updating the dataLength parameter.
 *
 * Apart from the first section, ABR will populate preProcessInfo->initialisationVector with the previous encrypted bytes (of size equal to
 * preProcessInfo->initialisationVectorLength) and use the same ecmPolarity. Where the library provides non-contiguous data, it shall be responsible
 * for providing the correct encrypted bytes as part of the IV.
 *
 * Whilst source, intermediate and destination buffers can be independently set, they may all be the same in the case of in-place processing.
 *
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
typedef int (*DEPRECATED_ABR_ASYNC_PREPROCESS_CHUNK)(DEPRECATED_ABR_SESSION,
                                          const DEPRECATED_ABR_PREPROCESS_INFO *const preProcessInfo,
                                          const unsigned char *const sourceData,
                                          unsigned char *const intermediateBuffer,
                                          unsigned char *const destinationBuffer,
                                          const unsigned long dataLength,
                                          DEPRECATED_ABR_PREPROCESS_RESULT *const result);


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
typedef void (*DEPRECATED_ABR_REFRESH_STREAMS)(DEPRECATED_ABR_SESSION, DEPRECATED_ABR_STREAM_DETAIL *streams, const int noOfStreams);


/**
 * Receive notification of an error retrieving the pointer file and indicate
 * the action the ABR library should take in response.
 * @param session  The associated ABR session.
 * @param abrStatus A status code indicating the error that has occurred.
 * @return The action that ABR should take in response to the error.
 */
typedef enum DEPRECATED_RETRIEVAL_ERROR_ACTION (*DEPRECATED_ABR_RETRIEVAL_ERROR)(DEPRECATED_ABR_SESSION session, const enum DEPRECATED_ABR_STATUS abrStatus);

/**
 * Portion of TS packet payload.
 */
typedef struct _DEPRECATED_ABR_TS_PACKET_PAYLOAD_PORTION {
    const unsigned char *_data; /** <address of start of data */
    unsigned long _dataLength; /** <amount of data in portion */
} DEPRECATED_ABR_TS_PACKET_PAYLOAD_PORTION;

typedef struct _DEPRECATED_ABR_PES {
    DEPRECATED_ABR_PTS_90_KHZ _pts; /** <Display time of the associated ES */
    const DEPRECATED_ABR_TS_PACKET_PAYLOAD_PORTION *_data; /** <Portions of TS that constitute the PES */
    unsigned long _dataCount; /** <Number of portions */
    abr_uint16_t _id; /** <Identifier of stream that data relates to. */
} DEPRECATED_ABR_PES;

/**
 * Provide a callback on every complete PES encapsulated access unit.
 */
typedef void (*DEPRECATED_ABR_HANDLE_PES)(DEPRECATED_ABR_SESSION, const DEPRECATED_ABR_PES *const pes);

/** @{ Demultiplexing options */

/**
 * Provide a callback to handle a tick from the ABR library.
 */
typedef void (*DEPRECATED_ABR_HANDLE_DEMUX_TICK)(DEPRECATED_ABR_SESSION, const DEPRECATED_ABR_PTS_90_KHZ tick);

/**
 * NAL
 * The portions of the TS making up the NAL begin with the byte immediately following the
 * four bytes of the startcode / type.
 */
typedef struct DEPRECATED_ABR_H264_NAL_ {
    unsigned char _nalTypeByte; /** <The first byte of the NAL */
    const DEPRECATED_ABR_TS_PACKET_PAYLOAD_PORTION *_data; /** <Portions of TS that constitute the NAL */
    unsigned long _dataCount; /** <Number of portions */
} DEPRECATED_ABR_H264_NAL;

/**
 * Provide a callback on every video frame as an array of NALs.
 */
typedef void (*DEPRECATED_ABR_HANDLE_H264_PICTURE)(DEPRECATED_ABR_SESSION, const DEPRECATED_ABR_PES *const pes, const DEPRECATED_ABR_H264_NAL *const nals, const unsigned long nalCount);

typedef struct DEPRECATED_ABR_AUDIO_SPECIFIC_CONFIG_ {
    unsigned char *bytes;/** < at least: type, sampling frequency and channel configuration */
    unsigned char byteLength;/** <number of bytes in config */
} DEPRECATED_ABR_AUDIO_SPECIFIC_CONFIG;

/**
 * Signal that data is ready.
 * This is the equivalent of ABR_STREAMING_READY when using the software demultiplexer.
 * For H264, the parameter set NALs are specified as arguments.
 * NAL-7 is sequence parameter set.
 * NAL-8 is picture parameter set.
 * For audio, the audio specific configuration is specified.
 */
typedef void (*DEPRECATED_ABR_HANDLE_DEMUX_READY)(DEPRECATED_ABR_SESSION, const DEPRECATED_ABR_H264_NAL *const nals, const unsigned long nalCount, const DEPRECATED_ABR_AUDIO_SPECIFIC_CONFIG *const audioSpecificConfig);


typedef void (*DEPRECATED_ABR_UTC_NOTIFICATION)(DEPRECATED_ABR_SESSION session, const int notificationHandle, const abr_uint64_t notificationTime, DEPRECATED_ABR_USER_DATA opaqueData);

/**
 * Set the function for the ABR library to use for logging.
 */
void DEPRECATED_AbrSetLogger(DEPRECATED_ABR_LOGGER logger);

typedef struct DEPRECATED_abr_callbacks_t {
    DEPRECATED_ABR_START_OF_CONTENT          _startOfContent;
    DEPRECATED_ABR_END_OF_CONTENT            _endOfContent;
    DEPRECATED_ABR_START_OF_CHUNK            _startOfChunk;
    DEPRECATED_ABR_END_OF_CHUNK              _endOfChunk;
    DEPRECATED_ABR_HANDLE_DATA               _handleData;
    DEPRECATED_ABR_RENDER_DATA               _renderData;
    DEPRECATED_ABR_STATUS_CATCHER            _statusCatcher;
    DEPRECATED_ABR_UTC_NOTIFICATION          _handleUTCNotification;
    /**
     * Function for capturing statistics from the ABR library.
     */
    DEPRECATED_ABR_EXPOSE_STATS              _handleStatistics;
    /**
     * Function for handling data ahead of its usage.
     */
    DEPRECATED_ABR_STREAMING_READY           _handleStreamingReady;
    /**
     * Function for filtering the list of available subchannels.
     */
    DEPRECATED_ABR_REFRESH_SUBCHANNELS       _refreshSubchannels;
    /**
     * Allows the library to request the PTS of the last displayed video frame.
     * If specified, the library shall not use pacing and shall estimate the buffer size
     * based on the data it passes downstream immediately and the value returned from this
     * function.
     */
    DEPRECATED_ABR_LAST_DISPLAYED_VIDEO_PTS  _getLastDisplayPts;
    /**
     * Function for handling expiration of the review buffer.  Notification will
     * be sent twice.  The first notification will be sent at the configured
     * notification period.  The second notification will be sent when the review
     * buffer expiry period is 0.
     */
    DEPRECATED_ABR_REVIEW_BUFFER_EXPIRING _handleReviewBufferExpiring;
    /**
     * Function for notifying the host application that the initial content in
     * the delivery buffer is missing chunk content.
     */
    DEPRECATED_ABR_INITIAL_CONTENT_UNAVAILABLE _handleInitialContentUnavailable;

    /**
     * Function for notifying the host application that a delivery mode change
     * request has taken effect.
     */
    DEPRECATED_ABR_DELIVERY_MODE_CHANGE_COMPLETE_NOTIFICATION _handleDeliveryModeChangeCompleteNotification;

    /**
     * Function for notifying the host application that a flush has completed
     */
    DEPRECATED_ABR_FLUSH_COMPLETE_NOTIFICATION _handleFlushCompleteNotification;

    /**
     * Function for notifying the host application that an error occurred
     * retrieving indexing information from the client.  The client can control
     * the action that ABR should take in response via the return code.  If the
     * callback is unimplemented, then ABR will not retry and await a channel
     * change or seek.
     */
    DEPRECATED_ABR_RETRIEVAL_ERROR _handleIndexingRetrievalError;
    /**
     * Function for notifying the host application that an error occurred
     * retrieving chunk data from the client.  The callback is only made in
     * scenarios where the failure would cause playback to stop.  For instance,
     * in VOD download after the minimum bitrate fails to download.  The client
     * can control the action that ABR should take in response via the return
     * code.  If the callback is unimplemented then ABR will not retry and will
     * await a channel change or seek.
     */
    DEPRECATED_ABR_RETRIEVAL_ERROR _handleContentRetrievalError;
    /**
     * Called whenever the library needs to establish the locality of an asset or segment
     */
    DEPRECATED_ABR_CHECK_URL_PROXIMITY _checkUrlProximity;
    /**
     * Called whenever the proximity of an asset being played has changed
     */
    DEPRECATED_ABR_HANDLE_PROXIMITY_CHANGE   _handleProximityChange;

    /**
     * Function for filtering the list of available streams, where there may be
     * multiple streams of a given type (e.g. multiple Audio).
     */
    DEPRECATED_ABR_REFRESH_STREAMS _refreshStreams;

    struct Demux {
        /**
         *
         */
        DEPRECATED_ABR_HANDLE_DEMUX_READY        _handleReady;
        /**
         * Specifying this callback enables the library's software demultiplexer.
         * This callback will be called wherever the library would have generated a callback
         * when pacing TS. It is hence equivalent to paced output.
         * The timestamp is equivalent to PCR in TS delivery.
         */
        DEPRECATED_ABR_HANDLE_DEMUX_TICK         _handleTick;
        /**
         * Specifying this callback allows the host application to receive the demultiplexed audio (without TS).
         * This callback is ignored if _handleDemuxTick is not specified.
         * The host application must use the data specified in the callback during the scope of the callback
         * or copy the data. The library may release the memory at any time once the callback returns.
         * Even if the demux is enabled, the host application does not have to provide this callback.
         * The first found audio PID shall be latched for the duration of a playback session.
         * @todo Provide callback for advanced handling of multiple audio.
         */
        DEPRECATED_ABR_HANDLE_PES                _handleAudioPes;
        /**
         * Specifying this callback allows the host application to receive the demultiplexed H264 video (without TS) grouped
         * into NAL features.
         * This callback is ignored if _handleDemuxTick is not specified.
         * The host application must use the data specified in the callback during the scope of the callback
         * or copy the data. The library may release the memory at any time once the callback returns.
         * Even if the demux is enabled, the host application does not have to provide this callback.
         */
        DEPRECATED_ABR_HANDLE_H264_PICTURE       _handleH264Video;
        /** 
         * This callback is mutually exclusive from the two above.  It indicates that the client desires output in the form of PES.
         */
        DEPRECATED_ABR_HANDLE_PES                _handleAllPes;
    } _demux;

    struct Network {
        DEPRECATED_ABR_START_OF_ASSET_DOWNLOAD   _startOfAssetDownload;
        /* Called when the module has finished downloading an asset.  The
         * last chunk has been received over http, this is likely to be
         * before the last TS chunk has been delivered to the client.
         * */
        DEPRECATED_ABR_END_OF_ASSET_DOWNLOAD     _endOfAssetDownload;
        /**
         * Called from the preprocessing thread (allowing more content to download on receiver thread)
         * Allows host application to modify content ahead of use in ABR library.
         */
        DEPRECATED_ABR_PREPROCESS_CHUNK          _preProcessChunk;
        /**
         * Called during chunk transfer to allow the host to modify content ahead of use within the library.
         */
        DEPRECATED_ABR_ASYNC_PREPROCESS_CHUNK    _preProcessAsync;
        /**
         * Called from the preprocessing thread when the application is required to request a new decryption key
         * for descambling the content which shall follow it.
         */
        DEPRECATED_ABR_HANDLE_KEY_URI_CHANGE     _handleKeyUriChange;
        /**
         * Called whenever a change in the asset's duration is detected or its type changes from "growing VOD" to "VOD".
         */
        DEPRECATED_ABR_START_OF_ASSET_DOWNLOAD   _handleAssetDetailChange;
    } _network;

    struct Download {
        /**
         * Called whenever the library needs to update the local copy of the DASH MPD
         * to indicate what is available for offline playback. As the call is made from the delivery thread,
         * this function shall simply block until the manifest is written to disk.
         */
        DEPRECATED_ABR_PERSIST_FULL_MANIFEST   _persistFullManifest;
        /**
         * Called whenever the library needs to store an asset segment locally
         * this function shall simply block until the segment is written to disk.
         */
        DEPRECATED_ABR_PERSIST_FULL_SEGMENT   _persistFullSegment;
    } _download;

    /**
     * Allows the library to provide chunk information ahead of the chunk change when using paced output.
     */
    DEPRECATED_ABR_DELAY_START           _handleDelayStart;

#ifdef HOME_NETWORK_MS_SMOOTH_STREAMING
    struct SmoothStreaming {
        /**
         * Callback to deliver data in smooth streaming mode.
         */
        DEPRECATED_ABR_HANDLE_PES      _handlePes;
    }_smoothStreaming;
#endif

} DEPRECATED_ABR_CALLBACKS;

/**
 * A struct for the ABR session configuration options.
 */
typedef struct DEPRECATED_abr_session_config_t {
    /** The type of ABR protocol to use e.g. NDS or MS Smooth Streaming. */
    enum DEPRECATED_ABR_PROTOCOL_TYPE _protocolType;
    /**
     * Indicates if this session is being used for playback or download.
     */
    enum DEPRECATED_ABR_SESSION_TYPE _sessionType;
    /**
     * The maximum number of bytes that may be used by the library for holding the TS.
     * Zero is not a sensible value for use with HLS/DASH VOD. In this scenario we will estimate
     * the smallest sensible value and use that.
     */
    unsigned long _maximumMemoryPoolSize;
    /**
     * The initial user data.
     */
    DEPRECATED_ABR_USER_DATA _userData;
    /**
     * When > 0, the maximum time in ms that should be taken to download the
     * first chunk after a channel change.
     * Either of the ABR_AFTER_CHANGE_TUNE_TIME_* values may be provided to
     * always use the lowest or previous bitrate on channel change.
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
     * Control alternative BandwidthPolicy that uses PANDA algorithm
     */
    struct PANDA {
        enum PANDA_FLAGS {
            DISABLED = 0,
            ENABLED = 1,
        } _flags;
        /// Probe Bandwidth (w) in bps
        unsigned long _probeBandwidth;
        /// Probe Convergence Rate (K) multiplied by 100, values should be between 1-99
        unsigned long _probeConvergenceRate;
        /// Buffer Convergence Rate (b) multiplied by 100, values should be between 1-99
        unsigned long _bufferConvergenceRate;
        /// Upshift Safety Margin (e) multiplied by 100, values should be between 1-99
        unsigned long _upshiftSafetyMargin;
        /// Smoothing Convergence Rate (a) multiplied by 100, values should be between 1-99
        unsigned long _smoothingConvergenceRate;
        /// Target Buffer Level (B0) in milliseconds
        unsigned long _targetBufferLevel;
    } _panda;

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

} DEPRECATED_ABR_SESSION_CONFIG;

/**
 * Create an ABR session.
 *
 * The function pointers specified shall be associated with the newly created session.
 * The delay start behaviour is controlled through a combination of delayStartMs and the _handleDelayStart callback.
 * If the callback is provided, the library shall use it to provide chunk information ahead of the chunk changing as specified
 * by delayStartMs. If the callback is not provided (set to 0), the library shall simply insert the ECMs in the stream ahead of
 * the chunk change by the same amount of time. Specifying a value of zero as delayStartMs disables the capability. Delay start
 * behaviour is only available when using paced output (i.e. _getLastDisplayPts callback shall be 0).
 */
DEPRECATED_ABR_SESSION DEPRECATED_AbrCreateSession(DEPRECATED_ABR_CALLBACKS callbacks,
                             DEPRECATED_ABR_SESSION_CONFIG config);

/**
 * Destroy an ABR session.
 * If the session is running, it shall be stopped. This function shall only return once the
 * entire session is destroyed and no callbacks can occur after this returns.
 */
void DEPRECATED_AbrDestroySession(DEPRECATED_ABR_SESSION session);

/**
 * Associate some opaque user data with an ABR Session.  This can be
 * retrieved using AbrGetUserData
 * @param session the ABR session to associate it with
 * @param data the user data
 */
void DEPRECATED_AbrSetUserData(DEPRECATED_ABR_SESSION session, DEPRECATED_ABR_USER_DATA data);

/**
 * Retrieve the user data associated with the session
 * @param session the ABR session to associate it with
 * @return the user data
 */
DEPRECATED_ABR_USER_DATA DEPRECATED_AbrGetUserData(DEPRECATED_ABR_SESSION session);

enum DEPRECATED_ABR_POSITION_TYPE {
    /**
     * The seek request or position query is relative to the start of the asset.
     *  - For live, the start point is considered the point of first tuning and
     *    the seek request can be a negative or positive value.
     *  - For VOD, the start point is considered the start of the asset and the
     *    seek request can only be a positive value.
     */
    DEPRECATED_ABR_POSITION_START_POINT,

    /**
     * The seek request or position query is relative to the end of the current
     * asset or live point. Seek values for both VOD and live must always be a
     * zero or negative value.
     */
    DEPRECATED_ABR_POSITION_END_POINT,

    /**
     * The seek request or position query is relative to the current position in
     * the stream.  This allows jump forward or backward from the current position.
     */
    DEPRECATED_ABR_POSITION_RELATIVE,

    /**
     * The seek request or position query is relative to the start of the review buffer.
     *  - For live, the review buffer start point is the chunk of the review buffer
     *    available on the CDN as indicated in the pointer file.
     *  - For VOD, the review buffer start point is considered the start of the
     *    asset.
     * For both asset types the seek request can only be a positive value.
     */
    DEPRECATED_ABR_POSITION_REVIEW_BUFFER_START,

    /**
     * The seek request or position query is relative to the start of the current
     * asset.  This allows restarting of the current asset when joining a channel.
     * After the first call, seeks with the API should use ABR_POSITION_RELATIVE,
     * to prevent a seek jumping to the next asset if the current one expires.
     */
    DEPRECATED_ABR_POSITION_RESTART
};

enum DEPRECATED_ABR_SEEK_BOUNDARY_CLIPPING {
    /** The seek request was not clipped to an asset boundary. */
    DEPRECATED_ABR_SEEK_NOT_CLIPPED,
    /** The seek request was clipped to the start of the asset. */
    DEPRECATED_ABR_SEEK_CLIPPED_START,
    /** The seek request was clipped to the end of the asset. */
    DEPRECATED_ABR_SEEK_CLIPPED_END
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
int DEPRECATED_AbrSetSourceURI(const DEPRECATED_ABR_SESSION session, const char* const uri, const int seekPosition, const enum DEPRECATED_ABR_POSITION_TYPE positionMode);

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
int DEPRECATED_AbrSetNextSourceURI(const DEPRECATED_ABR_SESSION session, const char* const uri, const int seekPosition, const enum DEPRECATED_ABR_POSITION_TYPE positionMode);

/**
 * Begin the transfer of content.
 */
void DEPRECATED_AbrStart(const DEPRECATED_ABR_SESSION session);

/**
 * Stop the transfer of content according to the mode specified.
 * A call to this function always stops the output of the library to the app.
 * If the receiver is not stopped, a callback will fire next time data is available.
 * If ABR_STOP_RECEIPT is set then the receiver shall stop transferring across the network.
 * If ABR_STOP_DISCARD_BUFFERED is set then all of the remaining buffer in the deliverer shall be discarded.
 * If ABR_STOP_ASYNCHRONOUS is set and the callback function is provided then this function will return immediately
 * and the callback shall be invoked when stop completes. Otherwise, this function will block until all operations
 * have completed. If asynchronous stop is used and the host makes a call to another API without waiting
 * for the callback function to be invoked, the behaviour is undefined.
 *
 * @param[in] stopMode Bit-combination of the defines prefixed with ABR_STOP_
 */
void DEPRECATED_AbrStop(const DEPRECATED_ABR_SESSION session, const int stopMode);

/**
 * Pause playback of an asset.  If the playback is currently paused this
 * call has no effect.
 */
void DEPRECATED_AbrPause(const DEPRECATED_ABR_SESSION session);

/**
 * Resume playback of a paused asset.  If the playback is not currently paused
 * this call has no effect.
 */
void DEPRECATED_AbrResume(const DEPRECATED_ABR_SESSION session);

/**
 * Seek within the asset.  Seek requests outside of the achievable range will
 * be clipped at the boundary points.
 * The @param session indicates the session we're seeking in.
 * The @param seekPosition is interpreted as a millisecond offset.
 * The @param positionMode should be of the ABR_POSITION_* constants to define
 * how the seek position should be interpreted.
 */
void DEPRECATED_AbrSeek(const DEPRECATED_ABR_SESSION session, const int seekPosition, const enum DEPRECATED_ABR_POSITION_TYPE positionMode);

/**
 * Returns the current playback position relative to the position mode.
 * The @param session indicates the session we're querying the position of.
 * The @param positionMode specifies the ABR position the result is relative to.
 */
int DEPRECATED_AbrGetCurrentPosition(const DEPRECATED_ABR_SESSION session, const enum DEPRECATED_ABR_POSITION_TYPE positionMode);

/**
 * Returns the last attained seek position (rather than the requested seek position).
 * The returned result is relative to the ABR_POSITION_TYPE used in the last seek.
 * This function shall block until any pending seek request has completed.
 * The @param session indicates the session we're querying the last seek position of.
 * @param[out] boundaryClipping If not null, the value will be set to indicate
 *                              if the seek request was clipped to an asset boundary.
 */
int DEPRECATED_AbrGetLastSeekPosition(const DEPRECATED_ABR_SESSION session, enum DEPRECATED_ABR_SEEK_BOUNDARY_CLIPPING *const boundaryClipping);

/**
 * Signals that the subchannel options list should be refreshed.
 * The @param session The session we're asking for subchannel refresh.
 */
void DEPRECATED_AbrTriggerSubchannelRefresh(const DEPRECATED_ABR_SESSION session);

/**
 * Signals that the stream options list should be refreshed.
 * @param session The session we are asking for stream refresh.
 */
void DEPRECATED_AbrTriggerStreamRefresh(const DEPRECATED_ABR_SESSION session);

/**
 * Set a new target tune time.
 * param[in] session the session we wish to alter.
 * param[in] the new target tune time.
 */
void DEPRECATED_AbrSetTuneTime(const DEPRECATED_ABR_SESSION session, const unsigned long newTuneTime);

/**
 * Notify ABR that the decoder clock has underflowed.
 * param[in] session the associated ABR session.
 */
void DEPRECATED_AbrHandleDecoderUnderflow(const DEPRECATED_ABR_SESSION session);

/**
 * Called by the host once a request to asynchronously pre-process a chunk is complete.
 * @param[in] session the associated ABR session.
 * @param[in] result ABR_PREPROCESS_RESULT_SUCCESS indicates pre-processing completed OK, any other value
 *                   indicates some kind of failure.
 * @param[in] preProcessingResultInfo The resultant pre-processing metadata for persistence.
 *                                    The caller is responsible for the lifetime of all members in the struct. 
 *                                    The ABR library will copy any data it requires beyond the scope of this function call.
 * @param[in] resultantDataLength The number of bytes from the pre-processing (may be less, cannot be more).
 */
void DEPRECATED_AbrNotifyPreProcessingComplete(const DEPRECATED_ABR_SESSION session,
                                    const DEPRECATED_ABR_PREPROCESS_RESULT result,
                                    const DEPRECATED_ABR_PREPROCESS_INFO *const preProcessingResultInfo,
                                    const unsigned long resultantDataLength);

/// A bitmask of trick mode types
enum DEPRECATED_ABR_TRICK_MODE_TYPE {
    /** Trick mode not requested. */
    DEPRECATED_ABR_TRICK_MODE_TYPE_NONE = 0x00,
    /** Trick mode requested is non-realtime smooth playback */
    DEPRECATED_ABR_TRICK_MODE_TYPE_SMOOTH = 0x01,
    /** Trick mode requested is non-realtime I-frame playback */
    DEPRECATED_ABR_TRICK_MODE_TYPE_IFRAME = 0x02,
};

enum DEPRECATED_ABR_SET_TRICK_SPEED_RESULT {
    /** The trick mode request was successful */
    DEPRECATED_ABR_SET_TRICK_SPEED_OK,
    /** The trick mode request parameters are not supported for the current content */
    DEPRECATED_ABR_SET_TRICK_SPEED_UNSUPPORTED_CONFIGURATION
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
enum DEPRECATED_ABR_SET_TRICK_SPEED_RESULT DEPRECATED_AbrSetTrickSpeed(const DEPRECATED_ABR_SESSION session, const enum DEPRECATED_ABR_TRICK_MODE_TYPE trickModeType, const int trickModeSpeedDirection);  
 


/// An enum for return values from AbrSerialiseSession
enum DEPRECATED_ABR_SERIALISE_SESSION_RETURNS {
     DEPRECATED_ABR_SERIALISE_SESSION_SUCCESS  = 0,
     DEPRECATED_ABR_SERIALISE_SESSION_INSUFFICIENT_SPACE = 1,
     DEPRECATED_ABR_SERIALISE_SESSION_FAILED = 2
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
enum DEPRECATED_ABR_SERIALISE_SESSION_RETURNS DEPRECATED_AbrSerialiseSession(const DEPRECATED_ABR_SESSION session, char * buffer, int * bufferLength);

/**
 * Restore the state (observed transfer speeds etc.) of a previous session to allow the current session to use that state in making bitrate selections etc.
 * @param[in] session The session to restore the state to.
 * @param[in] buffer Pointer to the buffer to restore the session from.
 * @param[in,out] bufferLength Length of the buffer pointed to by buffer. 
 * @return ABR_SERIALISE_SESSION_SUCCESS in case of success.
 * @return ABR_SERIALISE_SESSION_FAILED in any failure case (e.g. invalid session or buffer pointer).
*/
enum DEPRECATED_ABR_SERIALISE_SESSION_RETURNS DEPRECATED_AbrRestoreSession(const DEPRECATED_ABR_SESSION session, char * buffer, int * bufferLength);


/** Set the absolute time bounds that any subsequent seek operations etc. will operate within.
 *
 * Bounds shall be set prior to calling AbrSetSourceURI() and only when the session is stopped.
 * The end point may refer to a time in the future (restart) but the start must be within the review buffer.
 * A magic value shall be defined for “indefinite time” and this value can be passed for the end point to indicate that the end is unbounded.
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
void DEPRECATED_AbrSetSeekBounds(DEPRECATED_ABR_SESSION session, const abr_uint64_t start, const abr_uint64_t end);


/** Seek to an absolute time.
 *
 * Seek requests will be clipped to the extent of the review buffer or the bounds (if specified).
 * If seek time is set to indefinite value, the seek will not be done.
 * @param[in] session  The session to perform the seek on.
 * @param[in] seekTime The time to seek to, milliseconds since epoch ("1970-01-01T00:00.00:00Z").
 * @sa #AbrSeek
 */
void DEPRECATED_AbrSeekToDate(DEPRECATED_ABR_SESSION session, const abr_uint64_t seekTime);


/** Callback to notify a client when particular UTC time has been reached.
 *
 * Once a callback has been made, the notification handle is dead.
 * @param[in] session The session that the notification was generated on.
 * @param[in] notificationHandle The handle of the notification.
 * @param[in] notificationTime The UTC time that the notification was generated with.
 * @param[in] opaqueData The opaque data that was supplied when the callback was registered.
 */


/** Register a callback, to be called when a particular UTC time has been reached.
 *
 * The callback will fire at the point at the stream that relates to the UTC time requested.
 * Thus, for live content, the callback will be made at the actual UTC time requested (adjusted for presentation delay).
 * For restart and catch-up content, the callback will be made at the UTC time of the original event.
 * The registration API is used to add a notification to the library. The host may register multiple notifications for the same time instant.
 * Registration will fail in the following cases:
 * \li The UTC time specified is set to “indefinite time”
 * \li The UTC time is behind the current playback position
 * \li The current asset is a VOD event
 * \li The UTC time is out of bounds
 * Once a callback has been made, the notification handle is dead.
 * For a repeating notification, the host must re-register a new notification.
 * All notifications are cleared by any call to \c AbrStop() that requires a subsequent call to \c AbrSetSourceURI() (e.g. channel change).
 * The host must re-register any notifications that it needs after such a call to \c AbrStop().
 * @pre _handleUTCNotification must be set to a valid callback function for the session.
 * @param[in] session The session to generate the notification on.
 * @param[in] notificationTime The UTC time that the notification should be generated at.
 * @param[in] opaqueData The opaque data that shall be supplied to the callback.
 *    This will be stored without modification in the client and passed back through the callback.
 * @ret A positive return value indicates success and can be used as the handle for this notification.
 *    This handle is supplied in the callback and the un-registration API.
 * @ret A negative return value will indicate failure to register.
 **/

int DEPRECATED_AbrRegisterUtcNotification(DEPRECATED_ABR_SESSION session, const abr_uint64_t notificationTime, DEPRECATED_ABR_USER_DATA opaqueData );

/** Un-register an existing callback from a session.
 *
 * @param[in] session The session remove the notification from.
 * @param[in] notificationHandle The notification handle to remove from the session.
 */
void DEPRECATED_AbrUnregisterUtcNotification(DEPRECATED_ABR_SESSION session, const int notificationHandle);

/**
 * Receive asset's information through refreshSubchannels and refreshStreams callbacks
 * @param session The associated ABR session.
 * @param uri specify a filename from which to download.
 * @param seekPosition shall specify the time offset from the start of the asset.
 * @param positionMode should be of the ABR_POSITION_* constants to define.
 * @return 0 for success, 1 for failure.
 */
int DEPRECATED_AbrQuerySourceUri (const DEPRECATED_ABR_SESSION session, const char* const uri, const int seekPosition, const enum DEPRECATED_ABR_POSITION_TYPE positionMode);

#ifdef __cplusplus
}
#endif

#endif
