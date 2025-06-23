/* ******************************************************************************
 *           Copyright (c) 2006       : NDS - News Digital Systems             	*
 *                                                                             	*
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              	*
 ********************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       	*
 * without whose prior written permission its contents must not be published,  	*
 * adapted or reproduced in any form or disclosed or issued to any third party.	*
 ********************************************************************************
 *                                                                             	*
 *  Project Name        :  VMEngine                                            	*
 *  Task/Module Name    :  com.nds.epg.si.service								*
 *  File Name           :  StreamEvent.java    									*
 *  Author              :  Santosh K	                                    	*
 *  Originated          :									                  	*
 *                                                                             	*
 *  Description         :  Interface to deal with various SI module	          	*
 *                      :                                                      	*
 *                                                                             	*
 ********************************************************************************
 *                                                                             	*
 *  Last Modification  (Ref. PVCS for Modification History)                    	*
 *  -------------------------------------------------------                    	*
 *                                                                             	*
 ****************************************************************************** */

package com.nds.epg.stream;

import com.nds.epg.appbase.InvalidParameterException;
import com.nds.epg.si.event.EventLocator;
import com.nds.epg.si.service.Service;
import com.nds.epg.si.service.ServiceLocator;
import com.nds.epg.si.event.Event;

/**
 * <code>Stream</code> provides an interface to operate on the currently playing
 * program content. The content is an {@link com.nds.epg.si.event.Event} which
 * could either be a playback event, a live viewing or a review buffer playback
 * event. Application requests the system to tune to a live or recorded program
 * through
 * {@link com.nds.epg.stream.StreamManager#tune(com.nds.epg.appbase.Locator)} or
 * {@link com.nds.epg.stream.StreamManager#playback(com.nds.epg.xtvsi.XTVEventLocator, int)}
 * Once a tune or playback operation is successful, Application will receive a
 * new STREAM_STARTED notification through
 * {@link com.nds.epg.stream.StreamStateListener}. Application can subsequently
 * call {@link com.nds.epg.stream.StreamManager#getStream} to get the currently
 * decoding Stream.
 */
public interface Stream {

	/**
	 * Sets the Event's current playback speed. This method is asynchronous and
	 * the status is notified on completion through
	 * 
	 * {@link com.nds.epg.stream.StreamSpeedListener}
	 * 
	 * @param streamSpeed
	 *            the playback speed. The speed is specified in values of 1/1000
	 *            of normal speed. For example: 1000 = normal speed, -2000 =
	 *            rewind at x2 speed.
	 * @throws StreamException
	 *             if the operation failed or stream speed is invalid
	 */
	public abstract void setSpeed(int streamSpeed)
			throws InvalidParameterException, StreamException;

	/**
	 * Gets the current playback speed of the Event
	 * 
	 * @return the playback speed
	 * @throws StreamException
	 *             if the get operation failed
	 */
	public abstract int getSpeed() throws StreamException;

	/**
	 * Stops the playback or live viewing of the event currently being shown.
	 * Note : the action taken is dependent on the type of the stream, i.e
	 * playback/live/RB. In RB mode, after stop, application should call
	 * catchLive(...) for continuing with LIVE signal. This method is
	 * asynchronous and the status is notified on completion through
	 * {@link com.nds.epg.stream.StreamStateListener}
	 * 
	 * 
	 * @throws StreamException
	 *             when unable to stop the streaming
	 */
	public abstract void stop() throws StreamException;

	/**
	 * This interface sets the video stop mode for the current decoder stream.
	 * Video mode will be applied only when the next stream transition is
	 * initiated by the application. The video mode is set when the current
	 * decoding stream is stopped for the new transition.The next transtion
	 * request can be for stopping the stream , starting new live or playback.
	 * This interface does not support the video mode to be set on disabling PVR
	 * functionality request.
	 * 
	 * @param videoStopMode
	 *            video stop mode, either VIDEO_STOP_MODE_FREEZE,
	 *            VIDEO_STOP_MODE_BLACK or VIDEO_STOP_MODE_DEFAULT.
	 *            {@link com.nds.epg.stream.StreamManager}
	 */
	public abstract void setVideoStopMode(int videoStopMode)
			throws IllegalArgumentException, StreamException;

