#ifndef _OIPFPEER_VIDEOBROADCAST_H_
#define _OIPFPEER_VIDEOBROADCAST_H_

#include <slim/hbbtv/oipfpeer_types.h>
#include <slim/hbbtv/oipfpeer_oipfinstance.h>
#include <slim/slim.h>

#ifdef __cplusplus
extern "C"
{
#endif

/*!
	\addtogroup videoBroadcast
	@{
*/

/*! 
Updates the screen rectangle of the video broadcast object for display in windowed mode. 
It is called when the width and height properties of the video broadcast object are changed.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video broadcast in this case
\param in_x new X coordinate of the video playback window, in platform coordinates
\param in_y new Y coordinate of the video playback window, in platform coordinates
\param in_width new width of the video playback window
\param in_height new height of the video playback window

\return SLIM_E_OK, or SLIM_E_GENERIC if an error occurred
*/ 
slim_int OIPFVideoBroadcast_UpdateScreenRectanglePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height);

/*! Tells the platform to switch the display of the specified video broadcast object to full screen. 

Completion of the full screen switch is required to be signaled through publishing an event for onFullScreenChange. 
See \ref OIPFVideoBroadcast_GenerateFullScreenChange for details on how this event can be sent to the browser.

Corresponds to the function setFullScreen as defined in 7.13.1.3 of [OIPF].

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video broadcast in this case
\param in_fullscreen slim_true for fullscreen, slim_false for windowed

*/
void OIPFVideoBroadcast_SetFullScreenPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_bool in_fullscreen);

/*! Retrieves the current fullscreen status of the video broadcast object. 
Corresponds to the fullScreen property as defined in 7.13.1.2 of [OIPF].

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video broadcast in this case
*/
slim_bool OIPFVideoBroadcast_GetFullScreenPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
Gets the playState of the specified Video Broadcast object.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video broadcast in this case - whose state is to be retrieved

\return one of \ref OIPFVideoBroadCastPlaystateEnum
*/
OIPFVideoBroadCastPlaystateEnum OIPFVideoBroadcast_GetPlayStatePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
Requests the platform to create a channel by mapping a list of channel parameters in_dsd and in_sid into a ccid, a unique identifier for a channel, 
that can be used as an argument to  \ref OIPFVideoBroadcast_SetChannelPeer
Corresponds to 7.13.1.3 of [OIPF]:
<pre>Channel createChannelObject( Integer idType, String dsd, Integer sid )</pre>
This function is only called if the browser already ensured that idType is ID_DVB_SI_DIRECT. 

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video broadcast in this case
\param in_dsd delivery system descriptor
\param in_sid service ID
\param out_ccid a newly created string identifier from the platform for the channel specified by in_dsd and in_sid, allocated through \ref OIPF_AllocateString

\return SLIM_E_OK, or SLIM_E_GENERIC if channel cannot be created
*/
slim_int OIPFVideoBroadcast_CreateChannelCCIDDirectPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_dsd, slim_int in_sid, OIPFString *out_ccid);

/*!
Requests the platform  to create a channel by mapping a list of channel parameters into a ccid, a unique identifier for a channel, 
that can be used as an argument to  \ref OIPFVideoBroadcast_SetChannelPeer

Corresponds to 7.13.1.3 of [OIPF]:
<pre>Channel createChannelObject( Integer idType, Integer onid, Integer tsid, Integer sid, Integer sourceId, String ipBroadcastID )</pre>

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video broadcast in this case
\param in_idType of the channel or -1 if not specified, use one of \ref OIPFChannelIDEnum
\param in_onid of the channel or -1 if not specified
\param in_tsid of the channel or -1 if not specified
\param in_sid of the channel or -1 if not specified
\param in_sourceId of the channel or -1 if not specified
\param in_ipBroadcastID DVB textual service identifier of the IP broadcast service or slim_nil if not specified.
\param out_ccid a newly created string identifier from the platform denoting the channel specified by in_dsd and in_sid, allocated through \ref OIPF_AllocateString

\return SLIM_E_OK, or SLIM_E_GENERIC if channel could not be created
*/
slim_int OIPFVideoBroadcast_CreateChannelCCIDPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_idType, slim_int in_onid, slim_int in_tsid, slim_int in_sid, slim_int in_sourceId, slim_char* in_ipBroadcastID, OIPFString* out_ccid);

