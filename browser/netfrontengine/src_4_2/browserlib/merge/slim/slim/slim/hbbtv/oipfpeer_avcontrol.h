#ifndef _OIPFPEER_LEGACY_H_
#define _OIPFPEER_LEGACY_H_

#ifdef __cplusplus
extern "C"
{
#endif

#include <slim/hbbtv/oipfpeer_types.h>
#include <slim/hbbtv/oipfpeer_oipfinstance.h>

/*!
\addtogroup oipfAvControl
@{
*/

/*! 
Updates the screen rectangle of the AV Control object for display in windowed mode. 
It is called when the width and height properties of the video broadcast object are changed.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - AV Control in this case
\param in_x new X coordinate of the video playback window, in platform coordinates
\param in_y new Y coordinate of the video playback window, in platform coordinates
\param in_width new width of the video playback window
\param in_height new height of the video playback window

\return SLIM_E_OK, or SLIM_E_GENERIC if an error occured
*/
slim_int OIPFAVControl_UpdateScreenRectanglePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_x, slim_int in_y, slim_int in_width, slim_int in_height);

/*!
Initializes the AV Control to point to a source specified by a URL or identifier which is unique to the platform/OITF.
This peer function is called on initially placing the AV control object on the page, in which the argument is the URL in the data attribute. 
After that, it is called whenever setSource is called on the AV control object. 
<ul>
<li>URL (originating from the data attribute of the object tag in the HTML source)</li>
<li>a Download identifier ([OIPF] 7.14.7)</li>
<li>future use: Recording, or CODAsset ([OIPF] 7.14.7)</li>
</ul>

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - AV Control in this case
\param in_sourceid the media source, which may be a URL or a download identifier according to ([OIPF] 7.14.7, 7.4.4.1 "id" Property of the Download class)

\return SLIM_E_OK, or SLIM_E_GENERIC if an error occured
*/
slim_int OIPFAVControl_SetSourcePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_sourceid);

/*! 
Queries the platform for the mimetype of AV content that is specified through \ref OIPFAVControl_SetSourcePeer 
in case an id value was specified as the source (as opposed to a URL). This function is required for implementing 7.14.7 of [OIPF] 
for setting the MIME type of the AV control object after setSource was called by the HbbTV application.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - AV Control in this case
\param in_sourceid specifies the source id whose mimetype needs to be determined
\param out_mimetype a pointer to an OIPFString allocated by \ref OIPF_AllocateString on the platform side

\see OIPFAVControl_SetSourcePeer for details on in_sourceid

\return SLIM_E_OK, or SLIM_E_GENERIC if an error occured
*/
slim_int OIPFAVControl_GetMimeTypeForIDPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_sourceid, OIPFString* out_mimetype);


/*! Triggers playback of the currently active data stream. This can be the stream specified 
by the data attribute originally or a new source specifed by \ref OIPFAVControl_SetSourcePeer
Corresponds to [CEA-2014-A] 5.7.1f 

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - AV Control in this case
\param in_speed playback speed as specified in [CEA-2014-A] 5.7.1f, 0 for pausing playback, see also \ref OIPFAVControl_GetNumPlaybackSpeedsPeer 
	and \ref OIPFAVControl_GetPlaybackSpeedForIndexPeer

\return SLIM_E_OK, or SLIM_E_GENERIC if an error occured
*/
slim_int OIPFAVControl_PlayPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_double in_speed);

/*! Stops playback OF the currently active data source. 

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - AV Control in this case

\return SLIM_E_OK if successful, SLIM_E_GENERIC otherwise
*/
slim_int OIPFAVControl_StopPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*! Seeks to the specified position specified in positive or negative milliseconds.
Corresponds to 5.7.1f of [CEA-2014-14]

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - AV Control in this case
\param in_pos position in milliseconds, negative values for seeking backwards

\return SLIM_E_OK, or SLIM_E_GENERIC if an error occured
*/
slim_int OIPFAVControl_SeekPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_pos);