	/**
	 * Sets the current playback position in the stream. This method is
	 * asynchronous and the status is notified on completion through
	 * {@link com.nds.epg.stream.StreamPositionListener}
	 * 
	 * @param positionOrigin
	 *            the reference from which the positionOffset needs to be set
	 * @see com.nds.epg.stream.StreamPositionOrigin
	 * @param positionOffset
	 *            duration in millisecs from the positionOrigin
	 * @throws InvalidParameterException
	 *             if offset or the position is invalid
	 * @throws StreamException
	 *             if the operation failed or if context swap is in progress
	 */
	public abstract void setPosition(int positionOrigin, int positionOffset)
			throws InvalidParameterException, StreamException;

	/**
	 * Returns the streaming position from the beginning
	 * 
	 * @deprecated continue to use this api for all functionalities except ott restart
	 * 			   deprecated as per design. new api {@link #int getPosition(int positionOrigin)}		
	 * @return the duration in millisecs from the beginning
	 * @throws StreamException
	 *             when unable to get the stream position or if context swap is
	 *             in progress
	 */
	public abstract int getPosition() throws StreamException;

	/**
	 * Returns the streaming position from the specified streaming point
	 * Right now to be used only for ott restart.
	 *
	 * @param positionOrigin
	 *            the reference from which the position needs to be returned
	 *
	 * @return the duration in millisecs from the beginning
	 * @throws StreamException
	 *             when unable to get the stream position or if context swap is
	 *             in progress
	 */
	public abstract int getPosition(final int positionOrigin) throws StreamException;

	/**
	 * Gets the type of the stream
	 * 
	 * @return one of the several stream type
	 * @see com.nds.epg.stream.StreamType
	 */
	public abstract int getType();

	/**
	 * Gets the current service of the event
	 * 
	 * @return Service Object
	 * @see com.nds.epg.si.service.Service
	 * @throws StreamException
	 *             if the service information was unable to be retreived
	 */
	public abstract Service getService() throws StreamException;

	/**
	 * When the channel zap mode is FAST ZAP this API will return the last tune
	 * requested service information, else when not in fast zap mode it will
	 * return the information of current decoding service, ie the last tuned
	 * service. This API should be called only in ITV exit scenario.
	 * 
	 * @return Service Object If channel zap mode is FAST ZAP returns last tune
	 *         requested service. else returns current decoding service.
	 * @see com.nds.epg.si.service.Service
	 * @throws StreamException
	 *             If stream type is not LIVE or RB_PLAYBACK throws
	 *             {@link com.nds.epg.stream.StreamException#INVALID_STREAM_TYPE}
	 *             If the service information was unable to be retrieved throws
	 *             {@link com.nds.epg.stream.StreamException#GET_FAILED} If the
	 *             service is not found or invalid locator throws
	 *             {@link com.nds.epg.stream.StreamException#INVALID_DATA}
	 */
	public abstract Service getLastTuneRequestedService()
			throws StreamException;

	/**
	 * Gets the current service Locator of the event.
	 * 
	 * @return ServiceLocator Object
	 * @see com.nds.epg.si.service.ServiceLocator
	 * @throws StreamException
	 *             This exception is thrown if service locator information
	 *             retrieval fails.
	 */
	public abstract ServiceLocator getServiceLocator() throws StreamException;

	/**
	 * This method is used to retrieve the actual time when the event started as
	 * opposed to the scheduled start time.
	 * 
	 * @return the actual start time of the Event.
	 */
	public abstract int getStartTime();

	/**
	 * Used to retrieve the actual duration of the event as opposed to the
	 * scheduled duration.
	 * 
	 * @throws StreamException
	 *             when the duration cannot be retrieved.
	 * 
	 * @return the accurate duration
	 */
	public abstract int getDuration() throws StreamException;

	/**
	 * This API can be used to get the actual start time of the event. This
	 * includes the start guard time.
	 * 
	 * @return the start time in seconds.
	 */
	public abstract int getStartOffset();

	/**
	 * This API can be used to get the actual end time of the event. This
	 * includes the end guard time.
	 * 
	 * @return the end time in seconds.
	 * @throws StreamException
	 *             If an error occured while getting the end time during RB mode
	 */
	public abstract int getEndOffset() throws StreamException;

	/**
	 * Checks to see if the event is in the depth of the review buffer <I>Note:
	 * valid only on events of type LIVEPAUSE</I>. This could be used to display
	 * warning to user when Review Buffer split happens during Review Buffer
	 * playback.
	 * 
	 * @return true if the event is within the depth of the review buffer
	 *         otherwise false
	 * @throws StreamException
	 *             when the event type is different
	 */
	public abstract boolean isInReviewBufferDepth() throws StreamException;