/*! different methods for setting a channel */
typedef enum OIPFSetChannelMethodEnum_ {
	OIPF_SETCHANNEL_BINDCURRENT = 0, /*!< bind to currently tuned channel */
	OIPF_SETCHANNEL_NEXT = 1, /*!< switch to next */
	OIPF_SETCHANNEL_PREVIOUS = 2, /*!< switch to previous */
	OIPF_SETCHANNEL_SPECIFIC = 3  /*!< switch to channel as specified by channel structure */
} OIPFSetChannelMethodEnum;

#ifdef STB_PATCHES_225
/*! Tells the platform to tune to a channel specified by OipfSetChannelMethod and in_ccid.
This function corresponds to the [OIPF] section 7.13.1.3 methods for tuning:
<ul>
<li>bindToCurrentChannel()</li>
<li>previousChannel()</li>
<li>nextChannel()</li>
<li>setChannel( Channel channel, Boolean trickplay, String contentAccessDescriptorURL )</li>
<li>setChannel( null, Boolean trickplay, String contentAccessDescriptorURL )</li>
<li>setChannel( null )</li>
</ul>
The result of tuning is to be provided asynchronously and will trigger onChangelChangeError or onChannelChangeSucceeded on the JavaScript side.
The platform has to publish an event to the browser by specifying the TOIPFInstanceID which is passed in here as in_instance. Please refer to the event injection API for more details. TBD.

  \param in_ctx the global user-specified context object
  \param in_instance pointer to the instance of the oipf object - video broadcast in this case - that is required to change the channel
  \param in_method the method for tuning, one of \ref OIPFSetChannelMethodEnum
  \param in_ccid the ccId of the channel to be tuned to, only used if in_method equals OIPF_SETCHANNEL_SPECIFIC. <br/ >
		May even be slim_nil if in_method==OIPF_SETCHANNEL_SPECIFIC in case of setChannel(null). In this case 
		an application can transition to broadcast-independend and platform is supposed to send a ChannelChangeSucceeded-event
		with slim_nil as channel object. (see 6.2.2.6 of [HbbTV])
		\param in_trickplay if equal slim_true, tells the platform to prepare resource for trickplay
		\param in_contentAccessDescriptorURL url of an optional contentAccessDescriptor
		\param in_offset: a positive value in seconds, for seeking to a time in the past w.r.t the live broadcast.
		
*/
#else /* STB_PATCHES_225 */
/*! Tells the platform to tune to a channel specified by OipfSetChannelMethod and in_ccid.
This function corresponds to the [OIPF] section 7.13.1.3 methods for tuning:
<ul>
<li>bindToCurrentChannel()</li>
<li>previousChannel()</li>
<li>nextChannel()</li>
<li>setChannel( Channel channel, Boolean trickplay, String contentAccessDescriptorURL )</li>
</ul>
The result of tuning is to be provided asynchronously and will trigger onChangelChangeError or onChannelChangeSucceeded on the JavaScript side.
The platform has to publish an event to the browser by specifying the TOIPFInstanceID which is passed in here as in_instance. Please refer to the event injection API for more details. TBD.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video broadcast in this case - that is required to change the channel
\param in_method the method for tuning, one of \ref OIPFSetChannelMethodEnum
\param in_ccid the ccId of the channel to be tuned to, only used if in_method equals OIPF_SETCHANNEL_SPECIFIC
\param in_trickplay if equal slim_true, tells the platform to prepare resource for trickplay
\param in_contentAccessDescriptorURL url of an optional contentAccessDescriptor
\param in_offset: a positive value in seconds, for seeking to a time in the past w.r.t the live broadcast.

*/
#endif /* STB_PATCHES_225 */

void OIPFVideoBroadcast_SetChannelPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFSetChannelMethodEnum in_method, 
				slim_char* in_ccid, slim_bool in_trickplay, slim_char *in_contentAccessDescriptorURL, slim_int in_offset);