/*! Gets the current playback position and duration of the media that is playing in the AV Control object 
Corresponds to the playPosition and playTime property of the AV Control object defined in 5.7.1.f of [CEA-2014-A]

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - AV Control in this case
\param out_curposition a pointer to a slim_int that carries the current position in milliseconds
\param out_totaltime a pointer to a slim_int that stores the total duration in milliseconds

\return SLIM_E_OK, or SLIM_E_GENERIC if the position or duration cannot be retrieved
*/
slim_int OIPFAVControl_GetPositionAndDurationPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int *out_curposition, slim_int *out_totaltime);

/*!
Gets the playState of the specified AV Control object.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video broadcast in this case - whose state is to be retrieved

\return one of \ref OIPFAVControlPlayStateEnum
*/
OIPFAVControlPlayStateEnum OIPFAVControl_GetPlayStatePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*! Retrieves the current error reason as defined in property error of 5.7.1f of [CEA-2014-A].
This function is only used in case \ref OIPFAVControl_GetPlayStatePeer returned \ref OIPF_AVCONTROL_PLAYSTATE_ERROR

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - video broadcast in this case - whose state is to be retrieved

\return one of \ref OIPFAVControlErrorEnum
*/
OIPFAVControlErrorEnum OIPFAVControl_GetErrorPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*!
Retrieves the current track and the number of total tracks for the current AV Control object.
Corresponds to nrTracks and currentTrackIndex peer 5.7.1f of [CEA-2014-A]
This function is also called when the HbbTV application calls next() or previous() 
on the AV Control object in order to get the current track and calculate the next or previous one,
then the browser calls \ref OIPFAVControl_ChangeTrackPeer.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - AV control in this case - whose state is to be retrieved
\param out_curtrack pointer to a slim_int that stores the current track
\param out_totaltracks pointer to a slim_int that stores the total number of tracks

\return SLIM_E_OK, or SLIM_E_GENERIC if the track properties cannot be retrieved
*/
slim_int OIPFAVControl_GetTrackPropertiesPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int *out_curtrack, slim_int *out_totaltracks);

/*!
Requests the platform to switch to the specified track for the specified AV control.
In combination with \ref OIPFAVControl_GetTrackPropertiesPeer corresponds to next(), previous() calls defined in 5.7.1f of [CEA-2014-14]

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - AV Control in this case - whose track is to be switched
\param in_track track number to be switched to

\return SLIM_E_OK, or SLIM_E_GENERIC if the track cannot be switched
*/
slim_int OIPFAVControl_ChangeTrackPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_track);

/*! Sets the volume on the specified AV control.
Corresponds to setVolume() defined in 5.7.1f of [CEA-2014-A]

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - AV Control in this case - whose volume is to be configured
\param in_volume the volume 

\return SLIM_E_OK if successful, or SLIM_E_GENERIC for failure - SLIM_E_OK will lead to a true value as return value of the corresponding JS function, error codes to a false value. 
*/
slim_int OIPFAVControl_SetVolumePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_volume);


/*! Retrieves the current relative playback speed of the specified AV Control.
Corresponds to speed property defined in 5.7.1f of [CEA-2014-4], e.g. 1 means "normal speed", 2 means twice as fast, etc.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - AV Control in this case - whose speed property is to be retrieved

\return the current playback speed
*/
slim_double OIPFAVControl_GetCurrentSpeedPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*! Tells the platform to switch the display of the specified video broadcast object to fullscreen. 
Completion of the fullscreen switch is required to be signalled through publishing an event for onFullScreenChange. 
See \ref OIPFAVControl_GenerateFullScreenChange for details on how this event can be sent to the browser.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - AVControl in this case
\param in_fullscreen slim_true for fullscreen, slim_false for windowed
*/
slim_int OIPFAVControl_SetFullScreenPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_bool in_fullscreen);