	/**
	 * Used to access information on, and use, the audio tracks available for
	 * the current, playing stream. The current stream may be live or it may be
	 * playing from disk.
	 * 
	 * @return AudioTracksList - list
	 * @see com.nds.epg.stream.AudioTrack
	 * @see com.nds.epg.stream.TrackList
	 * @throws StreamException
	 *             when the creation of Audio Track list failed
	 */
	public abstract TrackList getAudioTrackList() throws StreamException;

	/**
	 * @deprecated Use the new method
	 *             {@link #getSubtitleTrackList(SubtitleTrackFilter)}
	 * 
	 *             Used to access information on, and use, the subtitle tracks
	 *             available for the current, playing stream. The current stream
	 *             may be live or it may be playing from disk.
	 * 
	 *             This function will return unique subtitles based on track
	 *             language.
	 * 
	 * @return SubtitleTrackList - list .
	 * @see com.nds.epg.stream.TrackList
	 * @see com.nds.epg.stream.SubtitleTrack
	 * 
	 * @throws StreamException
	 *             when the creation of Subtitle track list failed
	 */
	public abstract TrackList getSubtitleTrackList() throws StreamException;

	/**
	 * Used to access information on, and use, the subtitle tracks available for
	 * the current, playing stream. The current stream may be live or it may be
	 * playing from disk. Should fill all the filter properties to get the
	 * track.
	 * 
	 * @param filter
	 *            Combinations of subtitle track type, subtitle type and list
	 *            type can be specified to get the list.
	 * 
	 * @return SubtitleTrackList
	 * 
	 * @see com.nds.epg.stream.TrackList
	 * @see com.nds.epg.stream.SubtitleTrack
	 * 
	 * @throws StreamException
	 *             When the creation of Subtitle track list failed
	 * @throws NullPointerException
	 *             if filter is NULL.
	 */
	public abstract TrackList getSubtitleTrackList(SubtitleTrackFilter filter)
			throws StreamException;

	/**
	 * Used to access information of the decoded video for the current, playing
	 * stream. The current stream may be live or it may be playing from disk.
	 * Aspect Ratio, frame rate and resolution information of the video is
	 * obtained using this method.
	 * 
	 * @return StreamVideoCompInfo - Video component information. contains
	 *         details of Aspect Ratio, frame rate and resolution.
	 * @throws StreamException
	 *             when getting video information has failed
	 */
	public abstract StreamVideoCompInfo getStreamVideoConfig()
			throws StreamException;

	//[FEATURE_USER_PRIVATE_DATA_SUPPORT_START]//
	/**
	 * Use to get the available content information of the current decoding live stream.
	 * The information is acquired depended upon
	 * the project defined configuration and the headend support.Currently it
	 * supports Content type defined in {@link com.nds.epg.stream.StreamContentInfo} .The
	 * change in content info for current decoding stream is notified via
	 * MonitorSITableStatusListener
	 * {@link com.nds.epg.si.MonitorSITableStatusListener} as
	 * {@link com.nds.epg.si.SITableIdentifiers#PDT_TABLE_ID_001} table change
	 * 
	 * @param streamComponentType
	 *            - the component type for which the StreamContentInfo needs to
	 *            be fetched. Currently it supports only
	 *            {@link com.nds.epg.stream#StreamComponentType#AUDIO_MASK}
	 * @return StreamContentInfo[] - array of available content info.
	 * For detail refer to {@link com.nds.epg.stream.StreamContentInfo} .
	 * @throws IllegalArgumentException
	 *             - If unsupported or invalid component type is given.             
	 * @throws StreamException
	 *             -if the information is queried for invalid stream type.Currently it is
	 *             supported only for {@link com.nds.epg.stream.StreamType#LIVE}
	 * 
	 */
	 public abstract StreamContentInfo[] getStreamContentInfo(final int streamComponentType) 
	 					throws StreamException;
	//[FEATURE_USER_PRIVATE_DATA_SUPPORT_END]//