/*! Retrieves the current channel of the specified video/broadcast object.
Corresponds to the currentChannel property as defined in 7.13.7.1 of [OIPF].

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video broadcast in this case - that is required to change the channel
\param out_ccID the platform unique id of the current channel, so that it can be used as the in_ccID argument for \ref OIPFVideoBroadcast_SetChannelPeer

\return SLIM_E_OK, or SLIM_E_GENERIC if channel could not be retrieved
*/
slim_int OIPFVideoBroadcast_GetCurrentChannelPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFString *out_ccID);

/*! 
Tells the platform to stop the tuner, according to A.2.4.1 of [HbbTv]

The platform needs to publish an event to the browser for the change of the playState resulting from this call. 
I.e. when the tuner has reached the "stopped" state, value 3, of Table 21, [HbbTV], 
OIPFVideoBroadcast_GeneratePlayStateChange needs to be called with the appropirate parameters.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video broadcast in this case - that was requested to stop
*/
void OIPFVideoBroadcast_StopPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*! 
Tells the platform to release the tuner, according to A.2.4.1 of [HbbTv]

The platform needs to publish an event to the browser for the change of the playState resulting from this call. 
I.e. when the tuner has reached the "unrealized" state, value 0, of Table 21, [HbbTV], 
OIPFVideoBroadcast_GeneratePlayStateChange needs to be called with the appropirate parameters.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video broadcast in this case - that was released by the HbbTV application
*/
void OIPFVideoBroadcast_ReleasePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*! Queries the platform for the volume level of the specified video broadcast object.
\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video broadcast in this case

\return volume level in the range from 0-100
*/
slim_int OIPFVideoBroadcast_GetVolumePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*! Tells the platform to set the volume level of the specified video broadcast object to the value specified by in_volume

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video broadcast in this case
\param in_volume volume level ranging from 0-100

\return SLIM_E_OK if successful, or SLIM_E_GENERIC for failure - SLIM_E_OK will lead to a true value as return value of the corresponding JS function, error codes to a false value. 
*/
slim_int OIPFVideoBroadcast_SetVolumePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_volume);

/*! 
Retrieves the number of available EIT programmes for the specified video broadcast object on the current channel.
Corresponds to 7.13.3 of OIPF, programmes property. When this property is read, the browser calls this function first, 
then loops through \ref OIPFProgrammeCollection_GetProgrammeIDByIndexPeer from 0 to the number of programmes returned from this function, minus 1

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video broadcast in this case

\return the number of programmes
*/
slim_int OIPFProgrammeCollection_GetNumProgrammesPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
Retrieves a single programme's unique identifier specified by the in_index.
A programme ID as returned by this function is a platform-unique identifier for a program, as defined in 7.16.2.2 "programmeID" of [OIPF]

This function is called n times, given that n is the number of programmes as returned by \ref OIPFProgrammeCollection_GetNumProgrammesPeer

Corresponds to 7.13.3 of OIPF, programmes property. 

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video broadcast in this case
\param in_index the specified index, ranging from 0 to \ref OIPFProgrammeCollection_GetNumProgrammesPeer minus 1
\param out_programmeid the programme identifier to be filled in by the platform, allocate with \ref OIPF_AllocateString

\return SLIM_E_OK on success, SLIM_E_GENERIC otherwise
*/
slim_int OIPFProgrammeCollection_GetProgrammeIDByIndexPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_index, OIPFString *out_programmeid);

/*!
Requests the platform to fill in property information on the Programme specified by the parameter in_programmeid, 
The inout_property structure is zero initialized, except for the fPropertyType member that identifies the property to be retrieved.
Platform only needs to fill relevant values.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video broadcast in this case
\param in_programmeid channel ID as returned by \ref OIPFProgrammeCollection_GetProgrammeIDByIndexPeer
\param inout_property pointer to a \ref TOIPFProgrammeProperty that is to be filled, fPropertyType indicates which property value is requested, 
fPropertyValue stores the retrieved value, OIPFString members need to be allocated by \ref OIPF_AllocateString .
When retrieving the PROGRAMME_PROPERTY_PARENTALRATINGCOLLECTIONID, the platform needs to fill in a string allocated through \ref OIPF_AllocateString that referes to a 
parental rating collection id - i.e. an id that can be used as an argument to \ref OIPFParentalRatingCollection_GetNumRatingsForIDPeer and \ref OIPFParentalRatingCollection_GetRatingForIDIndexPeer.

\return SLIM_E_OK if info was successfully filled, or SLIM_E_GENERIC on failure
*/
slim_int OIPFProgramme_GetPropertyForIDPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_programmeid, TOIPFProgrammeProperty *inout_property);

