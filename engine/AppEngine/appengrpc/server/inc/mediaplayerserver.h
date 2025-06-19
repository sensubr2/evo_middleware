/*******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file mediaplayer.h
 *  \brief Media Player module of AppEngine.
 *
 *  Interfaces to provide the media player capbilites & notifcations to Application
 *  Engines (like Browser ...)
 *  \author Satish Ambati
 *  \see streamstate.h player.h stream.h playercontext.h
 *
 */

#ifndef _MEDIA_PLAYER_SERVER_H_
#define _MEDIA_PLAYER_SERVER_H_


/*******************************************************************************
 *                          Public Function Prototypes                         *
 ******************************************************************************/

/*! \brief Method to register as client with media player
 *  \param[in] client_name Client name.
 *  \param[in] callback_fn Client call back function.
 *  \param[out] client_handle Pointer to store the handle.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYERRegisterClient_Stub(BOOLEAN reg,
                                                   uint8_t *pl,
                                                   uint32_t pl_sz,
                                                   IPCUtil_Message *msg);

/*! \brief Method to get the available play context list.
 *         Each play conext referes to a playback instance.
 *		   The maximum supported context will be EPGE_MAX_NUMBER_OF_CONTEXTS.
 *  \param[out] context_info_list Pointer from the caller to get the list of available
 *				context specific information.
 *  \param[out] no_contexts No of available contexts.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYERGetContextInfoList_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg);

/*! \brief Method to Request provisioning data
 *  \param[in] provisioning request data.
 *  \param[out] provisioning response data.
 *  \param[out] length of the provisioning response data.
 *  \retval OK On success.
 *  \retval ERROR On any other failure.
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYER_GetProvisioningData_Stub(uint32_t msg_id, 
                                                uint8_t * pl, 
                                                uint32_t pl_sz, 
                                                IPCUtil_Message * msg);

/*! \brief Method to Request playback start
 *  \param[in] start_param Params for playback start request.
 *  \param[out] session_handle Unique session handle for the playback start request.
 *  \param[out] request_state State of the request. Valid only if the return STATUS is OK.
 *  \retval OK On success.
 *  \retval ILLEGAL_FEATURE On play not allowed/supported.
 *  \retval STATUS_RESOURCE_UNAVAILABLE On resource unavailable for playing content.
 *  \retval ERROR On any other failure.
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYERStartPlay_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg);

/*! \brief Method to Request playback stop.
 *         After play stop requested the session handle is not valid.
 *  \param[in] session_handle handle for the playback request.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYERStopPlay_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg);

/*! \brief Method to set playback speed.
 *         No validation for the given speed value as the capability is dependent to target platform.
 *  \param[in] session_handle handle for the playback request.
 *  \param[in] speed Speed to set.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYERSetSpeed_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg);

/*! \brief Method to Set the playback position
 *  \param[in] session_handle handle for the playback request.
 *  \param[in] origin Playback offset to set position.
 *  \param[in] position Position in milli seconds.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYERSetPosition_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg);

/*! \brief Method to get playback speed
 *  \param[in] session_handle handle for the playback request.
 *  \param[in] speed Speed to set.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYERGetSpeed_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg);

/*! \brief Method to get the playback position
 *  \param[in] session_handle handle for the playback request.
 *  \param[in] position to the play session whose play position needs to be retrieved
 *				position:actual position values since the beginning(in milliseconds)
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYERGetPosition_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg);

/*! \brief Method to get the content duration
 *  \param[in] session_handle handle for the playback request.
 *  \param[in] duration Content duration in milliseconds
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYERGetContentDuration_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg);

/*! \brief Method to get the available audio track of playback
 *  \param[in] session_handle handle for the playback request.
 *  \param[out] Pointer to Structure of AudioTrackList to get Available Audio Tracks
 *  \retval OK On success.
 *  \retval ERROR On failure.
 *  \see also: ENGAPIStreamGetAudioTrackCount_Stub
 *             ENGAPIStreamGetAudioTrackDesc_Stub
 *             ENGAPIStreamGetActiveAudioTrack_Stub
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYERGetAudioTrackList_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg);

/*! \brief Method to enable metioned audio track.
 *  \param[in] session_handle handle for the playback request.
 *  \param[out] Audio Track ID which needs to be enabled.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 *  \see also: ENGAPIStreamSetActiveAudioTrack_Stub
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYEREnableAudioTrack_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg);

/*! \brief Method to get audio track info.
 *  \param[in] session_handle handle for the playback request.
 *  \param[in] Audio Track ID for which info needed.
 *  \param[out] Audio Track info.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 *  \see also: ENGAPIMEDIAPLAYERGetAudioTrackList_Stub
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYERGetAudioTrackInfo_Stub(uint32_t msg_id,
                                                uint8_t *pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message *msg);

/*! \brief Method to get audio tracks count for currently playing event.
 *  \param[in] session_handle handle for the playback request.
 *  \param[out] Audio Tracks count.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 *  \see also: ENGAPIMEDIAPLAYERGetAudioTrackList_Stub
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYERGetNumberOfAudioTracks_Stub(uint32_t msg_id,
                                                uint8_t *pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message *msg);

/*! \brief Method to get text track info.
 *  \param[in] session_handle handle for the playback request.
 *  \param[in] Text Track ID for which info needed.
 *  \param[out] Text Track info.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 *  \see also:
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYERGetTextTrackInfo_Stub(uint32_t msg_id,
                                                uint8_t * pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message * msg);

/*! \brief Method to get text tracks count for currently playing event.
 *  \param[in] session_handle handle for the playback request.
 *  \param[out] Text Tracks count.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 *  \see also:
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYERGetNumberOfTextTracks_Stub(uint32_t msg_id,
                                                uint8_t * pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message * msg);

/*! \brief Method to enable metioned text track.
 *  \param[in] session_handle handle for the playback request.
 *  \param[out] Text Track ID which needs to be enabled.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 *  \see also: ENGAPIStreamSetActiveTextTrack_Stub
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYEREnableTextTrack_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg);


/*! \brief Method to set/override audio & subtitle language in advance.
 *  \param[in] session_handle for the playback request.
 *  \param[in] audio_language which needs to be overriden.
 *  \param[in] subtitle_language which needs to be overriden.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYERSetLanguageInAdvance_Stub(uint32_t msg_id,
                                                 uint8_t * pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message * msg);

/*! \brief Method to ad_lists.
 *  \param[in] session_handle handle for the playback request.
 *  \param[out] Ad List Info.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 *  \see also:ENGAPIMEDIAPLAYERGetAdList_Stub
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYERGetAdList_Stub(uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg);

/*! \brief Method to get ad_list count for currently playing event.
 *  \param[in] session_handle handle for the playback request.
 *  \param[out] Ad_List count.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 *  \see also: ENGAPIMEDIAPLAYERGetAdListCount_Stub
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYERGetAdListCount_Stub(uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg);

/*! \brief Method to get mediaplayer metadata.
 *  \param[in] session_handle handle for the playback request.
 *  \param[out] Player metadata(manifets type currently).
 *  \retval OK On success.
 *  \retval ERROR On failure.
 *  \see also:ENGAPIMEDIAPLAYERGetMetadata_Stub
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYERGetMetadata_Stub(uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg);
SYSTEM_STATUS ENGAPIMEDIAPLAYERGetPlayStatusInfo_Stub(uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg);

/*! \brief Method to get mediaplayer buffer status metadata.
 *  \param[in] session_handle handle for the playback request.
 *  \param[out] Buffer progress status metadata(buffer progress in percentage currently).
 *  \retval OK On success.
 *  \retval ERROR On failure.
 *  \see also:ENGAPIMEDIAPLAYERGetBufferProgressMetadata_Stub
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYERGetBufferProgressMetadata_Stub(uint32_t msg_id,uint8_t * pl,uint32_t pl_sz,IPCUtil_Message * msg);

/*! \brief Method to get the current decoding streaming content information
 *  \param[in] context_id Context id for which metadata is requested.
 *  \param[out] streaming_info Current Streaming content metadata.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYERGetCurrentStreamingInfo_Stub(uint32_t msg_id,
                                                             uint8_t *pl,
                                                             uint32_t pl_sz,
                                                             IPCUtil_Message *msg);

/*! \brief Method to stop current playback and catchup with live
*  \retval OK On success.
*  \retval ERROR On failure.
*/
SYSTEM_STATUS ENGAPIMEDIAPLAYERCatchUpWithLive_Stub(uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg);