	/**
	 * Used to get the status of the current running component like video, audio
	 * etc.. The current stream may be live or it may be playing from disk.
	 * 
	 * @param componentType
	 *            The component, for which we need to get the status like
	 *            video/audio...
	 * @return int - the component status.
	 * @throws StreamException
	 *             when component status fetch has failed
	 * 
	 * @see com.nds.epg.stream.StreamComponentType for information about the
	 *      component type constants
	 * @see com.nds.epg.stream.StreamComponentConstant for information about the
	 *      component status constants
	 */
	public int getCurrentComponentStatus(int componentType)
			throws StreamException;

	/**
	 * This method is used in Review buffer playback scenario to catch up with
	 * the Live stream when the current playback stream is finished or stopped.
	 * This method is asynchronous and application must wait for Live stream
	 * started notification from {@link com.nds.epg.stream.StreamStateListener}.
	 * 
	 * @throws StreamException
	 *             If unable to catch up with the live stream or the stream type
	 *             is not RB_PLAYBACK and if context swap is in progress
	 */
	public abstract void catchLive() throws StreamException;

	/**
	 * @deprecated use the new method {@link #getCurrentDecoderEvent()}
	 * 
	 *             <p>
	 *             getCurrentEvent:- This API will return Current Viewing Event.
	 *             XtvEventRef for Playback and DvbEventRef for Live
	 *             </p>
	 * @throws StreamException
	 *             If an error occured
	 */
	public abstract EventLocator getCurrentEvent() throws StreamException;

	/**
	 * Method to get Current decoding Event. The method will return
	 * {@link com.nds.epg.xtvsi.XTVEvent} object for Playback/RB Playback and
	 * {@link com.nds.epg.si.event.DVBEvent} object for Live
	 * 
	 * @return DVBEvent - for stream type LIVE <br>
	 *         XTVEvent - for other stream types
	 * 
	 * @throws StreamException
	 *             If an error occured
	 */
	public abstract Event getCurrentDecoderEvent() throws StreamException;

	/**
	 * Method to know if Events are present in Review buffer which need to be
	 * saved to hard disk.
	 * 
	 * @return true if there are events to be saved to hard disk or else false.
	 * @throws StreamException
	 *             This exception will be thrown if unable to retrieve the data.
	 */

	public abstract boolean isRBEventsUnsaved() throws StreamException;

	/**
	 * Returns true if MacroVision is enabled
	 * 
	 * @return true if MacroVision is enabled otherwise false
	 * @throws StreamException
	 *             if getting MacroVision enabled status fails
	 */
	public abstract boolean isMacroVisionEnabled() throws StreamException;

	/**
	 * Method to get the delivery type which is defined by the URI.
	 * 
	 * <p>
	 * Possible Delivery types are:
	 * <ol>
	 * <li> {@link com.nds.epg.metadata.ContentDelivery#DELIVERY_TYPE_UNDEF}</li>
	 * <li> {@link com.nds.epg.metadata.ContentDelivery#DELIVERY_TYPE_ABR}</li>
	 * <li> {@link com.nds.epg.metadata.ContentDelivery#DELIVERY_TYPE_HOME_NETWORK}</li>
	 * <li> {@link com.nds.epg.metadata.ContentDelivery#DELIVERY_TYPE_SMOOTH_ABR}</li>
	 * <li> {@link com.nds.epg.metadata.ContentDelivery#DELIVERY_TYPE_HLS_ABR}</li>
	 * </ol>
	 * </p>
	 * 
	 * @return deliveryType
	 * 
	 * @throws StreamException
	 *             This exception will be thrown if unable to get the delivery
	 *             type.
	 */
	public int getContentDeliveryType() throws StreamException;
	
	/**
	 * Method to initiate Stream Follow Me. On this call System will store
	 * current streaming position of Review buffer so that Companion Device can
	 * start Live Streaming from this position.
	 * 
	 * @throws StreamException
	 *             If unable to initiate Stream Follow me or the stream type is
	 *             not RB_PLAYBACK or LIVE.
	 * 
	 * @throws FeatureNotSupportedException
	 *             if FEATURE_MEDIA_GATEWAY is not defined.
	 */
	public void initiateStreamFollowMe() throws StreamException;
	
	//[FEATURE_USB_CAM_START]//
	/**
	 * Method to know if current tuned playing back service is CAM service
	 * 
	 * @return true if current playing back service is a CAM service else return
	 *         false for other service types
	 * @throws StreamException This exception will be thrown if unable to retrieve
	 *                         the data.
	 *                         
	 */
	public boolean isCAMServiceTuned() throws StreamException;
	//[FEATURE_USB_CAM_END]//	
}