/*! Retrieves a list of available AV components as part of the currently selected media source.
Corresponds to the getComponents() function defined in 7.13.4.1.2 of [OIPF]

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video/broadcast in this case
\param in_componentType type of the component (\ref OIPFComponentTypeEnum)

\return number of available AV components
*/
slim_int OIPFVideoBroadcast_GetNumAVComponentsPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType);

/*! Retrieves an AV component ID by index.

Corresponds to the getComponents() function defined in 7.13.4.1.2 of [OIPF]
As explained in the introduction to this module, we expect the platform to be able to identify AV components by a string reference type, 
similar to other string reference types as used in the [OIPF] specification for download IDs or similar. This function is meant to return
these string references item by item after the browser has called \ref OIPFVideoBroadcast_GetNumAVComponentsPeer to retrieve the total number
of AV Components. The out value of type \ref OIPFString needs to be allocated through \ref OIPF_AllocateString first. The strings 
that are passed back in the out value will later be used for selecting or unselecting components 
(\ref OIPFVideoBroadcast_SelectComponentPeer, \ref OIPFVideoBroadcast_UnselectComponentPeer).

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video/broadcast in this case
\param in_componentType type of the component (\ref OIPFComponentTypeEnum)
\param in_index the index ranging from 0 to the value returned by \ref OIPFVideoBroadcast_GetNumAVComponentsPeer minus 1
\param out_avComponentID a unique identifier for an AV component from the platform that can be used as an argument to \ref OIPFVideoBroadcast_SelectComponentPeer and is allocated through \ref OIPF_AllocateString

\return SLIM_E_OK, or SLIM_E_GENERIC on failure
*/
slim_int OIPFVideoBroadcast_GetAVComponentIDByIndexPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType, slim_int in_index, OIPFString *out_avComponentID);

/*! Retrieves property information for an AV component specified by component ID 
Corresponds to the list of properties defined for an AV Component in 7.13.4.2 of [OIPF].

This peer function is called whenever the HbbTV application accesses one of the properties for the AV component specified by component ID.
If an \ref OIPFString is to be returned as part of the \ref uTOIPFAVComponentProperty data structure, it needs to be allocated by calling \ref OIPF_AllocateString.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video broadcast in this case
\param in_AVComponentID specifies the component ID by string as returned by \ref OIPFVideoBroadcast_GetAVComponentIDByIndexPeer
\param inout_property a pointer to an \ref TOIPFAVComponentProperty that contains the property type that is requested, and is to be filled with the corresponding property information

\return SLIM_E_OK if the properties were filled, SLIM_E_GENERIC on error
*/
slim_int OIPFVideoBroadcast_GetPropertyForAVComponentIDPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_AVComponentID, TOIPFAVComponentProperty *inout_property);

/*! Retrieves a list of AV component IDs which are currently selected.
Corresponds to getCurrentActiveComponents() of 7.14.4 [OIPF].

\see OIPFVideoBroadcast_GetNumAVComponentsPeer
\see OIPFVideoBroadcast_GetAVComponentIDByIndexPeer

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video/broadcast in this case
\param in_componentType type of the component (\ref OIPFComponentTypeEnum)

\return number of active AV components
*/
slim_int OIPFVideoBroadcast_GetNumActiveAVComponentsPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType);