#ifdef FEATURE_ANALYTICS_LOGGER
/*! \brief Method to set streaming session object for IVP-A.
*  \retval OK On success.
*  \retval ERROR On failure.
*/
SYSTEM_STATUS ENGAPIMEDIAPLAYERSetStreamingSessionObject_Stub(
        uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg);
SYSTEM_STATUS ENGAPIMEDIAPLAYERSetPlaybackFailureReason_Stub(
        uint32_t msg_id, uint8_t * pl, uint32_t pl_sz, IPCUtil_Message * msg);
#endif

/*! \brief Method to release the audio resources.
 *  \retval OK Audio resources successfully released.
 *  \retval NOT_OK error in releasing the audio resources.
 *  \retval ILLEGAL_FEATURE feature support not available.
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYERReleaseAudioResources_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg);

/*! \brief Method to reacquire the audio resources.
 *  \retval OK Audio resources successfully reacquired.
 *  \retval NOT_OK error in reacquiring the audio resources.
 *  \retval ILLEGAL_FEATURE feature support not available.
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYERReacquireAudioResources_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg);

/*! \brief Method to get audio resources release status
 *  is_released updated with release status
 *  \retval OK Audio resources status updated successfully.
 *  \retval NOT_OK error when invalid param passed.
 *  \retval ILLEGAL_FEATURE feature support not available.
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYERGetAudioResourcesReleaseStatus_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg);

/*! \brief Method to Get Secure Video Pipeline (SVP) enabled status from client config
 *  \param[out] true if secure_video_pipeline is enabled else false
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYERGetSecureVideoPiplineEnabledStatus_Stub(uint32_t msg_id,
                                                 uint8_t *pl,
                                                 uint32_t pl_sz,
                                                 IPCUtil_Message *msg);

/*! \brief Method to Send PCM data
 *  \param[in] PCM data
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYERPlayPcmData_Stub(uint32_t msg_id,
                                                uint8_t * pl,
                                                uint32_t pl_sz,
                                                IPCUtil_Message * msg);

/*! \brief Method to stop sending PCM data
 *  \param[in] None
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
SYSTEM_STATUS ENGAPIMEDIAPLAYERStopPcmPlay_Stub(uint32_t msg_id,
                                            uint8_t *pl,
                                            uint32_t pl_sz,
                                            IPCUtil_Message *msg);

#endif /* _MEDIA_PLAYER_SERVER_H_ */

