#ifndef ABR_WRAPPER_API_H
#define ABR_WRAPPER_API_H 1
#ifdef __cplusplus
extern "C" {
#endif

#include "avcu_api.h"

typedef void* AVCU_ABR_WRAPPER_Handle;

typedef void(*AVCU_ABR_WRAPPER_API_StatisticsListener) (uint32_t avcu_session, AVCU_API_ABR_STATISTICS *statistics);

typedef void(*AVCU_ABR_WRAPPER_API_AssetInfoListener) (uint32_t avcu_session, AVCU_API_ABR_ASSET_INFO * abr_asset_info);

typedef void(*AVCU_ABR_WRAPPER_API_DiskFailureListener) (uint32_t avcu_session, uint32_t status);

typedef void(*AVCU_ABR_WRAPPER_API_DownloadEofListener) (uint32_t avcu_session);

typedef void(*AVCU_ABR_WRAPPER_API_IndexErrorListener) (uint32_t avcu_session, SYSTEM_STATUS status);

typedef void(*AVCU_ABR_WRAPPER_API_IndexErrorListenerEx) (uint32_t avcu_session, AVCU_API_ERROR_STATUS *error_status);

typedef void(*AVCU_ABR_WRAPPER_API_ContentRetrievalErrorListener) (uint32_t avcu_session, SYSTEM_STATUS status);

typedef void(*AVCU_ABR_WRAPPER_API_ContentRetrievalErrorListenerEx) (uint32_t avcu_session, AVCU_API_ERROR_STATUS *error_status);

typedef SYSTEM_STATUS(*AVCU_ABR_WRAPPER_API_GetLastDisplayedPts) (uint32_t avcu_session, xint64_t *pts);

typedef SYSTEM_STATUS(*AVCU_ABR_WRAPPER_API_NewPeriodAsyncStreamSelection) (uint32_t avcu_session, AVCU_API_STREAM_INFO *streamInfo);
typedef SYSTEM_STATUS(*AVCU_ABR_WRAPPER_API_NewPeriodSyncStreamSelection) (uint32_t avcu_session, AVCU_API_STREAM_INFO *streamInfo, AVCU_API_SELECTED_STREAM *selectedStreams);
typedef SYSTEM_STATUS(*AVCU_ABR_WRAPPER_API_NewPeriodStreamUpdate) (uint32_t avcu_session, AVCU_API_SELECTED_STREAM selectedStreams, AVCU_API_STREAM_INFO *streamInfo);

typedef void(*AVCU_ABR_WRAPPER_API_PlaybackProgresssMetadataListener) (uint32_t avcu_session,AVCU_API_PLAYBACK_PROGRESS_METADATA progress_metadata);

typedef struct
{
  uint8_t *p_cmd_region;
  uint32_t cmd_region_size;
  uint32_t block_size_max;
  uint32_t block_size_min;
  uint32_t block_size_step;
  uint32_t block_address_alignment;
} AVCU_ABR_WRAPPER_API_DecryptionParams;

typedef struct
{
    uint32_t avcu_session; // Handle of the AVCU session object that encompass the wrapper.
    uint32_t cmd_region_size; // Size of the contiguous memory device used for communication with the demux
    uint8_t * p_cmd_region; // Address of the contiguous memory device used for communication with the demux
    uint8_t * p_manifest_uri; // URI of the manifest of the asset to playback, can be NULL.
    AVCU_API_ABR_ASSET_TYPE abr_asset_type; //LIVE or VOD indication to ABR
    AVCU_ABR_WRAPPER_API_DecryptionParams * decryption_params; // The decryption parameters to use.  May be NULL if not required.
    bool is_hd_constrained; // Flag indicating if the content is restricted to only HD resolutions or not (true == restricted)
    const char * p_cache_folder; // Pointer to a string indicating the cache folder to use. May be NULL if not required.
    uint32_t initial_position; // Initial Position to be set
    uint32_t preferred_tnl_seek_interval_in_ms; // Thumbnail seek interval
    AVCU_API_VIDEO_SELECTION_CAP video_selection_cap; // preferred video resolution/bitrate for auto video preview
} AVCU_ABR_WRAPPER_API_StreamingSessionParams;

/**
 * @brief Handle a request to decrypt data from the ABR library
 *
 * Only In-place decryption is supported.
 *
 * @param[in] avcu_session The AVCU session the request is made on.
 * @param[in/out] pCiphertext Pointer to the data to be decrypted.  Will be
 *                            decrypted in-place.
 * @param[in] pCiphertextLen Length of data to be decrypted
 * @param[in] keyId Pointer to the KeyID of the key to be used
 * @param[in] keyIdLen Length of keyId in bytes
 * @param[in/out] iv [in] Initialisation vector for decryption
 *                   [out] The next IV to use
 */
typedef SYSTEM_STATUS(*AVCU_ABR_WRAPPER_API_DecryptHandler ) (uint32_t avcu_session,
                                                              int sectionInfoFlag,
                                                              uint8_t *pCiphertext,
                                                              uint32_t pCiphertextLen,
                                                              const uint8_t *keyId,
                                                              uint32_t keyIdLen,
                                                              uint8_t *iv);

/**
 * @brief Handle a request to get license data from the ABR library
 *
 * Only In-place license acquistion is supported.
 *
 * @param[in] avcu_session The AVCU session the request is made on.
 * @param[in/out] mediaKeySystem
 * @param[in] initData
 * @param[in] initDataLen
 * @param[in] appData
 * @param[in] appDataLen
 */
typedef SYSTEM_STATUS(*AVCU_ABR_WRAPPER_API_LicenseHandler ) (
                                                    const uint32_t avcuSessionHandle,
                                                    const uint8_t *mediaKeySystem,
                                                    const uint8_t *initData,
                                                    uint32_t    initDataLen,
                                                    const uint8_t *appData,
                                                    uint32_t    appDataLen);
/**
 * @brief Handle a request to download key using URI
 *
 *
 * @param[in] avcu_session The AVCU session the request is made on.
 * @param[in/out] mediaKeySystem
 * @param[in] keyUri
 */

typedef SYSTEM_STATUS (*AVCU_ABR_WRAPPER_API_KeyDownloadHandler)(const uint32_t avcuSessionHandle,
                                               const uint8_t *mediaKeySystem,
                                               const uint8_t *keyUri);


/**
 * Create an abr wrapper session and setup the ABR lib ready to start a playback.
 *
 * @param[out] p_handle                handle of the abr wrapper session if successfully created
 * @param[in]  session_params          structure containing the necessary parameters to create a session
 */

SYSTEM_STATUS AVCU_ABR_WRAPPER_API_CreateSession(AVCU_ABR_WRAPPER_Handle * p_handle,
                                                 AVCU_ABR_WRAPPER_API_StreamingSessionParams * session_params);
/**
 * Create an abr wrapper session for DOWNLOAD of content and set up the ABR lib ready
 * to start download.
 *
 * In a download session no data is supplied back from the wrapper to AVCU, instead it is
 * saved into the folder indicated by the @p_cache_folder parameter.
 * Download sessions do not decrypt the data, although they may make licence challenge
 * requests to a licence server in order to download a licence for later playback.
 *
 * @param[out] p_handle         Handle of the abr wrapper session
 * @param[in] avcu_session      Handle of the AVCU session object that encompasses the wrapper
 * @param[in] p_manifest_uri    URI of the manifest of the asset to download.
 * @param[in] p_cache_folder    String containing the file system path of the folder to cache data into.
 */
SYSTEM_STATUS AVCU_ABR_WRAPPER_API_CreateDownloadSession(AVCU_ABR_WRAPPER_Handle * p_handle,
                                                         uint32_t avcu_session,
                                                         uint8_t * p_manifest_uri,
                                                         AVCU_API_ABR_ASSET_TYPE abr_asset_type,
                                                         uint8_t * p_cache_folder);

/**
 * Destroy an abr wrapper session and free all resources associated to it.
 *
 * @param[in] handle    Handle of the abr wrapper session
 */
SYSTEM_STATUS AVCU_ABR_WRAPPER_API_DestroySession(AVCU_ABR_WRAPPER_Handle handle);


/**
 * @brief Allow to set the URI to be played back
 *
 * @param[in] handle            Handle of the abr wrapper session
 * @param[in] p_manifest_uri    Uri of the manifest to playback
 */
SYSTEM_STATUS AVCU_ABR_WRAPPER_API_UpdateManifestUri(AVCU_ABR_WRAPPER_Handle  handle,
                                                     const char              *p_manifest_uri);


/**
 * @brief Register statistics listener.
 *
 * @param[in] handle    Handle of the abr wrapper session
 * @param[in] listener  Function to register.
 */
void AVCU_ABR_WRAPPER_API_RegisterStatisticsListener(AVCU_ABR_WRAPPER_Handle                handle,
                                                     AVCU_ABR_WRAPPER_API_StatisticsListener listener);

/**
 * Register content retrieval error listener
 *
 * Registers a callback function that will be executed when a content retrieval error is raised by the ABR library.
 *
 * @param[in] handle    Handle of the abr wrapper session
 * @param[in] listener  Function to register.
 */
void AVCU_ABR_WRAPPER_API_RegisterContentRetrievalErrorListenerEx(AVCU_ABR_WRAPPER_Handle                            handle,
                                                                AVCU_ABR_WRAPPER_API_ContentRetrievalErrorListenerEx listener);
void AVCU_ABR_WRAPPER_API_RegisterIndexErrorListenerEx(AVCU_ABR_WRAPPER_Handle                            handle,
                                                                AVCU_ABR_WRAPPER_API_IndexErrorListenerEx listener);

void AVCU_ABR_WRAPPER_API_RegisterIndexErrorListener(AVCU_ABR_WRAPPER_Handle                            handle,
                                                                AVCU_ABR_WRAPPER_API_IndexErrorListener listener);

/**
 * Register content retrieval error listener
 *
 * Registers a callback function that will be executed when a content retrieval error is raised by the ABR library.
 *
 * @param[in] handle    Handle of the abr wrapper session
 * @param[in] listener  Function to register.
 */
void AVCU_ABR_WRAPPER_API_RegisterContentRetrievalErrorListener(AVCU_ABR_WRAPPER_Handle                            handle,
                                                                AVCU_ABR_WRAPPER_API_ContentRetrievalErrorListener listener);

/**
 * Register License handler
 *
 * Registers a callback function that will be executed when a license acquired by the ABR from mpd.
 *
 * @param[in] handle    Handle of the abr wrapper session
 * @param[in] listener  Function to register.
 */
void AVCU_ABR_WRAPPER_API_RegisterLicenseHandler(
                                                AVCU_ABR_WRAPPER_Handle                            handle,
                                                AVCU_ABR_WRAPPER_API_LicenseHandler license_handler);

/**
 * Register Key Download handler
 *
 * Registers a callback function that will be executed when handle_key_uri is called during Preprocess.
 *
 * @param[in] handle                Handle of the abr wrapper session
 * @param[in] key_download_handler  Function to register.
 */

void AVCU_ABR_WRAPPER_API_RegisterKeyDownloadHandler(
                                                AVCU_ABR_WRAPPER_Handle                            handle,
                                                AVCU_ABR_WRAPPER_API_KeyDownloadHandler key_download_handler);


/**
 * @brief Read the stream information of the asset
 * @param[in] handle          Handle of the abr wrapper session
 * @param[out] p_stream_info  Pointer to the structure that will be populated with ESI information.
 */
SYSTEM_STATUS AVCU_ABR_WRAPPER_API_ReadStreamInfo(AVCU_ABR_WRAPPER_Handle  handle,
                                                  AVCU_API_STREAM_INFO    *p_stream_info);

/**
 * @brief Return the cached stream info
 * @param[in] handle          Handle of the abr wrapper session
 * @param[out] p_stream_info  Pointer to the structure that will be populated with ESI information.
 */
SYSTEM_STATUS AVCU_ABR_WRAPPER_API_GetStreamInfo(AVCU_ABR_WRAPPER_Handle  handle,
                                                  AVCU_API_STREAM_INFO    *p_stream_info);

/**
 * @brief Pause playback
 * @param[in] handle    Handle of the abr wrapper session
 * @param[in] enables   boolean indicating if stalling enabled or disabled
 */
SYSTEM_STATUS AVCU_ABR_WRAPPER_API_Stall(AVCU_ABR_WRAPPER_Handle handle,
                                         bool                    enables);



/**
 * @brief Jump to position
 * @param[in] handle    Handle of the abr wrapper session
 * @param[in] position  Position in the stream to jump to
 * @param[in] direction Direction in which to seek
 */
SYSTEM_STATUS AVCU_ABR_WRAPPER_API_Seek(AVCU_ABR_WRAPPER_Handle handle,
                                        AVCU_API_TIME_STAMP     position,
                                        AVCU_API_SEEK_DIRECTION direction);

//TODO: Trick modes
/**
 * @TODO
 * @param[in] handle   Handle of the abr wrapper session
 * @param[in] enable   boolean indicating if stalling enabled or disabled
 */
SYSTEM_STATUS AVCU_ABR_WRAPPER_API_TriggerStreamRefresh(AVCU_ABR_WRAPPER_Handle         handle,
                                                        const AVCU_API_SELECTED_STREAM *p_selected_streams);

/**
 * Store the new period selected stream_ids received from MS.
 * @param[in] handle   Handle of the abr wrapper session
 * @param[in] p_selected_streams  To be selected streams for the next period.
 * (This will be called, if mpd has adaptation set order changed cases only)
 */
SYSTEM_STATUS AVCU_ABR_WRAPPER_API_StoreNewPeriodSelectedStreams(AVCU_ABR_WRAPPER_Handle handle, const AVCU_API_SELECTED_STREAM *p_selected_streams);

/**
 * Callback used at the time of creation of an ABR Session used to populate the Continuous memory device when frames are needed by the decoder.
 */
void AVCU_ABR_WRAPPER_API_SessionCb(AVCU_ABR_WRAPPER_Handle handle,
                                    AVCU_API_SESSION_EVENT  event);

/**
 * Retrieve the current ABR session.
 *
 * @param[in]     handle            Handle of the abr wrapper session.
 * @param[out]    p_buffer          Pointer to the buffer to serialise the session into.
 * @param[in,out] p_buffer_length   Length of the buffer pointed to by buffer. On return it will specify the number of bytes that the library would or did provide.
 * @return AVCU_API_STATUS_OK in case of success.
 * @return AVCU_API_STATUS_NO_AVAIL_MEM if the supplied buffer is not large enough to hold the serialised data. In this case bufferLength will indicate the number of bytes required.
 * @return AVCU_API_STATUS_FAILURE in any other failure case.
*/
SYSTEM_STATUS AVCU_ABR_WRAPPER_API_SerialiseSession(AVCU_ABR_WRAPPER_Handle handle, char* p_buffer, int* p_buffer_length);

/**
 * Restore the previous ABR session.
 * @param[in]     handle            Handle of the abr wrapper session.
 * @param[out]    p_buffer          Pointer to the buffer to restore the session.
 * @param[in]     p_buffer_length   Length of the buffer pointed to by buffer.
 * @return AVCU_API_STATUS_OK in case of success.
 * @return AVCU_API_STATUS_NO_AVAIL_MEM if the supplied buffer is not large enough to hold the serialised data. In this case bufferLength will indicate the number of bytes required.
 * @return AVCU_API_STATUS_FAILURE in any other failure case.
*/
SYSTEM_STATUS AVCU_ABR_WRAPPER_API_RestoreSession(AVCU_ABR_WRAPPER_Handle handle, char * buffer, int * bufferLength);

/**
 * Seek to a new position in the ABR asset.
 *
 * Seeks to a new position, either relative to the current position or relative
 * to the start of the asset depending on the value of the direction parameter.
 *
 * @param[in] handle     Handle of the abr wrapper session.
 * @param[in] position   Position to seek to in milliseconds.
 * @param[in] direction  Direction in which to seek.
 * @return AVCU_API_STATUS_OK
 */
SYSTEM_STATUS AVCU_ABR_WRAPPER_API_Seek(AVCU_ABR_WRAPPER_Handle handle,
                                        AVCU_API_TIME_STAMP position,
                                        AVCU_API_SEEK_DIRECTION direction);

/**
 * @brief Register asset info listener
 *
 * Registers a callback function that will be executed when new or updated
 * asset information is received from the ABR library.
 *
 * @param[in] handle    Handle of the abr wrapper session
 * @param[in] listener  Function to register.
 */
void AVCU_ABR_WRAPPER_API_RegisterAssetInfoListener(AVCU_ABR_WRAPPER_Handle                handle,
                                                    AVCU_ABR_WRAPPER_API_AssetInfoListener listener);

/**
 *
 */
void AVCU_ABR_WRAPPER_API_RegisterDiskFailureListener(AVCU_ABR_WRAPPER_Handle handle,
                                                           AVCU_ABR_WRAPPER_API_DiskFailureListener listener);

/** @brief Register End Of File listener for download session
 *
 * Registers a callback function that will be executed when an end of file notifincation
 * is received from the ABR client library.
 * This callback is only expected to be valid in DASH download session session types
 * where the AVCU component will not be pulling data from the wrapper and so will not
 * receive notification in any other way that the end of file has been reached.
 */
void AVCU_ABR_WRAPPER_API_RegisterEndOfFileListener(AVCU_ABR_WRAPPER_Handle handle,
                                                    AVCU_ABR_WRAPPER_API_DownloadEofListener listener);

/**
 * @brief Register get last displayed PTS callback
 *
 * Registers a callback function that will be executed when ABR requests for a last displayed PTS.
 *
 * @param[in] handle    Handle of the abr wrapper session
 * @param[in] listener  Function to register.
 */
void AVCU_ABR_WRAPPER_API_RegisterGetLastDisplayedPtsCallback(AVCU_ABR_WRAPPER_Handle                  handle,
                                                              AVCU_ABR_WRAPPER_API_GetLastDisplayedPts callback);

/**
 * @brief Register new period stream sync based Selection callback
 *
 * Registers a callback function that will be executed when ABR requests for pmt update.
 *
 * @param[in] handle    Handle of the abr wrapper session
 * @param[in] listener  Function to register.
 */
void AVCU_ABR_WRAPPER_API_RegisterNewPeriodSyncStreamSelectionCallback(AVCU_ABR_WRAPPER_Handle handle,
                                                                AVCU_ABR_WRAPPER_API_NewPeriodSyncStreamSelection callback);



/**
 * @brief Register new period stream async based Selection callback
 *
 * Registers a callback function that will be executed when ABR requests for new period stream selection.
 *
 * @param[in] handle    Handle of the abr wrapper session
 * @param[in] callback  Function to register.//Whenever stream_info modifed in mpd across period this callback will invoked from handle_refresh_streams.
 */
void AVCU_ABR_WRAPPER_API_RegisterNewPeriodAsyncStreamSelectionCallback(AVCU_ABR_WRAPPER_Handle handle,
                                                                AVCU_ABR_WRAPPER_API_NewPeriodAsyncStreamSelection callback);

/**
 * @brief Register NewPeriodStream Update callback
 *
 * Registers a callback function that will be executed when ABR requests for NewPeriodStream update.
 *
 * @param[in] handle    Handle of the abr wrapper session
 * @param[in] listener  Function to register.
 */
void AVCU_ABR_WRAPPER_API_RegisterNewPeriodStreamUpdateCallback(AVCU_ABR_WRAPPER_Handle handle,
                                                                AVCU_ABR_WRAPPER_API_NewPeriodStreamUpdate callback);

/**
 * @brief Register Playback Progress callback
 *
 * Registers a callback function that will be executed when there is Segment download Progress metadata
 *
 * @param[in] handle    Handle of the abr wrapper session
 * @param[in] listener  Function to register.
 */
void AVCU_ABR_WRAPPER_API_RegisterPlaybackProgressMetadataNotify(AVCU_ABR_WRAPPER_Handle handle,
                                                                AVCU_ABR_WRAPPER_API_PlaybackProgresssMetadataListener listener);

/**
 * Get the duration of the current ABR asset.
 *
 * @param[in] handle Handle of the abr wrapper session
 * @return The duration of the current ABR asset in milliseconds
 */
uint32_t AVCU_ABR_WRAPPER_API_GetDuration(AVCU_ABR_WRAPPER_Handle handle);

/**
 * Set the playback speed of the current ABR asset.
 *
 * @param[in] handle Handle of the ABR wrapper session
 * @param[in] speed The new playback speed to set
 * @return AVCU_API_STATUS_OK in case of success.
 * @return AVCU_API_STATUS_FAILED if an error occurred.
 */
SYSTEM_STATUS AVCU_ABR_WRAPPER_API_SetSpeed(AVCU_ABR_WRAPPER_Handle handle, AVCU_API_SPEED speed);

/**
 * @brief Register callback for decrypting data
 * @param[in] handle Handle of the abr wrapper session
 */
void AVCU_ABR_WRAPPER_API_RegisterDecryptHandler(AVCU_ABR_WRAPPER_Handle handle,
                                                 AVCU_ABR_WRAPPER_API_DecryptHandler decryptHandler);

/**
 * @brief Retrieves current position based on the request position type
 * @param[in] handle        Handle of the abr wrapper session
 * @param[in] position_type Position type based on which the position needs to be retrieved
 * @param[out]position      position in ms
 */
void AVCU_ABR_WRAPPER_API_GetPosition(
                                        AVCU_ABR_WRAPPER_Handle handle,
                                        AVCU_API_POSITION_TYPE position_type,
                                        int *position);

/**
 * @brief Retrieves http header params set with AVCU
 * @param[out]request_header_params      http header params
 */
void AVCU_GetRequestHeaderParams(AVCU_API_HTTP_REQUEST_HEADERS_PARAMS* request_header_params);

/**
 * Retrieves the play status inforrmation
 *
 * @param[in] handle                Handle of the abr wrapper session
 * @param[out] play_status_info     structure having the Play status information
 */
SYSTEM_STATUS AVCU_ABR_WRAPPER_API_GetPlayStatusInfo(AVCU_ABR_WRAPPER_Handle handle,AVCU_API_PLAY_STATUS_INFO *play_status_info);

#ifdef ENABLE_THUMBNAIL_SCRUBBING
/**
 * Retrieves the iframe segment urls/information
 *
 * @param[in] handle                   Handle of the abr wrapper session
 * @param[out] iframe_details_request  structure having the iframe segmnet information
 */
SYSTEM_STATUS AVCU_ABR_WRAPPER_API_GetIframeDetails(AVCU_ABR_WRAPPER_Handle handle, AVCU_API_TNL_IFRAME_DETAILS_REQUEST *iframe_details_request);
#endif//end of ENABLE_THUMBNAIL_SCRUBBING

#ifdef __cplusplus
}
#endif
#endif
