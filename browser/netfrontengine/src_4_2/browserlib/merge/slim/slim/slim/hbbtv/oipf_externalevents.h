#ifndef _OIPFPEER_EXTERNALEVENTS_H_
#define _OIPFPEER_EXTERNALEVENTS_H_

#include <slim/slim.h>
#include <slim/hbbtv/oipfpeer.h>

SLIM_BEGIN_C_LINKAGE

/*! 
\addtogroup oipfExternalEvents
@{
*/

/*!
	Creates a ChannelChangeError event and fires it at a specified VideoBroadcast object

	\param in_ctx oipf context 
	\param in_instance instance of VideoBroadcast object to which event is sent
	\param in_ccid ccid (platform unique identifier) of the channel that could not be tuned to
	\param in_errorState indicates the error

	\return 0 if the event was generated and dispatched, a negative error code otherwise.
*/
slim_int OIPFVideoBroadcast_GenerateChannelChangeError(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char const* in_ccid, OIPFVideoBroadCastErrorStateEnum in_errorState);
#ifdef STB_PATCHES_225
/*!
Creates a ChannelChangeSucceeded event and fires it at a specified VideoBroadcast object. In case of an application
transitioning to broadcast-independend an hence using setChannel(null) in_ccid may be slim_nil.

  \param in_ctx oipf context 
  \param in_instance instance of VideoBroadcast object to which event is sent
  \param in_ccid ccid (platform unique identifier) of the channel that could not be tuned to. 
  May be slim_nil to indicate transition to broadcast-independed application.
  
	\return 0 if the event was generated and dispatched, a negative error code otherwise.
*/
#else /* STB_PATCHES_225 */
/*!
Creates a ChannelChangeSucceeded event and fires it at a specified VideoBroadcast object

  \param in_ctx oipf context 
  \param in_instance instance of VideoBroadcast object to which event is sent
  \param in_ccid ccid (platform unique identifier) of the channel that could not be tuned to
  
	\return 0 if the event was generated and dispatched, a negative error code otherwise.
*/
#endif /* STB_PATCHES_225 */

slim_int OIPFVideoBroadcast_GenerateChannelChangeSucceeded(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char const* in_ccid);

/*!
	Creates a PlayStateChange event and fires it at a specified VideoBroadcast object.  
	
	\param in_ctx oipf context 
	\param in_instance instance of VideoBroadcast object to which event is sent
	\param in_state the new state
	\param in_errorState one of \ref OIPFVideoBroadCastErrorStateEnum to indicate the error or slim_nil if there is no error.

	\return 0 if the event was generated and dispatched, a negative error code otherwise.
*/

slim_int OIPFVideoBroadcast_GeneratePlayStateChange(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFVideoBroadCastPlaystateEnum in_state, OIPFVideoBroadCastErrorStateEnum in_errorState);

/*!
	Creates a FullScreenChange event and fires it at a specified VideoBroadcast object.  
	
	\param in_ctx oipf context 
	\param in_instance instance of VideoBroadcast object to which event is sent
	\return 0 if the event was generated and dispatched, a negative error code otherwise.
*/