/*! Queries the platform for the number of available playback speeds.
Corresponds to the playSpeeds array property as defined in 7.14.3.1 of [OIPF].
Individual speeds will be retrieved using \ref OIPFAVControl_GetPlaybackSpeedForIndexPeer

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - AV Control in this case

\return the number of available playSpeeds.
*/
slim_int OIPFAVControl_GetNumPlaybackSpeedsPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

/*! Queries the platform for the playback speed specified by index.
Corresponds to the playSpeeds array property as defined in 7.14.3.1 of [OIPF].

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - AV Control in this case
\param in_index index into the list of playback speeds, ranges from 0 to the value returned by \ref OIPFAVControl_GetNumPlaybackSpeedsPeer

\returns the playSpeed at the specified index position ranging from zero to the return value of \ref OIPFAVControl_GetNumPlaybackSpeedsPeer minus 1
*/
slim_double OIPFAVControl_GetPlaybackSpeedForIndexPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_int in_index);

/*! Tells the platform to persist playback even after the browser calls \ref Oipf_DiscardOipfInstancePeer. 
The next subsequent call to \ref Oipf_CreateOipfInstancePeer synchronizes handles between browser and platform and allows the browser
to control the AV Control object after a page transition.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - AV Control in this case that should persist playback during a page transition
\param in_persist slim_true if AV control should persist playback during page transition, slim_false if it should not persist
*/
void OIPFAVControl_SetPersistAfterDiscardInstancePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_bool in_persist);


/*! Retrieves a list of available AV components as part of the currently selected media source.
Corresponds to the getComponents() function defined in 7.14.4 of [OIPF]

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - AV Control in this case
\param in_componentType type of the component (\ref OIPFComponentTypeEnum)

\return number of available AV components
*/
slim_int OIPFAVControl_GetNumAVComponentsPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType);

/*! Retrieves an AV component ID by index.

Corresponds to the getComponents() function defined in 7.14.4 of [OIPF]
As explained in the introduction to this module, we expect the platform to be able to identify AV components by a string reference type, 
similar to other string reference types as used in the [OIPF] specification for download IDs or similar. This function is meant to return
these string references item by item after the browser has called \ref OIPFAVControl_GetNumAVComponentsPeer to retrieve the total number
of AV Components. The out value of type \ref OIPFString needs to be allocated through \ref OIPF_AllocateString first. The strings 
passed may be used later for selecting or unselecting components (\ref OIPFAVControl_SelectComponentPeer, \ref OIPFAVControl_UnselectComponentPeer).

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - AV Control in this case
\param in_componentType type of the component (\ref OIPFComponentTypeEnum)
\param in_index the index ranging from 0 to the value returned by \ref OIPFAVControl_GetNumAVComponentsPeer minus 1
\param out_avComponentID a newly generated unique identifier to an AV component from the platform that can be used as an argument to \ref OIPFAVControl_SelectComponentPeer and is allocated through \ref OIPF_AllocateString

\return SLIM_E_OK, or SLIM_E_GENERIC if the AV component could not be retrieved
*/
slim_int OIPFAVControl_GetAVComponentIDByIndexPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType, slim_int in_index, OIPFString *out_avComponentID);

/*! Retrieves property information for an AV component specified by component ID 
Corresponds to the list of properties defined for an AV Component in 7.14.4.2.1 of [OIPF].

This peer function is called whenever the HbbTV application accesses one of the properties for the AV component specified by component ID.
If an \ref OIPFString is to be returned as part of the \ref uTOIPFAVComponentProperty data structure, it needs to be allocated by calling \ref OIPF_AllocateString.

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - AV Control in this case
\param in_AVComponentID specifies the component ID by string as returned by \ref OIPFAVControl_GetAVComponentIDByIndexPeer
\param inout_property a pointer to an \ref TOIPFAVComponentProperty that contains the property type that is requested, and is to be filled with the corresponding property information

\return SLIM_E_OK if the properties were filled, SLIM_E_GENERIC on error
*/
slim_int OIPFAVControl_GetPropertyForAVComponentIDPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char *in_AVComponentID, TOIPFAVComponentProperty *inout_property);