/*! Retrieves an active AV component ID by index. 
Corresponds to getCurrentActiveComponents() of 7.14.4 [OIPF].

\see OIPFVideoBroadcast_GetNumAVComponentsPeer
\see OIPFVideoBroadcast_GetAVComponentIDByIndexPeer

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video/broadcast in this case
\param in_componentType type of the component (\ref OIPFComponentTypeEnum)
\param in_index the index ranging from 0 to the value returned by \ref OIPFVideoBroadcast_GetNumActiveAVComponentsPeer minus 1
\param out_avComponentID a unique identifier to an AV component that can be used as an argument to \ref OIPFVideoBroadcast_SelectComponentPeer and is allocated through \ref OIPF_AllocateString

\return SLIM_E_OK, or SLIM_E_GENERIC if the active component cannot be retrieved
*/
slim_int OIPFVideoBroadcast_GetActiveAVComponentIDByIndexPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType, slim_int in_index, OIPFString *out_avComponentID);

/*! Selects an AV component specified by AV component ID. 
Corresponds to selectComponent() as defined in 7.13.4.1.2 of [OIPF].

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the OIPF object - video/broadcast in this case
\param in_componentID a unique identifier to an AV component that the platform can recognize and as returned by \ref OIPFVideoBroadcast_GetAVComponentIDByIndexPeer

\return SLIM_E_OK if the component was selected successfully, SLIM_E_GENERIC otherwise
*/
slim_int OIPFVideoBroadcast_SelectComponentPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_componentID);

/*! Unselects an AV component specified by AV component ID. 
Corresponds to selectComponent() as defined in 7.13.4.1.2 of [OIPF].

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video/broadcast in this case
\param in_componentID a unique identifier to an AV component that the platform can recognize and as returned by \ref OIPFVideoBroadcast_GetAVComponentIDByIndexPeer

\return SLIM_E_OK if the component was selected successfully, SLIM_E_GENERIC otherwise
*/
slim_int OIPFVideoBroadcast_UnselectComponentPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_componentID);

/*! Return the state of the OITP's timeshift and recordNow functionality for the channel shown in the
video/broadcast object.
This function is part of 7.13.2 Extensions to video/broadcast for recording and time-shift.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object
\return the state of the OITP's timeshift and recordNow functionality for the channel shown in the video/broadcast object, one of \ref OIPFVideoBroadcastRecordingStateEnum
*/
OIPFVideoBroadcastRecordingStateEnum OIPFVideoBroadcast_GetRecordingStatePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*! Return the playback position, specified as the positive offset of the live broadcast in seconds,
in the currently rendered (timeshifted) broadcast.
This function is part of 7.13.2 Extensions to video/broadcast for recording and time-shift.
Corresponds to the playbackOffset property defined in 7.13.2.2 of [OIPF].

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object
\return playback position, specified as the positive offset of the live broadcast in seconds.
*/
slim_int OIPFVideoBroadcast_GetPlaybackOffsetPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);


/*! Return the maximum playback offset, in seconds of the live boradcast, if the maximum offset is
unknown, the value of this shall be -1.
This function is part of 7.13.2 Extensions to video/broadcast for recording and time-shift.
Corresponds to the maxOffset property defined in 7.13.2.2 of [OIPF].

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object
\return the maximum playback offset, in seconds of the live broadcast.
*/
slim_int OIPFVideoBroadcast_GetMaxOffsetPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*! Return the current playback position of the media, measured in milliseconds from the start of
the time-shift buffer.
This function is part of 7.13.2 Extensions to video/broadcast for recording and time-shift.
Corresponds to the playPosition property defined in 7.13.2.2 of [OIPF].

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object
\return the current playback position of the media, in milliseconds from the start of the time-shift buffer.
*/
slim_int OIPFVideoBroadcast_GetPlayPostionPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*! Return the current play speed of the media, as a float value.
This function is part of 7.13.2 Extensions to video/broadcast for recording and time-shift.
Corresponds to the playSpeed property defined in 7.13.2.2 of [OIPF].

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object
\return the current play speed of the media.
*/
slim_double OIPFVideoBroadcast_GetPlaySpeedPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