slim_int OIPFVideoBroadcast_GenerateFullScreenChange(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
	Creates a PlaySpeedChanged event and fires it at a specified VideoBroadcast object.  
	
	\param in_ctx oipf context 
	\param in_instance instance of VideoBroadcast object to which event is sent
	\param in_speed the new speed

	\return 0 if the event was generated and dispatched, a negative error code otherwise.
*/

slim_int OIPFVideoBroadcast_GeneratePlaySpeedChanged(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_double in_speed);

/*!
	Creates a PlayPositionChanged event and fires it at a specified VideoBroadcast object.  
	
	\param in_ctx oipf context 
	\param in_instance instance of VideoBroadcast object to which event is sent
	\param in_position the new position

	\return 0 if the event was generated and dispatched, a negative error code otherwise.
*/

slim_int OIPFVideoBroadcast_GeneratePlayPositionChanged(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_position);

/*!
	Creates a RecordingEvent event and fires it at a specified VideoBroadcast object.  
	Corresponds to "onRecordingEvent" in 7.13.2.2 of [OIPF]
	
	\param in_ctx oipf context 
	\param in_instance instance of VideoBroadcast object to which event is sent
	\param in_state the new state, one of \ref OIPFVideoBroadcastRecordingStateEnum
	\param in_error the error, one of \ref OIPFVideoBroadcastRecordingErrorEnum, OIPF_VIDEOBROADCAST_RECORDING_ERROR_UNDEFINED if no error
	\param in_recordingId the id of the recording

	\return 0 if the event was generated and dispatched, a negative error code otherwise.
*/

slim_int OIPFVideoBroadcast_GenerateRecordingEvent(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFVideoBroadcastRecordingStateEnum in_state, OIPFVideoBroadcastRecordingErrorEnum in_error, slim_char const *in_recordingId);

/*!
	Creates a ProgrammesChanged event and fires it at a specified VideoBroadcast object.  
	
	\param in_ctx oipf context 
	\param in_instance instance of VideoBroadcast object to which event is sent

	\return 0 if the event was generated and dispatched, a negative error code otherwise.
*/

slim_int OIPFVideoBroadcast_GenerateProgrammesChanged(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
	Creates a ParentalRatingChange event and fires it at a specified VideoBroadcast object.  
	
	\param in_ctx oipf context 
	\param in_instance instance of VideoBroadcast object to which event is sent
	\param in_contentID the content ID
	\param in_rating a rating object containing new rating informations
	\param in_DRMSystemID ID of DRM system

	\return 0 if the event was generated and dispatched, a negative error code otherwise.
*/

slim_int OIPFVideoBroadcast_GenerateParentalRatingChange(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char const *in_contentID, slim_opaque *in_rating, slim_char const *in_DRMSystemID);

/*!
	Creates a ParentalRatingError event and fires it at a specified VideoBroadcast object.  
	
	\param in_ctx oipf context 
	\param in_instance instance of VideoBroadcast object to which event is sent
	\param in_contentID the content ID
	\param in_rating a rating id that allows to retrieve the properties of the new rating through \ref OIPFParentalRating_GetPropertyForIDPeer
	\param in_DRMSystemID ID of DRM system

	\return 0 if the event was generated and dispatched, a negative error code otherwise.
 */

slim_int OIPFVideoBroadcast_GenerateParentalRatingError(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char const *in_contentID, slim_char const *in_rating, slim_char const *in_DRMSystemID);

/*!
	Creates a StreamEvent event and fires it at a specified VideoBroadcast object.  
	
	\param in_ctx oipf context 
	\param in_instance instance of VideoBroadcast object to which event is sent
	\param in_url url of the DSMCC module
	\param in_name name of the StreamEvent
	\param in_data data of the event
	\param in_text text of the event
	\param in_status status string ("error")

	\return 0 if the event was generated and dispatched, a negative error code otherwise.
*/

slim_int OIPFVideoBroadcast_GenerateStreamEvent(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char const *in_url, slim_char const *in_name, slim_char const *in_data, slim_char const *in_text, slim_char const *in_status);

/*! Creates a downloadStateChange event and fires it at the specified DownloadManager object. Corresponds to 7.4.3.2 of [OIPF]

\param in_ctx oipf context 
\param in_instance instance of VideoBroadcast object to which event is sent
\param in_downloadid identifier the download object whose state changed
\param in_state the new state of the download
\param in_reason the error reason for the state change if an error occured

\return SLIM_E_OK if event was generated and dispatched, negative error code otherwise.
*/
slim_int OIPFDownloadManager_GenerateDownloadStateChange(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char const *in_downloadid, OIPFDownloadStateEnum in_state, OIPFDownloadReasonEnum in_reason);

/*!
	Creates a FullScreenChange event and fires it at a specified AV/Control object.  
	
	\param in_ctx oipf context 
	\param in_instance instance of AV/Control object to which event is sent
	\return 0 if the event was generated and dispatched, a negative error code otherwise.
*/

slim_int OIPFAVControl_GenerateFullScreenChange(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
	Creates a PlayStateChange event and fires it at a specified AV Control object.  
	Corresponds to property onPlayStateChange of AV Control object as defined in 5.7.1.f of [CEA-2014-A] 
	
	\param in_ctx oipf context 
	\param in_instance instance of AV/Control object to which event is sent

	\return 0 if the event was generated and dispatched, a negative error code otherwise.
*/

slim_int OIPFAVControl_GeneratePlayStateChange(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
	Creates a PlaySpeedChanged event and fires it at a specified AV/Control object.  
	
	\param in_ctx oipf context 
	\param in_instance instance of AV Control object to which event is sent
	\param in_speed the new speed

	\return 0 if the event was generated and dispatched, a negative error code otherwise.
 */

slim_int OIPFAVControl_GeneratePlaySpeedChanged(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_double in_speed);

/*!
	Creates a PlayPositionChanged event and fires it at a specified AV/Control object.  
	
	\param in_ctx oipf context 
	\param in_instance instance of AV Control object to which event is sent
	\param in_position the new position

	\return 0 if the event was generated and dispatched, a negative error code otherwise.
*/
slim_int OIPFAVControl_GeneratePlayPositionChanged(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_position);


/*!
	Creates a DRMRightsError event and fires it at a specified AV/Control object.  
	Corresponds to 7.14.6 of [OIPF].

	\param in_ctx oipf context 
	\param in_instance instance of AV Control object to which event is sent
	\param in_errorState the error code as defined in 7.14.6 of [OIPF], 0 for no license, 1 for invalid license
	\param in_contentID the unique identifier of the protected content in the scope of the DRM system that raised the error
	\param in_DRMSystemID DRMSystemID as defined by element DRMSystemID in Table 8 of Section 3.3.2 of the OIPF Metadata Specification
	\param in_rightsIssuerURL optional element indicating the value of the rightsIssuerURL that can be
	used to non-silently obtain the rights for the content item currently being played for which this DRM
	error is generated, in cases whereby the rightsIssuerURL is known. Set to slim_nil if not used.

	\return 0 if the event was generated and dispatched, a negative error code otherwise.
*/
slim_int OIPFAVControl_GenerateDRMRightsError(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_errorState, slim_char const *in_contentID, slim_char const *in_DRMSystemID, slim_char const *in_rightsIssuerURL);

/*!
	Generates a DRMMessageResult event and fires it a the DRM Agent object specified by in_instance.
	Corresponds to 7.6.1.1 of [OIPF]

	\param in_ctx oipf context
	\param in_instance instance of the DRM agent object to which the event is sent
	\param in_msgId the id of the message that this result is replying to
	\param in_resultMsg the result msg
	\param in_resultCode the result code, one of \ref OIPFDRMMessageResultEnum
*/
slim_int OIPFDRMAgent_GenerateDRMMessageResult(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char const *in_msgId, slim_char const *in_resultMsg, OIPFDRMMessageResultEnum in_resultCode);

/*!

	Generates a ContentPurchaseMessageReceived and fires it at the DRM agent object specified by in_instance.
	Corresponds to onContentPurchaseMessageReceived event as defined in 8.2.3.1 of [HbbTV].

	\param in_ctx oipf context
	\param in_instance instance of the DRM agent object to which the event is sent
	\param in_messageNb the value of message_nb from the SAS_async_msg() APDU
	\param in_messageBytes the contents of the message_bytes field of the same APDU
	\param in_DRMSystemID the URN of the DVB CASystemID that generated the message, usually of the form "urn:dvb:casystemdid:"
*/
slim_int OIPFDRMAgent_GenerateContentPurchaseMessageReceived(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_messageNb, slim_char const *in_messageBytes, slim_char const *in_DRMSystemID);

/*!
	Generates an onContentPurchase event and fires it at the DRM agent object specified by in_instance
	Corresponds to onContentPurchase event as defined in 8.2.3.1 of [HbbTV].

	\param in_ctx oipf context
	\param in_instance instance of the DRM agent object to which the event is sent
	\param in_cpEventID the event identifier as specified in 8.2.3.1, one of \ref OIPFDRMCPeventIDEnum
  	\param in_DRMSystemID the URN of the DVB CASystemID that generated the message, usually of the form "urn:dvb:casystemdid:"

	\return the result of sending the message, as defined in 8.2.3.1 of [HbbTV], one of \ref OIPFDRMCPResultEnum
*/
OIPFDRMCPResultEnum OIPFDRMAgent_GenerateContentPurchase(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFDRMCPeventIDEnum in_cpEventID, slim_char const *in_DRMSystemID);

/*!
@}
*/

SLIM_END_C_LINKAGE

#endif