/*! Retrieves a list of AV component IDs which are currently selected.
Corresponds to getCurrentActiveComponents() of 7.14.4 [OIPF].

\see OIPFAVControl_GetNumAVComponentsPeer
\see OIPFAVControl_GetAVComponentIDByIndexPeer

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - AV Control in this case
\param in_componentType type of the component (\ref OIPFComponentTypeEnum)

\return number of active AV components
*/
slim_int OIPFAVControl_GetNumActiveAVComponentsPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType);


/*! Retrieves an active AV component ID by index. 
Corresponds to getCurrentActiveComponents() of 7.14.4 [OIPF].

\see OIPFAVControl_GetNumAVComponentsPeer
\see OIPFAVControl_GetAVComponentIDByIndexPeer

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - AV Control in this case
\param in_componentType type of the component (\ref OIPFComponentTypeEnum)
\param in_index the index ranging from 0 to the value returned by \ref OIPFAVControl_GetNumActiveAVComponentsPeer minus 1
\param out_avComponentID a unique identifier to an AV component from the platform that can be used as an argument to \ref OIPFAVControl_SelectComponentPeer and is allocated through \ref OIPF_AllocateString

\return SLIM_E_OK, or SLIM_E_GENERIC if active AV component could not be retrieved
*/
slim_int OIPFAVControl_GetActiveAVComponentIDByIndexPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, OIPFComponentTypeEnum in_componentType, slim_int in_index, OIPFString* out_avComponentID);

/*! Selects an AV component specified by AV component ID. 
Corresponds to selectComponent() as defined in 7.14.4 of [OIPF].

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the OIPF object - AV Control in this case
\param in_componentID a unique identifier to an AV component that the platform can recognize and as returned by \ref OIPFAVControl_GetAVComponentIDByIndexPeer

\return SLIM_E_OK if the component was selected successfully, SLIM_E_GENERIC otherwise
*/
slim_int OIPFAVControl_SelectComponentPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_componentID);

/*! Selects an AV component specified by AV component ID. 
Corresponds to unselectComponent() as defined in 7.14.4 of [OIPF].

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - AV Control in this case
\param in_componentID a unique identifier to an AV component that the platform can recognize and as returned by \ref OIPFAVControl_GetAVComponentIDByIndexPeer

\return SLIM_E_OK if the component was selected successfully, SLIM_E_GENERIC otherwise
*/
slim_int OIPFAVControl_UnselectComponentPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_componentID);

/*! Retrieves the fullscreen property of the AV Control object.
Corresponds to the fullscreen property as defined in 5.7.1.g of [CEA-2014-A] 

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - AV Control in this case

\return slim_true if in fullscreen mode, slim_false otherwise
*/
slim_bool OIPFAVControl_GetFullScreenPeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance);

#ifdef STB_PATCHES_HBBTV_QUEUE
/*! Reports the queueing of a stream for the given AVControl object. 
Corresponds to the queue method as defined in Annex.2.5 of [HbbTV] 

In this peer function the pre-buffering of the given url can be triggered before the current playing video is finished..

\param in_ctx the global user-specified context object
\param in_instance pointer to the instance of the oipf object - AV Control in this case
\param in_url url address of the queued stream
\param in_added true if the url was added to the queue, and false if it was deleted from the queue

\note in_url may be null in which case any pre-buffering should be canceled

\return slim_true if pre-buffering is possible or if it was stopped, slim_false otherwise
*/
slim_int OIPFAVControl_QueuePeer(TOIPFContext in_ctx, TOIPFInstanceID *in_instance, slim_char* in_url, slim_bool in_added);
#endif /*STB_PATCHES_HBBTV_QUEUE*/

/*!
@}
*/

#ifdef __cplusplus
}
#endif /* __cplusplus */


#endif /* _OIPFPEER_LEGACY_H_ */