#ifdef SLIM_CONFIG_USE_HBBTV_ERRATA
/*! Return the timeShiftSynchronised property as a boolean value
Corresponds to the timeShiftSynchronised property as defined in ???

  \param in_ctx the global user-specified context object
  \param in_instance pointer to the instance of the oipf object
  
	\return slim_true when a terminal can maintain synchronization between applications and the A/V components of a service, slim_false otherwise
*/
slim_bool OIPFVideoBroadcast_GetTimeShiftSynchronisedPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);
#endif
/*! Queries the platform for the number of available playback speeds.
This function is part of 7.13.2 Extensions to video/broadcast for recording and time-shift.
Corresponds to the playSpeeds array property defined in 7.13.2.2 of [OIPF].
Individual speeds will be retrieved using \ref OIPFVideoBroadcast_GetPlaySpeedForIndexPeer

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video/broadcast in this case
\return the number of available playSpeeds.
*/
slim_int OIPFVideoBroadcast_GetNumPlaySpeedsPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*! Queries the platform for the playback speed specified by index.
Corresponds to the playSpeeds array property defined in 7.13.2.2 of [OIPF].

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video/broadcast in this case
\param in_index index into the list of playback speeds, ranges from 0 to the value returned by \ref OIPFVideoBroadcast_GetNumPlaySpeedsPeer

\returns the playSpeed at the specified index position, ranging from zero to the return value of \ref OIPFVideoBroadcast_GetNumPlaySpeedsPeer minus 1
*/
slim_double OIPFVideoBroadcast_GetPlaySpeedForIndexPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_index);

/*! Starts recording the broadcast currently rendered in the video/broadcast object. If the OITF has 
buffered the broadcast content, the recording starts from the current playback position in the buffer,
otherwise start recording the broadcast stream as soon as possible after the recording resources 
have been acquired. 
This function is part of 7.13.2 Extensions to video/broadcast for recording and time-shift.
Corresponds to the recordNow function as defined in 7.13.2.3 of [OIPF].

The platform is required to inform the browser about the success or failure of the operation through the Event Injection API. 
In this case, the platform needs to call \ref OIPFVideoBroadcast_GenerateRecordingEvent in order to inject an event
that informs the browser about the progress of the recording operation.

According to Figure 12 in 7.13.2 of [OIPF], recordNow can be called multiple times from the HbbTV application. (lower right hand side of the figure).
In this case, the browser will call this peer function again and expects the platform to transition the recording's 
state to \ref OIPF_VIDEOBROADCAST_RECORDING_UPDATED and generate the corresponding event.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object
\param in_duration the minimum duration of the recording in seconds, a value of -1 indicates that the
recording should continue until OIPFVideoBroadcast_stopRecording() is called, storage is exhausted,
or an error occurs.
\param out_recordingID a recording id, a unique string id from the platform to identify the recording, which can be used for \ref OIPFAVControl_SetSourcePeer

\return SLIM_E_OK, or SLIM_E_GENERIC if the argument is not accepted, as described in 7.13.2.3 of [OIPF], which will result in returning and "undefined" value on the JavaScript side
*/
slim_int OIPFVideoBroadcast_RecordNowPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_duration, OIPFString* out_recordingID);

/*! Stop the current recording.
This function is part of 7.13.2 Extensions to video/broadcast for recording and time-shift and still subject to change.
Corresponds to the stopRecording function as defined in 7.13.2.3 of [OIPF].

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object
*/
void OIPFVideoBroadcast_StopRecordingPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*! Start time-shift, recording the broadcast that is currently being rendered live in the video/broadcast object.
This function is part of 7.13.2 Extensions to video/broadcast for recording and time-shift.
Corresponds to the pause function as defined in 7.13.2.3 of [OIPF].

This function should not be synchronously blocking the browser by taking long to return. 

According to [OIPF], the result of this operation can be determined by the HbbTV application through the onPlaySpeedChangedEvent. 
This is why the platform is required to inform about the result through \ref OIPFVideoBroadcast_GeneratePlaySpeedChanged 
with a value of 0 for successful pausing, or a positive value if playback was not paused/time-shift not activated.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object

\return slim_true if trick play is supported, slim_false if it is not supported.
*/
slim_bool OIPFVideoBroadcast_PausePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*! Resume playback of a time-shifted programme. 
This function is part of 7.13.2 Extensions to video/broadcast for recording and time-shift.
Corresponds to the resume function as defined in 7.13.2.3 of [OIPF]

This function should not be synchronously blocking the browser by taking long to return. 

According to [OIPF], the result of this operation can be determined by the HbbTV application through the onPlaySpeedChangedEvent. 
This is why the platform is required to inform about the result through \ref OIPFVideoBroadcast_GeneratePlaySpeedChanged.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object

\return slim_false if there was no playback to resume or trick play not supported, slim_true if continuing playback is supported
*/
slim_bool OIPFVideoBroadcast_ResumePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*! Set the playback speed of the timeshifted broadcast to the value in_speed. 
This function is part of 7.13.2 Extensions to video/broadcast for recording and time-shift and still subject to change.
Corresponds to the setSpeed function as defined in 7.13.2.3 of [OIPF].

Behavior of the platform when this function is called is defined in 7.13.2.3 [OIPF].

The platform is required to asynchronously notify the browser of the success of the operation through injecting a playSpeedChanged event.
This is done through the \ref OIPFVideoBroadcast_GeneratePlaySpeedChanged. 

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object
\param in_speed the desired playback speed, the HbbTV application should chose one of the playSpeeds values 
       as returned by \ref OIPFVideoBroadcast_GetPlaySpeedForIndexPeer

\return slim_false if the video/broadcast object is not currently playing back a time-shifted channel, slim_true if the speed can be changed.
*/
slim_bool OIPFVideoBroadcast_SetSpeedPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_double in_speed);


/*! Sets the playback position of the time-shift broadcast that is being rendered in the video/broadcast to the position
specified by the offset and the reference point
Playback is resumed if the new position equals the end of the time-shift buffer.
This function is part of 7.13.2 Extensions to video/broadcast for recording and time-shift and still subject to change.
Corresponds to the Seek function as defined in 7.13.2.3 of [OIPF].

The return value only validates the argument and does not directly indicate success of the seeking. 
This function should not be synchronously blocking and return control the browser as quickly as possible, 
executing the actual seek in the background. 

The platform is required to indicate the outcome of the operation through \ref OIPFVideoBroadcast_GeneratePlaySpeedChanged.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object
\param in_offset the offset from the reference position in seconds
\param in_reference the reference point from which the offset shall be measured, one of \ref OIPFVideoBroadcastSeekOriginEnum

\return seek result, return true if the playback position is a valid position to seek to, false otherwise
*/
slim_bool OIPFVideoBroadcast_SeekPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_offset, OIPFVideoBroadcastSeekOriginEnum in_reference);

/*! Stop recording the broadcast that is currently being rendered in time-shift mode.
Release all resources that were used to support time-shifted rendering of the broadcast.
This function is part of 7.13.2 Extensions to video/broadcast for recording and time-shift.
Corresponds to the stopTimeshift function as defined in 7.13.2.3 of [OIPF].

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object
\return slim_true if there was a time-shifted playback which was stopped and whose resources were released, slim_false if ignored.
*/
slim_bool OIPFVideoBroadcast_StopTimeshiftPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*! Tells the platform to activate or deactivate DSM-CC Stream event filtering for an event specified by name.
Corresponds to 8.2.1.1 [HbbTV].

This function is called when the browser executes the JavaScript function addStreamEventListener (in_enable = slim_true) or removeStreamEventListener (in_enable = slim_false).

The platform is required to generated stream events and inject them to the browser through \ref OIPFVideoBroadcast_GenerateStreamEvent 
if and only if a stream event is selected for filtering using this function and the event by the same name occurs in the DVB stream.

The platform should not generate stream events if no events are selected for filtering.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object
\param in_targetUrl The URL of the DSM-CC StreamEvent object or the event description file describing the event.
\param in_eventName the name of the event to be filtered for
\param in_enable slim_true if addStreamEventListener was called, slim_false for the opposite case

\return SLIM_E_OK if filtering for this event was enabled, SLIM_E_GENERIC on failure to activate such filtering
*/
slim_int OIPFVideoBroadcast_SetStreamEventFilterPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_targetUrl, slim_char *in_eventName, slim_bool in_enable);

/*!
@}
*/


#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /*__OIPFPEER_VIDEOBROADCAST_H__*/
